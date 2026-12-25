#include "frontend/touch_controls.hpp"

#include "render/vector.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <initializer_list>
#include <tuple>

namespace gr
{

namespace
{

// Geometry at the medium size, measured from the corner of the visible
// screen each control hugs.
constexpr float kStickR = 125.0f;
constexpr float kStickFromLeft = 175.0f;
constexpr float kStickFromBottom = 175.0f;
// A thumb this close to the stick's centre steers nowhere.
constexpr float kDeadZone = 22.0f;
// A thumb further out than this drags the stick's centre along, so turning
// round takes a short move rather than the whole way back.
constexpr float kStickLeash = 1.0f;
// A touch this far outside a button's rim (in its radii) still presses it,
// whichever button's rim is nearest: no dead gaps between them.
constexpr float kReach = 1.2f;
// Pause is out of the way and only answers a touch close to it.
constexpr float kPauseReach = 0.6f;
// A swipe: this far (at medium size), more along one axis than the other,
// within this long. Slower moves are a thumb shifting on its button.
constexpr float kSwipeDistance = 80.0f;
constexpr Uint32 kSwipeMs = 220;
// The art is baked at the large size and scaled down.
constexpr float kBakeScale = 1.2f;
constexpr float kSizes[3] = {0.8f, 1.0f, 1.2f};

struct ButtonSpec
{
  float fromRight, fromBottom, r;
};
// The corner button, the one left of it, and the one above the corner (bottom
// right); pause hugs the top right instead. Jump takes the corner and Fire
// the inner spot, like a pad's A and X; in menus OK takes the corner and
// BACK the inner.
constexpr int kCorner = 0, kInner = 1;
constexpr ButtonSpec kSpecs[3] = {
  {120.0f, 140.0f, 82.0f},
  {292.0f, 92.0f, 68.0f},
  {120.0f, 300.0f, 52.0f},
};
constexpr float kPauseFromRight = 56.0f;
constexpr float kPauseY = 120.0f;
constexpr float kPauseR = 36.0f;
constexpr float kMapFromRight = 150.0f;
// Menus without the menu pad: BACK in the top left corner and the
// pad button in the bottom left, this far from the corners.
constexpr float kCornerInset = 64.0f;
constexpr float kMenuRadius = 48.0f;
// A menu touch that moves less than this is a tap; further, a drag.
constexpr float kTapSlop = 18.0f;
constexpr Uint32 kVehicleTapMs = 250;
constexpr Uint32 kVehicleDoubleTapMs = 350;
constexpr float kVehicleTapSlop = 36.0f;
constexpr float kVehicleDoubleTapSlop = 80.0f;
// Thumbs: a touch on the right waits this long for a flick before it
// fires; a flick is this far (at medium size) within kSwipeMs.
constexpr Uint32 kAimWindowMs = 50;
constexpr float kAimFlick = 60.0f;
// Thumbs: the stick takes touches this many of its radii from its home;
// further out a touch shoots.
constexpr float kStickZone = 1.8f;
// Thumbs: Switch runner and Use join Map and Pause along the top.
constexpr float kSwapTopFromRight = 244.0f;
constexpr float kUseFromRight = 338.0f;
constexpr float kWeaponFromRight = 432.0f;

constexpr Color kNeon = rgb(46, 242, 255);
constexpr Color kPink = rgb(255, 46, 196);
constexpr Color kGold = rgb(255, 214, 64);

void ring(cairo_t* cr, double cx, double cy, double r, Color c)
{
  cairo_arc(cr, cx, cy, r, 0.0, 2.0 * M_PI);
  setColor(cr, withAlpha(rgb(10, 8, 30), 150));
  cairo_fill_preserve(cr);
  setColor(cr, c);
  cairo_set_line_width(cr, 4.0 * kBakeScale);
  cairo_stroke(cr);
}

void triangle(cairo_t* cr, double cx, double cy, double size, double angle)
{
  cairo_save(cr);
  cairo_translate(cr, cx, cy);
  cairo_rotate(cr, angle);
  cairo_move_to(cr, size, 0.0);
  cairo_line_to(cr, -size * 0.6, -size * 0.8);
  cairo_line_to(cr, -size * 0.6, size * 0.8);
  cairo_close_path(cr);
  cairo_restore(cr);
  cairo_fill(cr);
}

// A ring of radius r (at the medium size), baked large, anchored at its centre.
template <typename Draw>
Texture bake(Renderer& renderer, float r, Draw draw)
{
  const double rr = r * kBakeScale;
  const int size = int(std::ceil(rr * 2.0)) + 10;
  const double c = size * 0.5;
  VectorImage img(size, size);
  draw(img.cr(), c, rr);
  return img.toTexture(renderer, float(c), float(c));
}

Texture bakeStick(Renderer& renderer, bool arrows)
{
  return bake(renderer, kStickR, [arrows](cairo_t* cr, double c, double r) {
    ring(cr, c, c, r, kNeon);
    if (!arrows)
      return;
    setColor(cr, kNeon);
    for (int i = 0; i < 4; ++i)
    {
      const double a = i * M_PI * 0.5;
      triangle(cr, c + std::cos(a) * r * 0.72, c + std::sin(a) * r * 0.72, r * 0.13, a);
    }
  });
}

Texture bakeNub(Renderer& renderer)
{
  return bake(renderer, 32.0f, [](cairo_t* cr, double c, double r) {
    radialGlow(cr, c, c, r, kNeon, 0.9);
    cairo_arc(cr, c, c, r * 0.55, 0.0, 2.0 * M_PI);
    setColor(cr, withAlpha(kNeon, 200));
    cairo_fill(cr);
  });
}

// Icons rather than letters, so the overlay reads the same in any language.
Texture bakeIcon(Renderer& renderer, float r, Color col, int icon)
{
  return bake(renderer, r, [col, icon](cairo_t* cr, double c, double rr) {
    ring(cr, c, c, rr, col);
    setColor(cr, col);
    const double s = rr * 0.42;
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
    switch (icon)
    {
      case 0: // jump: a chevron up
        cairo_set_line_width(cr, rr * 0.16);
        cairo_move_to(cr, c - s, c + s * 0.45);
        cairo_line_to(cr, c, c - s * 0.55);
        cairo_line_to(cr, c + s, c + s * 0.45);
        cairo_stroke(cr);
        break;
      case 1: // fire: a muzzle burst
        for (int i = 0; i < 8; ++i)
        {
          const double a = i * M_PI / 4.0;
          const double len = (i % 2) ? s * 0.55 : s;
          cairo_line_to(cr, c + std::cos(a) * len, c + std::sin(a) * len);
          const double b = a + M_PI / 8.0;
          cairo_line_to(cr, c + std::cos(b) * s * 0.3, c + std::sin(b) * s * 0.3);
        }
        cairo_close_path(cr);
        cairo_fill(cr);
        break;
      case 2: // switch runner: two arrows
        triangle(cr, c + s * 0.35, c - s * 0.4, s * 0.55, 0.0);
        triangle(cr, c - s * 0.35, c + s * 0.4, s * 0.55, M_PI);
        break;
      case 3: // pause: two bars
        cairo_rectangle(cr, c - s * 0.6, c - s * 0.7, s * 0.4, s * 1.4);
        cairo_rectangle(cr, c + s * 0.2, c - s * 0.7, s * 0.4, s * 1.4);
        cairo_fill(cr);
        break;
      case 4: // OK: a tick
        cairo_set_line_width(cr, rr * 0.16);
        cairo_move_to(cr, c - s, c + s * 0.05);
        cairo_line_to(cr, c - s * 0.25, c + s * 0.75);
        cairo_line_to(cr, c + s, c - s * 0.6);
        cairo_stroke(cr);
        break;
      case 6: // map: a folded map, three panels
      {
        const double w = s * 0.62, h = s * 0.8, k = s * 0.18;
        cairo_set_line_width(cr, rr * 0.1);
        for (int i = 0; i < 3; ++i)
        {
          const double x0 = c - w * 1.5 + w * i;
          const double t = (i % 2) ? k : 0.0, b = (i % 2) ? 0.0 : k;
          cairo_move_to(cr, x0, c - h + t);
          cairo_line_to(cr, x0 + w, c - h + k - t);
          cairo_line_to(cr, x0 + w, c + h - b);
          cairo_line_to(cr, x0, c + h - k + b);
          cairo_close_path(cr);
        }
        cairo_stroke(cr);
        cairo_arc(cr, c + w * 0.5, c - h * 0.15, s * 0.16, 0.0, 2.0 * M_PI);
        cairo_fill(cr);
        break;
      }
      case 9: // next weapon: a pistol
      {
        const double x0 = c - s * 0.95, y0 = c - s * 0.55;
        cairo_rectangle(cr, x0, y0, s * 1.9, s * 0.5);                        // barrel and slide
        cairo_fill(cr);
        cairo_move_to(cr, x0 + s * 0.15, y0 + s * 0.45);                       // grip
        cairo_line_to(cr, x0 + s * 0.75, y0 + s * 0.45);
        cairo_line_to(cr, x0 + s * 0.55, y0 + s * 1.5);
        cairo_line_to(cr, x0 - s * 0.05, y0 + s * 1.5);
        cairo_close_path(cr);
        cairo_fill(cr);
        cairo_set_line_width(cr, rr * 0.07);                                     // trigger guard
        cairo_arc(cr, x0 + s * 0.98, y0 + s * 0.62, s * 0.24, 0.0, M_PI);
        cairo_stroke(cr);
        break;
      }
      case 8: // use a vehicle: a steering wheel
        cairo_set_line_width(cr, rr * 0.12);
        cairo_arc(cr, c, c, s * 0.85, 0.0, 2.0 * M_PI);
        cairo_stroke(cr);
        for (int i = 0; i < 3; ++i)
        {
          const double a = M_PI * 0.5 + i * M_PI * 2.0 / 3.0;
          cairo_move_to(cr, c, c);
          cairo_line_to(cr, c + std::cos(a) * s * 0.85, c + std::sin(a) * s * 0.85);
        }
        cairo_stroke(cr);
        break;
      case 7: // the menu pad: a d-pad's cross
        for (int i = 0; i < 4; ++i)
        {
          const double a = i * M_PI * 0.5;
          triangle(cr, c + std::cos(a) * s * 0.75, c + std::sin(a) * s * 0.75, s * 0.4, a);
        }
        cairo_arc(cr, c, c, s * 0.18, 0.0, 2.0 * M_PI);
        cairo_fill(cr);
        break;
      default: // BACK: an arrow pointing left
        cairo_set_line_width(cr, rr * 0.14);
        cairo_move_to(cr, c + s, c);
        cairo_line_to(cr, c - s * 0.7, c);
        cairo_stroke(cr);
        triangle(cr, c - s * 0.6, c, s * 0.6, M_PI);
        break;
    }
  });
}

} // namespace

TouchControls::TouchControls(Renderer& renderer, bool visible)
  : mVisible(visible)
{
  bakeTextures(renderer);
}

void TouchControls::bakeTextures(Renderer& renderer)
{
  mStick = bakeStick(renderer, false);
  mDpad = bakeStick(renderer, true);
  mNub = bakeNub(renderer);
  mOk = bakeIcon(renderer, kSpecs[kCorner].r, kGold, 4);
  mBack = bakeIcon(renderer, kSpecs[kInner].r, kPink, 5);
  mPadIcon = bakeIcon(renderer, kPauseR, kNeon, 7);
  mPlayIcons[kJump] = bakeIcon(renderer, kSpecs[kCorner].r, kNeon, 0);
  mPlayIcons[kFire] = bakeIcon(renderer, kSpecs[kInner].r, kPink, 1);
  mPlayIcons[kSwap] = bakeIcon(renderer, kSpecs[2].r, kNeon, 2);
  mPlayIcons[kPause] = bakeIcon(renderer, kPauseR, kNeon, 3);
  mPlayIcons[kMap] = bakeIcon(renderer, kPauseR, kGold, 6);
  mPlayIcons[kUse] = bakeIcon(renderer, kPauseR, kGold, 8);
  mPlayIcons[kWeapon] = bakeIcon(renderer, kPauseR, kPink, 9);
  // Thumbs: where the right thumb aims, beside the fire mark.
  const double angles[4] = {-M_PI * 0.5, M_PI * 0.5, M_PI, 0.0};
  for (int i = 0; i < 4; ++i)
    mAimArrows[std::size_t(i)] = bake(renderer, 18.0f, [a = angles[i]](cairo_t* cr, double c, double r) {
      setColor(cr, kPink);
      triangle(cr, c, c, r * 0.9, a);
    });
}

void TouchControls::dropTextures()
{
  for (Texture* t : {&mStick, &mDpad, &mNub, &mOk, &mBack, &mPadIcon})
    *t = Texture();
  for (Texture& t : mPlayIcons)
    t = Texture();
  for (Texture& t : mAimArrows)
    t = Texture();
}

void TouchControls::configure(Layout layout, int size)
{
  // A finger pointing at a menu that just went away taps nothing.
  if (layout != mLayout)
  {
    mVehicleTapPending = false;
    for (auto& f : mFingers)
    {
      f.dragging = true;
      f.shooter = f.firing = false;
      f.vehicleTap = false;
    }
  }
  mLayout = layout;
  mScale = kSizes[std::clamp(size, 0, 2)];
}

void TouchControls::setVehicleTarget(SDL_FRect bounds, int vehicle)
{
  if (vehicle != mVehicleTarget || vehicle < 0)
    mVehicleTapPending = false;
  mVehicleTarget = vehicle;
  mVehicleBounds = bounds;
}

void TouchControls::setScreen(int pixelW, int pixelH)
{
  if (pixelW <= 0 || pixelH <= 0)
    return;
  // SDL letterboxes the logical 1280x720 picture into the middle.
  const float scale = std::min(float(pixelW) / float(kScreenW), float(pixelH) / float(kScreenH));
  const float barX = (float(pixelW) / scale - float(kScreenW)) * 0.5f;
  const float barY = (float(pixelH) / scale - float(kScreenH)) * 0.5f;
  mLeft = -barX;
  mRight = float(kScreenW) + barX;
  mTop = -barY;
  mBottom = float(kScreenH) + barY;
}

bool TouchControls::moved() const
{
  return mLayout == Layout::Play || mEditing;
}

TouchControls::Circle TouchControls::place(Circle c, int element) const
{
  if (!moved())
    return c;
  // A moved control stays whole on the screen.
  const auto& o = mOffset[std::size_t(element)];
  c.x = std::clamp(c.x + o.x, mLeft + c.r, mRight - c.r);
  c.y = std::clamp(c.y + o.y, mTop + c.r, mBottom - c.r);
  return c;
}

TouchControls::Circle TouchControls::stickHome() const
{
  return place({mLeft + kStickFromLeft * mScale, mBottom - kStickFromBottom * mScale, kStickR * mScale}, 0);
}

bool TouchControls::menuPadShown() const
{
  return mLayout == Layout::Menu && !mEditing && mMenuPad;
}

TouchControls::Circle TouchControls::padToggle() const
{
  const float scale = std::max(1.0f, mScale);
  return {mLeft + kCornerInset * scale, mBottom - kCornerInset * scale, kMenuRadius * scale};
}

TouchControls::Circle TouchControls::button(int b) const
{
  // Menu BACK stays large even when the play controls are set to SMALL.
  if (b == kFire && mLayout == Layout::Menu && !mEditing && !mMenuPad)
  {
    const float scale = std::max(1.0f, mScale);
    return {mLeft + kCornerInset * scale, mTop + kCornerInset * scale, kMenuRadius * scale};
  }
  // The row along the top: Pause, Map, then (thumbs) Switch runner, Use and
  // Next weapon.
  const bool topSwap = b == kSwap && mThumbs && (mLayout == Layout::Play || mEditing);
  if (b == kPause || b == kMap || b == kUse || b == kWeapon || topSwap)
  {
    const float from = b == kPause ? kPauseFromRight
      : b == kMap                 ? kMapFromRight
      : topSwap                   ? kSwapTopFromRight
      : b == kWeapon              ? (mThumbs ? kWeaponFromRight : kUseFromRight)
                                  : (mThumbs ? kUseFromRight : kSwapTopFromRight);
    return place({mRight - from * mScale, std::max(mTop, 0.0f) + kPauseY, kPauseR * mScale}, 1 + b);
  }
  int slot = b;
  if (b == kJump || b == kFire)
    slot = b == kJump ? kCorner : kInner;
  const ButtonSpec& s = kSpecs[slot];
  return place({mRight - s.fromRight * mScale, mBottom - s.fromBottom * mScale, s.r * mScale}, 1 + b);
}

void TouchControls::setLayout(const std::vector<int>& offsets)
{
  for (std::size_t i = 0; i < mOffset.size(); ++i)
    mOffset[i] = i * 2 + 1 < offsets.size() ? SDL_FPoint{float(offsets[i * 2]), float(offsets[i * 2 + 1])}
                                            : SDL_FPoint{0.0f, 0.0f};
}

std::vector<int> TouchControls::layout() const
{
  std::vector<int> v;
  for (const auto& o : mOffset)
  {
    v.push_back(int(std::lround(o.x)));
    v.push_back(int(std::lround(o.y)));
  }
  return v;
}

void TouchControls::setEditing(bool on)
{
  if (on == mEditing)
    return;
  mEditing = on;
  mFingers.clear();
  mTapped = Input{};
  mVisible = mVisible || on;
}

bool TouchControls::takeLayoutChange()
{
  const bool c = mLayoutChanged;
  mLayoutChanged = false;
  return c;
}

namespace
{

// The layout editor's two buttons, centred on the screen.
constexpr SDL_FRect kDoneRect{660.0f, 320.0f, 200.0f, 64.0f};
constexpr SDL_FRect kResetRect{420.0f, 320.0f, 200.0f, 64.0f};

bool inside(const SDL_FRect& r, float x, float y)
{
  return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}

} // namespace

void TouchControls::editPress(Finger& f)
{
  if (inside(kDoneRect, f.x, f.y))
  {
    mTapped.back = true; // the game leaves the editor
    return;
  }
  if (inside(kResetRect, f.x, f.y))
  {
    mOffset = {};
    mLayoutChanged = true;
    return;
  }
  // Grab the control under the finger (the stick's ring, or a button).
  float best = 1e9f;
  for (int e = 0; e < 1 + kButtonCount; ++e)
  {
    if (e > 0 && !buttonShown(e - 1))
      continue;
    const Circle c = e == 0 ? stickHome() : button(e - 1);
    const float d = std::hypot(f.x - c.x, f.y - c.y);
    if (d < c.r * 1.3f && d / c.r < best)
    {
      best = d / c.r;
      f.button = e;
      f.ox = f.x - c.x; // where on the control it was grabbed
      f.oy = f.y - c.y;
    }
  }
}

void TouchControls::editMove(const Finger& f)
{
  if (f.button < 0)
    return;
  auto& o = mOffset[std::size_t(f.button)];
  const SDL_FPoint was = o;
  o = {0.0f, 0.0f};
  const Circle base = f.button == 0 ? stickHome() : button(f.button - 1);
  o = {f.x - f.ox - base.x, f.y - f.oy - base.y};
  if (o.x != was.x || o.y != was.y)
    mLayoutChanged = true;
}

bool TouchControls::buttonShown(int b) const
{
  if (mLayout == Layout::Play || mEditing)
    return !(mThumbs && (b == kJump || b == kFire));
  return (b == kJump && mMenuPad) || b == kFire;
}

void TouchControls::advance(Uint32 now)
{
  mNow = now;
  // No flick came: the right thumb fires the way it already aims.
  for (auto& f : mFingers)
    if (f.shooter && !f.firing && now >= f.downAt + kAimWindowMs)
      f.firing = true;
}

void TouchControls::aimFlick(Finger& f)
{
  // Measured from a start point that follows the finger, so only a quick
  // flick counts, at any point while the finger is down.
  if (mNow - f.st > kSwipeMs)
  {
    f.sx = f.x;
    f.sy = f.y;
    f.st = mNow;
    return;
  }
  const float dx = f.x - f.sx, dy = f.y - f.sy;
  if (std::max(std::fabs(dx), std::fabs(dy)) < kAimFlick * mScale)
    return;
  mAim = std::fabs(dy) >= std::fabs(dx) ? (dy < 0.0f ? kAimUp : kAimDown) : (dx < 0.0f ? kAimLeft : kAimRight);
  f.swiped = true;
  // Fire now, or (already firing) let go for a tick so this shot goes the
  // new way.
  if (f.firing)
    f.fireGap = 1;
  f.firing = true;
  f.sx = f.x;
  f.sy = f.y;
  f.st = mNow;
}

void TouchControls::aimFollow(float x, float y)
{
  // An exact aim follows the finger, wherever the runner has gone since.
  if (!mExact)
    return;
  mAimPtX = x;
  mAimPtY = y;
  mAim = aimAt(x, y);
}

Input TouchControls::aimed() const
{
  Input in;
  in.fire = in.aimFire = true;
  // The shot snapped to up, crouched or a side (for the guns that only
  // shoot so); with an exact aim, worked out afresh from where the runner is.
  const int aim = mExact ? aimAt(mAimPtX, mAimPtY) : mAim;
  in.aimUp = aim == kAimUp;
  in.aimDown = aim == kAimDown || aim == kAimDownLeft || aim == kAimDownRight;
  in.aimLeft = aim == kAimLeft || aim == kAimDownLeft;
  in.aimRight = aim == kAimRight || aim == kAimDownRight;
  if (mExact && mRunnerKnown)
  {
    in.aim.on = in.aim.spot = true;
    in.aim.x = mAimPtX - mRunnerX;
    in.aim.y = mAimPtY - mRunnerY;
  }
  return in;
}

int TouchControls::aimAt(float x, float y) const
{
  if (!mRunnerKnown)
    return kAimAhead;
  // A runner shoots up, left or right, or low from a crouch: whatever is
  // within 45 degrees of straight up gets the shot up, whatever is further
  // below than beside gets a crouched shot, the rest a shot to that side.
  const float dx = x - mRunnerX, dy = y - mRunnerY;
  if (dy < 0.0f && -dy >= std::fabs(dx))
    return kAimUp;
  const bool low = dy > 0.0f && dy > std::fabs(dx);
  if (std::fabs(dx) < 1.0f)
    return low ? kAimDown : kAimAhead;
  if (dx < 0.0f)
    return low ? kAimDownLeft : kAimLeft;
  return low ? kAimDownRight : kAimRight;
}

bool TouchControls::onFireMark(float x, float y) const
{
  const ButtonSpec& spec = kSpecs[kCorner];
  const float mx = mRight - spec.fromRight * mScale, my = mBottom - spec.fromBottom * mScale;
  return std::hypot(x - mx, y - my) < spec.r * mScale;
}

bool TouchControls::inStickZone(float x, float y) const
{
  const Circle home = stickHome();
  return std::hypot(x - home.x, y - home.y) < home.r * kStickZone;
}

std::vector<SDL_FPoint> TouchControls::takeTaps()
{
  std::vector<SDL_FPoint> taps;
  taps.swap(mTaps);
  return taps;
}

SDL_FPoint TouchControls::takeDrag()
{
  const SDL_FPoint d = mDrag;
  mDrag = {0.0f, 0.0f};
  return d;
}

bool TouchControls::takeMenuPadChange()
{
  const bool c = mMenuPadChanged;
  mMenuPadChanged = false;
  return c;
}

void TouchControls::handleEvent(const SDL_Event& ev, SDL_Window* window)
{
  switch (ev.type)
  {
    case SDL_FINGERDOWN:
    case SDL_FINGERMOTION:
    case SDL_FINGERUP:
    {
      // Input can arrive before the next frame after a window resize or
      // Android resume. Use the current output size for this event too.
      if (window)
        if (SDL_Renderer* renderer = SDL_GetRenderer(window))
        {
          int w = 0, h = 0;
          SDL_GetRendererOutputSize(renderer, &w, &h);
          setScreen(w, h);
        }
      // Finger positions are 0..1 of the whole screen, bars included.
      const float lx = mLeft + ev.tfinger.x * (mRight - mLeft);
      const float ly = mTop + ev.tfinger.y * (mBottom - mTop);
      mNow = ev.tfinger.timestamp;
      if (ev.type == SDL_FINGERDOWN)
        press(ev.tfinger.fingerId, lx, ly);
      else if (ev.type == SDL_FINGERMOTION)
        move(ev.tfinger.fingerId, lx, ly);
      else
      {
        move(ev.tfinger.fingerId, lx, ly);
        lift(ev.tfinger.fingerId);
      }
      break;
    }
    case SDL_KEYDOWN:
      // Android's back key is a soft key on the touch screen itself.
      if (ev.key.keysym.scancode != SDL_SCANCODE_AC_BACK)
        mVisible = false;
      break;
    case SDL_CONTROLLERBUTTONDOWN:
      mVisible = false;
      break;
    case SDL_CONTROLLERAXISMOTION:
      // A pushed stick, not a resting one's jitter.
      if (std::abs(int(ev.caxis.value)) > 16000)
        mVisible = false;
      break;
    default:
      break;
  }
}

void TouchControls::press(SDL_FingerID id, float x, float y)
{
  mVisible = true;
  lift(id, false);
  Finger f{id, x, y, x < float(kScreenW) * 0.5f, 0.0f, 0.0f, -1, x, y, mNow, false, false};
  if (mEditing)
  {
    f.stick = false;
    editPress(f);
    mFingers.push_back(f);
    return;
  }
  if (mLayout == Layout::Menu)
  {
    for (const auto& rect : mMenuNavigation)
      if (x >= rect.x && x < rect.x + rect.w && y >= rect.y && y < rect.y + rect.h)
      {
        f.stick = false;
        f.consumed = true;
        // A button answers on press. A little drift must not turn it into
        // list scrolling, and holding/sliding it must not repeat the action.
        mTaps.push_back({x, y});
        mFingers.push_back(f);
        return;
      }
    // The pad button switches the menu pad; the finger does nothing more.
    const Circle t = padToggle();
    if (std::hypot(x - t.x, y - t.y) < t.r * 1.4f)
    {
      mMenuPad = !mMenuPad;
      mMenuPadChanged = true;
      f.stick = false;
      f.pointer = f.dragging = true;
      mFingers.push_back(f);
      return;
    }
    // The menu pad's d-pad takes a touch on it, a button one near it, and
    // anything else points at the menu.
    const Circle home = stickHome();
    f.stick = mMenuPad && std::hypot(x - home.x, y - home.y) < home.r * 1.3f;
    if (!f.stick)
    {
      f.button = buttonFor(x, y);
      f.pointer = f.button < 0;
      f.px = x;
      f.py = y;
    }
    if (f.stick)
    {
      f.ox = home.x;
      f.oy = home.y;
    }
    mFingers.push_back(f);
    mTapped = mTapped | held();
    return;
  }
  const bool onVehicle = mRiding && mVehicleTarget >= 0 &&
    x >= mVehicleBounds.x - 16 && x < mVehicleBounds.x + mVehicleBounds.w + 16 &&
    y >= mVehicleBounds.y - 16 && y < mVehicleBounds.y + mVehicleBounds.h + 16;
  f.vehicleTap = onVehicle && buttonFor(x, y) < 0 && !(mThumbs && onFireMark(x, y));
  f.downAt = mNow;
  f.vehicle = mVehicleTarget;
  if (f.vehicleTap && mVehicleTapPending && mNow - mLastVehicleTap <= kVehicleDoubleTapMs &&
      std::hypot(x - mVehicleTapPoint.x, y - mVehicleTapPoint.y) <= kVehicleDoubleTapSlop)
  {
    mVehicleTapPending = false;
    f.consumed = true;
    f.stick = false;
    mTapped.use = true;
    mFingers.push_back(f);
    return;
  }
  // An intervening touch elsewhere must not complete a double-tap.
  mVehicleTapPending = false;
  // Thumbs: the stick has its zone in the bottom left; the rest of the
  // left half shoots too.
  if (f.stick && mThumbs && mLayout == Layout::Play && !inStickZone(x, y))
    f.stick = false;
  // A button moved onto the left half still takes a touch right on it.
  if (f.stick)
    for (int b = 0; b < kButtonCount; ++b)
    {
      const Circle c = button(b);
      if (buttonShown(b) && std::hypot(x - c.x, y - c.y) < c.r)
        f.stick = false;
    }
  const Circle home = stickHome();
  if (mLayout == Layout::Play)
    mThumbsUsed = true; // the first touch in a level puts the hint away
  if (f.stick && mLayout == Layout::Play)
  {
    // The stick centres under the thumb, kept clear of the screen's edges
    // and of the HUD.
    const float m = home.r * 0.7f;
    f.ox = std::clamp(x, mLeft + m, float(kScreenW) * 0.5f - m);
    f.oy = std::clamp(y, std::max(mTop, 0.0f) + 110.0f + m, mBottom - m);
  }
  else
  {
    f.button = buttonFor(x, y);
    // Anywhere else shoots at the spot (in the buttons scheme, an empty
    // spot on the right half; a swipe from it still jumps or switches).
    if (f.button < 0 && mLayout == Layout::Play)
    {
      f.shooter = true;
      f.downAt = mNow;
      // The fire mark is the right thumb's home: a touch there shoots the
      // way the runner faces.
      mExact = mRunnerKnown && !(mThumbs && onFireMark(x, y));
      mAimPtX = x;
      mAimPtY = y;
      mAim = mExact ? aimAt(x, y) : int(kAimAhead);
    }
  }
  mFingers.push_back(f);
  mTapped = mTapped | held();
}

void TouchControls::move(SDL_FingerID id, float x, float y)
{
  for (auto& f : mFingers)
  {
    if (f.id != id)
      continue;
    f.x = x;
    f.y = y;
    if (f.consumed)
      continue;
    if (f.vehicleTap && std::hypot(x - f.sx, y - f.sy) > kVehicleTapSlop)
      f.vehicleTap = false;
    if (f.pointer)
    {
      // Past the slop a tap becomes a drag, reported from where it started.
      if (!f.dragging && std::hypot(x - f.sx, y - f.sy) > kTapSlop)
        f.dragging = true;
      if (f.dragging && mLayout == Layout::Menu)
      {
        mDrag.x += x - f.px;
        mDrag.y += y - f.py;
        f.px = x;
        f.py = y;
      }
      continue;
    }
    if (mEditing)
      editMove(f);
    else if (f.stick && mLayout == Layout::Play)
    {
      const float leash = kStickR * mScale * kStickLeash;
      const float dx = x - f.ox, dy = y - f.oy;
      const float d = std::hypot(dx, dy);
      if (d > leash)
      {
        f.ox = x - dx * leash / d;
        f.oy = y - dy * leash / d;
      }
      // Thumbs: a quick flick up between two ticks still jumps.
      if (mThumbs)
        mTapped = mTapped | held();
    }
    else if (f.shooter && mThumbs)
    {
      aimFlick(f);
      aimFollow(x, y);
    }
    else if (f.shooter)
    {
      // Buttons scheme: a swipe before the shot is a swipe, not a shot.
      swipe(f);
      if (f.swiped && !f.firing)
        f.shooter = false;
      else
        aimFollow(x, y);
    }
    else if (!f.stick)
    {
      swipe(f);
      const int b = f.swiped ? f.button : buttonSlidTo(x, y, f.button);
      if (b != f.button)
      {
        f.button = b;
        mTapped = mTapped | held();
      }
    }
  }
}

void TouchControls::swipe(Finger& f)
{
  if (mLayout != Layout::Play || mThumbs)
    return;
  // Measured from a start point that follows the finger, so only a quick
  // flick counts, at any point while the finger is down.
  if (mNow - f.st > kSwipeMs)
  {
    f.sx = f.x;
    f.sy = f.y;
    f.st = mNow;
    return;
  }
  const float dx = f.x - f.sx, dy = f.y - f.sy;
  if (std::fabs(dy) < kSwipeDistance * mScale || std::fabs(dy) < std::fabs(dx) * 1.5f)
    return;
  if (dy < 0.0f)
  {
    f.swipeJump = true;
    mTapped.jump = true;
  }
  else if (f.button != kSwap) // its own press already switched
  {
    mTapped.swap = true;
  }
  f.swiped = true;
  f.sx = f.x;
  f.sy = f.y;
  f.st = mNow;
}

void TouchControls::lift(SDL_FingerID id, bool vehicleTap)
{
  for (const auto& f : mFingers)
  {
    if (f.id == id && vehicleTap && f.vehicleTap && f.vehicle == mVehicleTarget && !f.consumed && mRiding &&
        mLayout == Layout::Play && mNow - f.downAt <= kVehicleTapMs)
    {
      mVehicleTapPending = true;
      mLastVehicleTap = mNow;
      mVehicleTapPoint = {f.sx, f.sy};
    }
    if (f.id == id && f.pointer && !f.dragging && mLayout == Layout::Menu)
      mTaps.push_back({f.sx, f.sy});
    // A quick tap (or flick) on the right that no read() saw fire: a shot.
    if (f.id == id && f.shooter && !f.fired)
      mTapped = mTapped | aimed();
  }
  mFingers.erase(
    std::remove_if(mFingers.begin(), mFingers.end(), [id](const Finger& f) { return f.id == id; }),
    mFingers.end());
}

// The button whose rim is nearest, if the touch is within its reach.
int TouchControls::buttonFor(float x, float y) const
{
  int best = -1;
  float bestGap = 0.0f;
  for (int b = 0; b < kButtonCount; ++b)
  {
    if (!buttonShown(b))
      continue;
    const Circle c = button(b);
    const float gap = std::hypot(x - c.x, y - c.y) - c.r;
    // The row along the top only answers touches close to it.
    const bool small = b == kPause || b == kMap || b == kUse || b == kWeapon ||
      (mLayout == Layout::Menu && !mEditing && !mMenuPad) ||
      (b == kSwap && mThumbs && mLayout == Layout::Play && !mEditing);
    const float reach = (small ? kPauseReach : kReach) * c.r;
    if (gap < reach && (best < 0 || gap < bestGap))
    {
      best = b;
      bestGap = gap;
    }
  }
  return best;
}

// A held thumb keeps its button however far it drifts, and switches only
// when it slides right onto another one (pause and map excepted).
int TouchControls::buttonSlidTo(float x, float y, int current) const
{
  for (int b = 0; b < kButtonCount; ++b)
  {
    if (b == current || b == kPause || b == kMap || !buttonShown(b))
      continue;
    const Circle c = button(b);
    if (std::hypot(x - c.x, y - c.y) < c.r)
      return b;
  }
  return current < 0 ? buttonFor(x, y) : current;
}

bool TouchControls::buttonHeld(int b) const
{
  if (mEditing)
    return false;
  for (const auto& f : mFingers)
    if (!f.stick && (f.button == b || (b == kJump && f.swipeJump)))
      return true;
  return false;
}

Input TouchControls::held() const
{
  Input in;
  const float dead = kDeadZone * mScale;
  for (const auto& f : mFingers)
  {
    if (!f.stick)
      continue;
    const float dx = f.x - f.ox;
    const float dy = f.y - f.oy;
    if (dx * dx + dy * dy < dead * dead)
      continue;
    // Eight sectors: a direction counts unless the thumb is more than
    // ~63 degrees away from it, so diagonals press two directions.
    const float ax = std::fabs(dx), ay = std::fabs(dy);
    if (ax * 2.0f > ay)
    {
      in.left = in.left || dx < 0.0f;
      in.right = in.right || dx > 0.0f;
    }
    if (ay * 2.0f > ax)
    {
      in.up = in.up || dy < 0.0f;
      in.down = in.down || dy > 0.0f;
    }
  }
  // Thumbs: pushing the stick up jumps (Game climbs a ladder instead).
  const bool stickJump = mThumbs && mLayout == Layout::Play && !mEditing && in.up;
  // Jump also confirms (OK in menus) and Fire also backs out of menus. In
  // menus the two shown buttons are OK and BACK only, so BACK can't fire a
  // stray shot.
  in.jump = in.confirm = buttonHeld(kJump);
  if (mLayout == Layout::Play)
  {
    in.fire = in.back = buttonHeld(kFire);
    in.swap = buttonHeld(kSwap);
    in.pause = buttonHeld(kPause);
    in.map = buttonHeld(kMap);
    in.use = buttonHeld(kUse);
    in.nextWeapon = buttonHeld(kWeapon);
    if (stickJump)
      in.jump = in.upJump = true;
    for (const auto& f : mFingers)
      if (f.shooter && f.firing && f.fireGap == 0 && !mEditing)
      {
        in = in | aimed();
        break;
      }
  }
  else
  {
    in.back = buttonHeld(kFire);
  }
  return in;
}

Input TouchControls::read()
{
  const Input in = mEditing ? mTapped : held() | mTapped;
  mTapped = Input{};
  for (auto& f : mFingers)
  {
    if (!f.shooter || !f.firing)
      continue;
    if (f.fireGap > 0)
      --f.fireGap;
    else
      f.fired = true;
  }
  return in;
}

void TouchControls::draw(Renderer& renderer) const
{
  if (!mVisible)
    return;
  // Draw over the whole screen, letterbox bars included: the viewport is
  // in logical units, and positions shift by the bars' width.
  SDL_Renderer* sdl = renderer.sdl();
  SDL_Rect picture;
  SDL_RenderGetViewport(sdl, &picture);
  const bool bars = mLeft < 0.0f || mTop < 0.0f;
  if (bars)
  {
    const SDL_Rect whole{0, 0, int(std::ceil(mRight - mLeft)), int(std::ceil(mBottom - mTop))};
    SDL_RenderSetViewport(sdl, &whole);
  }
  drawAt(renderer, -mLeft, -mTop);
  if (bars)
    SDL_RenderSetViewport(sdl, &picture);
}

void TouchControls::drawAt(Renderer& renderer, float sx, float sy) const
{
  const float scale = mScale / kBakeScale;
  const bool play = mLayout == Layout::Play || mEditing;
  const float idle = mEditing ? 0.85f : play ? 0.5f : 0.6f;
  auto grabbed = [this](int element) {
    for (const auto& f : mFingers)
      if (mEditing && f.button == element)
        return true;
    return false;
  };

  // The stick: where each thumb put it, or faintly at home.
  const Circle home = stickHome();
  bool stickDrawn = false;
  for (const auto& f : mFingers)
  {
    if (!f.stick)
      continue;
    DrawOpts o;
    o.scale = scale;
    o.cull = false;
    o.alpha = 0.75f;
    renderer.draw(play ? mStick : mDpad, sx + f.ox, sy + f.oy, o);
    float dx = f.x - f.ox, dy = f.y - f.oy;
    const float d = std::hypot(dx, dy);
    const float reach = home.r * 0.75f;
    if (d > reach)
    {
      dx *= reach / d;
      dy *= reach / d;
    }
    DrawOpts n;
    n.scale = scale;
    n.cull = false;
    n.blend = Blend::Add;
    renderer.draw(mNub, sx + f.ox + dx, sy + f.oy + dy, n);
    stickDrawn = true;
  }
  if (!stickDrawn && (play || mMenuPad))
  {
    DrawOpts o;
    o.scale = scale;
    o.cull = false;
    o.alpha = grabbed(0) ? 1.0f : idle;
    renderer.draw(play ? mStick : mDpad, sx + home.x, sy + home.y, o);
  }

  for (int b = 0; b < kButtonCount; ++b)
  {
    if (!buttonShown(b))
      continue;
    const Circle c = button(b);
    const bool held = buttonHeld(b) || grabbed(1 + b);
    // The radius each icon was baked for (menu BACK has its own radius).
    const float baked = !play ? kSpecs[b == kJump ? kCorner : kInner].r
      : b == kPause || b == kMap || b == kUse || b == kWeapon ? kPauseR
      : b == kSwap             ? kSpecs[2].r
                               : kSpecs[b == kJump ? kCorner : kInner].r;
    DrawOpts o;
    o.alpha = held ? 0.95f : idle;
    o.scale = scale * c.r / (mScale * baked) * (held ? 0.92f : 1.0f);
    o.cull = false;
    const Texture& t = play ? mPlayIcons[std::size_t(b)] : (b == kJump ? mOk : mBack);
    renderer.draw(t, sx + c.x, sy + c.y, o);
    if (play && b == kUse && *vehicleLabel())
    {
      // Keep the label with the button, including when the player moves it.
      // Below the top row, clear of the HUD; above a control near the bottom.
      const float below = c.y + c.r + 6.0f;
      const float y = below + 30.0f > mBottom ? c.y - c.r - 30.0f : below;
      renderer.drawText(vehicleLabel(), sx + c.x, sy + y,
        {24.0f, kGold, rgb(16, 12, 26), true}, Align::Center, 1.0f);
    }
  }

  if (mLayout == Layout::Play && !mEditing && mRiding && !mCanLeave)
    renderer.drawText("LAND / MAKE ROOM TO EXIT", sx + 640, sy + 178,
      {24.0f, kGold, rgb(16, 12, 26), true}, Align::Center);

  // Thumbs: a fire mark in the right thumb's corner shows where it aims,
  // and until the first touch a hint says how the thumbs work.
  if (mLayout == Layout::Play && mThumbs && !mEditing)
  {
    bool firing = false;
    for (const auto& f : mFingers)
      firing = firing || (f.shooter && f.firing);
    const ButtonSpec& spec = kSpecs[kCorner];
    const float mx = mRight - spec.fromRight * mScale, my = mBottom - spec.fromBottom * mScale;
    DrawOpts o;
    o.alpha = firing ? 0.9f : idle;
    // The Fire icon is baked for the inner spot; the mark fills the corner.
    o.scale = scale * spec.r / kSpecs[kInner].r * (firing ? 0.92f : 1.0f);
    o.cull = false;
    renderer.draw(mPlayIcons[kFire], sx + mx, sy + my, o);
    if (!mThumbsUsed)
    {
      const TextStyle hint{22.0f, rgb(255, 255, 255), rgb(16, 12, 26), true};
      const Circle home = stickHome();
      renderer.drawText("MOVE  -  UP JUMPS", sx + home.x, sy + home.y - home.r - 44.0f, hint, Align::Center, 0.75f);
      renderer.drawText("TAP: SHOOT THERE", sx + std::min(mx - 60.0f, float(kScreenW) - 180.0f),
        sy + my - spec.r * mScale - 74.0f, hint, Align::Center, 0.75f);
    }
  }

  // While a touch shoots: a mark under the finger, and arrows by the runner
  // for the way the shot goes.
  if (mLayout == Layout::Play && !mEditing)
  {
    bool shooting = false;
    for (const auto& f : mFingers)
    {
      if (!f.shooter)
        continue;
      shooting = true;
      DrawOpts o;
      o.alpha = 0.6f;
      o.scale = scale * 0.8f;
      o.cull = false;
      o.blend = Blend::Add;
      renderer.draw(mNub, sx + f.x, sy + f.y, o);
    }
    // (An exact aim needs none: the shot goes to the mark.)
    if (shooting && mRunnerKnown && mAim != kAimAhead && !mExact)
    {
      static const float kDir[4][2] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};
      const bool down = mAim == kAimDown || mAim == kAimDownLeft || mAim == kAimDownRight;
      const int side = mAim == kAimLeft || mAim == kAimDownLeft ? 2 : mAim == kAimRight || mAim == kAimDownRight ? 3 : -1;
      for (int arrow : {mAim == kAimUp ? 0 : -1, down ? 1 : -1, side})
      {
        if (arrow < 0)
          continue;
        const float* d = kDir[arrow];
        DrawOpts a;
        a.alpha = 0.85f;
        a.scale = scale;
        a.cull = false;
        renderer.draw(mAimArrows[std::size_t(arrow)], sx + mRunnerX + d[0] * 76.0f, sy + mRunnerY + d[1] * 92.0f, a);
      }
    }
  }

  if (!play)
  {
    const Circle c = padToggle();
    DrawOpts o;
    o.alpha = mMenuPad ? 0.9f : 0.5f;
    o.scale = c.r / (kPauseR * kBakeScale);
    o.cull = false;
    renderer.draw(mPadIcon, sx + c.x, sy + c.y, o);
  }

  if (mEditing)
  {
    const TextStyle label{30.0f, rgb(255, 255, 255), rgb(16, 12, 26), true};
    for (const auto& [r, text, col] :
      {std::tuple{kResetRect, "RESET", kPink}, std::tuple{kDoneRect, "DONE", kNeon}})
    {
      renderer.fillRect(sx + r.x, sy + r.y, r.w, r.h, withAlpha(col, 90));
      renderer.fillRect(sx + r.x, sy + r.y, r.w, 3.0f, col);
      renderer.fillRect(sx + r.x, sy + r.y + r.h - 3.0f, r.w, 3.0f, col);
      renderer.drawText(text, sx + r.x + r.w * 0.5f, sy + r.y + 14.0f, label, Align::Center);
    }
  }
}

} // namespace gr
