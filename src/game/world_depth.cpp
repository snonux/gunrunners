// 2.5D GRAPHICS (F3, the title screen, PLAY OPTIONS; --depth / --flat): a
// 3D feel for the 2D playfield, drawing only. Every block is a box reaching
// back into the screen towards one vanishing point, so walking past it shows
// its top, bottom or sides turning; blocks cast a soft shadow on the scenery
// behind them; a haze pushes that scenery back; actors throw a shadow on the
// floor they stand over; moving platforms get a deck; neon signs become lit
// slabs; a few dark near boxes slide past along the bottom edge. Collision,
// cameras and the bot see none of it: the front faces are exactly the blocks
// of the flat game.

#include "game/world.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>

namespace gr
{

namespace
{

constexpr float kCellPx = float(kCellSize) * kPixelScale; // 32
constexpr float kTilePx = float(kTileSize) * kPixelScale; // 64

// How far back the boxes reach, as the share of the way from a front
// corner to the vanishing point, and where that point sits on the screen
// (a little above the middle, so the floors the runners stand on show their
// tops). GR_DEPTH_K and GR_DEPTH_VPY override them for tuning.
float envOr(const char* name, float fallback)
{
  const char* v = std::getenv(name);
  return v && *v ? float(std::atof(v)) : fallback;
}
float depthK()
{
  static const float k = std::clamp(envOr("GR_DEPTH_K", 0.15f), 0.0f, 0.5f);
  return k;
}
float vanishX() { return float(kScreenW) * 0.5f; }
float vanishY()
{
  static const float y = envOr("GR_DEPTH_VPY", 300.0f);
  return y;
}

Color shade(float f, int alpha = 255)
{
  const int v = int(std::clamp(f, 0.0f, 1.0f) * 255.0f + 0.5f);
  return rgba(v, v, v, alpha);
}

Color scaled(Color c, float f, int alpha)
{
  auto ch = [&](int v) { return int(std::clamp(float(v) * f, 0.0f, 255.0f)); };
  return rgba(ch(redOf(c)), ch(greenOf(c)), ch(blueOf(c)), alpha);
}

struct Face
{
  float dist2;          // its middle's distance from the vanishing point, squared
  const Texture* tex;
  Renderer::QuadCorner q[4];
  bool startEdge, endEdge; // outline the receding edge at q0-q3 / q1-q2 (the run of faces ends there)
};

constexpr Color kEdgeInk = rgba(8, 6, 18, 200); // the art's own outline ink
constexpr float kEdgeW = 2.0f;

} // namespace

bool World::depthOn() const
{
  // Not where the picture is not a side view of blocks (top-down rides, the
  // wireframe debug view, split screens, the pinball table, flights).
  return mPlay.depth && !mTop.on && !mZero.wireframe && !mManor.split.on && !mPinball && !mFlight;
}

// A block that is a box in the 2.5D look: any solid block, the ones a
// level's own art draws (city buildings, crates, shutters, ...) too, whose
// sides then take the theme's block art; not the switching layers (they
// have their own slabs) or the props that sit in blocks (mirror ball,
// speakers), which are round things, not boxes.
bool World::depthPlainSolid(int tx, int ty) const
{
  if (tx < 0 || ty < 0 || tx >= mLevel->width || ty >= mLevel->height)
    return false;
  if (mMap.block(tx, ty) != Tile::Solid || mLayerMask[std::size_t(ty * mLevel->width + tx)])
    return false;
  for (const auto& b : mBreakables)
    if (b.look != 0 && b.look != 3 && b.look != 6 && !b.broken && tx >= b.x0 && tx <= b.x1 && ty >= b.y0 && ty <= b.y1)
      return false;
  return true;
}

// Before the playfield: a haze over the scenery, so it sits further back,
// and the blocks' soft shadow on it (down and right of each, the light
// coming from the top left).
void World::drawDepthBehind(Renderer& r, float camX, float camY) const
{
  if (!depthOn())
    return;
  r.fillRect(0, 0, float(kScreenW), float(kScreenH), scaled(mTheme.skyMid, 0.5f, 64));

  // A grid of half blocks over the screen (and a margin), smooth filtered.
  constexpr float kCell = kCellPx;
  const float ox = std::floor(camX / kCell) * kCell - 2.0f * kCell; // world x of the grid's left edge
  const float oy = std::floor(camY / kCell) * kCell - 2.0f * kCell;
  const int cols = int(float(kScreenW) / kCell) + 5;
  const int rows = int(float(kScreenH) / kCell) + 5;
  std::vector<float> a(std::size_t(cols * rows), 0.0f);
  constexpr float kReach = 1.6f * kCellPx; // how far the shadow spreads past a block's edge
  constexpr float kDark = 0.62f;
  for (int j = 0; j < rows; ++j)
    for (int i = 0; i < cols; ++i)
    {
      const float wx = ox + (float(i) + 0.5f) * kCell, wy = oy + (float(j) + 0.5f) * kCell;
      const int tx = int(std::floor(wx / kTilePx)), ty = int(std::floor(wy / kTilePx));
      float best = 1e9f;
      for (int dy = -1; dy <= 1 && best > 0.0f; ++dy)
        for (int dx = -1; dx <= 1; ++dx)
        {
          if (!depthPlainSolid(tx + dx, ty + dy))
            continue;
          const float x0 = float(tx + dx) * kTilePx, y0 = float(ty + dy) * kTilePx;
          const float ex = std::max({x0 - wx, 0.0f, wx - (x0 + kTilePx)});
          const float ey = std::max({y0 - wy, 0.0f, wy - (y0 + kTilePx)});
          best = std::min(best, std::sqrt(ex * ex + ey * ey));
        }
      if (best < kReach)
      {
        const float f = 1.0f - best / kReach;
        a[std::size_t(j * cols + i)] = kDark * f * f;
      }
    }
  r.drawAlphaGrid(a, cols, rows, ox - camX + 18.0f, oy - camY + 26.0f, kCell, kCell, rgb(4, 2, 10));
}

// The boxes' visible sides, before their front faces: the top of a block
// below the vanishing point, the bottom of one above it, the side facing
// it, each where the next block does not cover it. Textured with the
// block's own art squeezed into the depth, darker towards the back. Drawn
// furthest from the vanishing point first, so nearer sides overlap them.
void World::drawDepthFaces(Renderer& r, float camX, float camY) const
{
  if (!depthOn())
    return;
  const float k = depthK();
  const float vx = vanishX(), vy = vanishY();
  // Blocks just off screen still show sides reaching into it.
  const int tx0 = std::max(0, int(camX / kTilePx) - 3);
  const int ty0 = std::max(0, int(camY / kTilePx) - 3);
  const int tx1 = std::min(mLevel->width - 1, int((camX + float(kScreenW)) / kTilePx) + 3);
  const int ty1 = std::min(mLevel->height - 1, int((camY + float(kScreenH)) / kTilePx) + 3);
  const Texture& platformTex = mLevel->flag("clouds") ? mArt.cloud : mArt.platform;

  auto back = [&](float x, float y, float& bx, float& by) {
    bx = x + (vx - x) * k;
    by = y + (vy - y) * k;
  };
  static thread_local std::vector<Face> faces;
  faces.clear();
  // One face: front edge (ax, ay)-(bx, by), receding to the vanishing point;
  // u/v of the front and back edges' ends.
  auto add = [&](const Texture* tex, float ax, float ay, float bx2, float by2, const float (&uv)[8], Color front,
               Color rear, bool startEdge, bool endEdge) {
    float cx, cy, dx, dy;
    back(ax, ay, cx, cy);
    back(bx2, by2, dx, dy);
    Face f;
    f.tex = tex;
    const float mx = (ax + bx2 + cx + dx) * 0.25f - vx, my = (ay + by2 + cy + dy) * 0.25f - vy;
    f.dist2 = mx * mx + my * my;
    f.q[0] = {ax, ay, uv[0], uv[1], front};
    f.q[1] = {bx2, by2, uv[2], uv[3], front};
    f.q[2] = {dx, dy, uv[4], uv[5], rear};
    f.q[3] = {cx, cy, uv[6], uv[7], rear};
    f.startEdge = startEdge;
    f.endEdge = endEdge;
    faces.push_back(f);
  };

  constexpr float kDepthTex = 0.28f; // how much of the texture's edge the depth shows
  for (int ty = ty0; ty <= ty1; ++ty)
    for (int tx = tx0; tx <= tx1; ++tx)
    {
      const float x = float(tx) * kTilePx - camX, y = float(ty) * kTilePx - camY;
      const float x2 = x + kTilePx, y2 = y + kTilePx;
      const Tile t = mMap.block(tx, ty);
      if (t == Tile::Platform && !mLayerMask[std::size_t(ty * mLevel->width + tx)])
      {
        if (&platformTex == &mArt.cloud)
          continue; // clouds stay soft puffs
        // A one-way platform: a thin deck, so only its top shows, from
        // where the art's deck starts.
        const int top = std::max(0, platformTex.opaqueTop());
        const int bottom = platformTex.opaqueBottom() > top ? platformTex.opaqueBottom() : platformTex.h();
        const float dy = y - platformTex.anchorY() + float(top);
        if (dy > vy && mMap.block(tx, ty - 1) != Tile::Solid)
        {
          const float v0 = float(top) / float(platformTex.h());
          const float v1 = (float(top) + float(bottom - top) * 0.6f) / float(platformTex.h());
          const float uv[8] = {0, v0, 1, v0, 1, v1, 0, v1};
          add(&platformTex, x, dy, x2, dy, uv, shade(1.0f), shade(0.62f), mMap.block(tx - 1, ty) != Tile::Platform,
            mMap.block(tx + 1, ty) != Tile::Platform);
        }
        continue;
      }
      if (!depthPlainSolid(tx, ty))
        continue;
      // As drawTiles: deeper blocks are darker.
      int depth = 0;
      while (depth < 3 && mMap.block(tx, ty - depth - 1) == Tile::Solid)
        ++depth;
      static constexpr float kShade[4] = {1.0f, 0.82f, 0.69f, 0.57f};
      const float s = kShade[depth];
      const int hx = mTower.wrap ? (((tx - mTower.rot / kCellsPerTile) % mLevel->width) + mLevel->width) % mLevel->width : tx;
      const auto h = (hash2(hx, ty) >> 8) % 10u;
      const Texture* tex = &mArt.solid[h < 7u ? 0u : (h < 9u ? 1u : 2u)];
      auto solidAt = [&](int i, int j) { return mMap.block(i, j) == Tile::Solid; };
      // Whether block (i, j) has a face on the side (di, dj): a plain block
      // with no block there. A run of faces is outlined where it ends.
      auto faced = [&](int i, int j, int di, int dj) { return depthPlainSolid(i, j) && !solidAt(i + di, j + dj); };
      if (y > vy && !solidAt(tx, ty - 1))
      {
        const float uv[8] = {0, 0, 1, 0, 1, kDepthTex, 0, kDepthTex};
        add(tex, x, y, x2, y, uv, shade(1.0f * s), shade(0.62f * s), !faced(tx - 1, ty, 0, -1), !faced(tx + 1, ty, 0, -1));
      }
      if (y2 < vy && !solidAt(tx, ty + 1))
      {
        const float uv[8] = {0, 1, 1, 1, 1, 1 - kDepthTex, 0, 1 - kDepthTex};
        add(tex, x, y2, x2, y2, uv, shade(0.45f * s), shade(0.28f * s), !faced(tx - 1, ty, 0, 1), !faced(tx + 1, ty, 0, 1));
      }
      if (x > vx && !solidAt(tx - 1, ty))
      {
        const float uv[8] = {0, 0, 0, 1, kDepthTex, 1, kDepthTex, 0};
        add(tex, x, y, x, y2, uv, shade(0.7f * s), shade(0.42f * s), !faced(tx, ty - 1, -1, 0), !faced(tx, ty + 1, -1, 0));
      }
      if (x2 < vx && !solidAt(tx + 1, ty))
      {
        const float uv[8] = {1, 0, 1, 1, 1 - kDepthTex, 1, 1 - kDepthTex, 0};
        add(tex, x2, y, x2, y2, uv, shade(0.7f * s), shade(0.42f * s), !faced(tx, ty - 1, 1, 0), !faced(tx, ty + 1, 1, 0));
      }
    }
  // Neon signs and other switching blocks (Level 1's signs, ...): a box
  // the size of the sign while it is solid, its top lit by the tubes.
  for (const auto& l : mLayers)
  {
    if (!l.solid || l.style == 2 || (l.style >= 3 && l.style <= 7))
      continue;
    if (mGarden.cycle && (l.id.rfind("day_", 0) == 0 || l.id.rfind("dusk_", 0) == 0))
      continue;
    if (mDish.on && l.driver == LayerDriver::Script)
      continue;
    const float x = float(l.x0) * kTilePx - camX, y = float(l.y0) * kTilePx - camY;
    const float x2 = float(l.x1 + 1) * kTilePx - camX, y2 = float(l.y1 + 1) * kTilePx - camY;
    if (x > float(kScreenW) + 200.0f || x2 < -200.0f || y > float(kScreenH) + 200.0f || y2 < -200.0f)
      continue;
    float lit = 1.0f;
    if (l.driver == LayerDriver::Lit)
      lit = l.beats[std::size_t(beatOfFrame(mStats.frames))] ? 1.0f : 0.25f;
    const Color board = rgb(20, 10, 36);
    const Color glow = lerpColor(rgb(60, 50, 80), l.color, 0.6f * lit);
    const float uv[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    if (y > vy)
      add(nullptr, x + 2, y + 2, x2 - 2, y + 2, uv, glow, scaled(glow, 0.45f, 255), true, true);
    if (y2 < vy)
      add(nullptr, x + 2, y2, x2 - 2, y2, uv, scaled(board, 1.4f, 255), board, true, true);
    if (x > vx)
      add(nullptr, x + 2, y + 2, x + 2, y2, uv, scaled(glow, 0.55f, 255), board, true, true);
    if (x2 < vx)
      add(nullptr, x2 - 2, y + 2, x2 - 2, y2, uv, scaled(glow, 0.55f, 255), board, true, true);
  }

  std::sort(faces.begin(), faces.end(), [](const Face& a, const Face& b) { return a.dist2 > b.dist2; });
  for (const auto& f : faces)
  {
    r.drawQuad(f.tex, f.q);
    // Inked like the art: the back edge, and the receding edges where a
    // run of faces ends.
    r.drawLine(f.q[2].x, f.q[2].y, f.q[3].x, f.q[3].y, kEdgeW, kEdgeInk);
    if (f.startEdge)
      r.drawLine(f.q[0].x, f.q[0].y, f.q[3].x, f.q[3].y, kEdgeW, kEdgeInk);
    if (f.endEdge)
      r.drawLine(f.q[1].x, f.q[1].y, f.q[2].x, f.q[2].y, kEdgeW, kEdgeInk);
  }
}

// One soft shadow on the floor under a thing at (x, feetY) (screen), `w`
// wide: on the top of the first block below it, set back a little into
// that top's depth, smaller and fainter the higher the thing is over it.
void World::drawDepthBlob(Renderer& r, float camX, float camY, float x, float feetY, float w) const
{
  const int tx = int(std::floor((x + camX) / kTilePx));
  int ty = int(std::floor((feetY + camY - 1.0f) / kTilePx));
  if (tx < 0 || tx >= mLevel->width)
    return;
  ty = std::max(ty, 0);
  int floorTy = -1;
  for (int j = ty; j < std::min(mLevel->height, ty + 6); ++j)
  {
    const Tile t = mMap.block(tx, j);
    if (t == Tile::Solid || t == Tile::Platform)
    {
      if (float(j) * kTilePx - camY >= feetY - 2.0f)
      {
        floorTy = j;
        break;
      }
    }
  }
  if (floorTy < 0)
    return;
  const float fy = float(floorTy) * kTilePx - camY; // the floor's front edge
  const float height = std::max(0.0f, fy - feetY);
  const float lift = std::clamp(1.0f - height / (5.0f * kTilePx), 0.0f, 1.0f);
  if (lift <= 0.0f)
    return;
  // The top's depth there: how far back (up the screen) it reaches.
  const float topDepth = fy > vanishY() ? (fy - vanishY()) * depthK() : 0.0f;
  const float cy = fy - std::max(4.0f, topDepth * 0.45f);
  const float hw = w * 0.5f * (0.55f + 0.45f * lift);
  const float hh = std::max(5.0f, topDepth * 0.42f + 3.0f) * (0.6f + 0.4f * lift);
  const Texture& blob = mArt.glow[2];
  const int a = int(255.0f * lift);
  const Color c = rgba(0, 0, 0, a);
  const Renderer::QuadCorner q[4] = {
    {x - hw, cy - hh, 0, 0, c},
    {x + hw, cy - hh, 1, 0, c},
    {x + hw, cy + hh, 1, 1, c},
    {x - hw, cy + hh, 0, 1, c},
  };
  r.drawQuad(&blob, q);
}

// After the blocks, before anything stands on them: the actors' shadows.
void World::drawDepthShadows(Renderer& r, float camX, float camY, float alpha) const
{
  if (!depthOn())
    return;
  for (const auto& e : mEnemies)
  {
    if (!e.alive)
      continue;
    const float x = e.drawX * kCellPx + float(e.w) * kCellPx * 0.5f - camX;
    const float y = (e.drawY + 1.0f) * kCellPx - camY;
    if (x < -160.0f || x > float(kScreenW) + 160.0f)
      continue;
    drawDepthBlob(r, camX, camY, x, y, float(e.w) * kCellPx * 1.2f);
  }
  for (const auto& b : mBoxes)
  {
    if (!b.alive)
      continue;
    const float x = (float(b.x) + 1.0f) * kCellPx - camX;
    if (x > -160.0f && x < float(kScreenW) + 160.0f)
      drawDepthBlob(r, camX, camY, x, float(b.y + 1) * kCellPx - camY, 2.6f * kCellPx);
  }
  for (const auto& v : mVehicles)
  {
    const float x = (float(v.prevX) + float(v.x - v.prevX) * alpha + float(v.w) * 0.5f) * kCellPx - camX;
    const float y = (float(v.prevY + 1) + float(v.y - v.prevY) * alpha) * kCellPx - camY;
    if (x > -300.0f && x < float(kScreenW) + 300.0f)
      drawDepthBlob(r, camX, camY, x, y, float(v.w) * kCellPx * 1.1f);
  }
  const auto& p = mPlayer;
  if (!p.hidden && p.tube < 0 && p.vehicle < 0)
  {
    const float x = (float(p.prevX) + float(p.x - p.prevX) * alpha + 1.5f) * kCellPx - camX;
    const float y = (float(p.prevY + 1) + float(p.y - p.prevY) * alpha) * kCellPx - camY;
    drawDepthBlob(r, camX, camY, x, y, 4.0f * kCellPx);
  }
}

// Moving platforms (lifts, gondolas, path platforms), before they are
// drawn: the same boxes as the blocks, as thick as their deck.
void World::drawDepthPlatforms(Renderer& r, float camX, float camY, float alpha) const
{
  if (!depthOn())
    return;
  const float k = depthK(), vx = vanishX(), vy = vanishY();
  const Texture& tex = mArt.platform;
  const int top = std::max(0, tex.opaqueTop());
  const int bottom = tex.opaqueBottom() > top ? tex.opaqueBottom() : tex.h();
  auto back = [&](float x, float y, float& bx, float& by) {
    bx = x + (vx - x) * k;
    by = y + (vy - y) * k;
  };
  // One face from the front edge (ax, ay)-(bx, by), flat coloured.
  auto face = [&](const Texture* t, float ax, float ay, float bx, float by, const float (&uv)[8], Color front, Color rear) {
    float cx, cy, dx, dy;
    back(ax, ay, cx, cy);
    back(bx, by, dx, dy);
    const Renderer::QuadCorner q[4] = {
      {ax, ay, uv[0], uv[1], front},
      {bx, by, uv[2], uv[3], front},
      {dx, dy, uv[4], uv[5], rear},
      {cx, cy, uv[6], uv[7], rear},
    };
    r.drawQuad(t, q);
    r.drawLine(cx, cy, dx, dy, kEdgeW, kEdgeInk);
    r.drawLine(ax, ay, cx, cy, kEdgeW, kEdgeInk);
    r.drawLine(bx, by, dx, dy, kEdgeW, kEdgeInk);
  };
  for (std::size_t i = 0; i < mPlatforms.size(); ++i)
  {
    const auto& pl = mPlatforms[i];
    // As drawPlatforms: the ones a level's own art draws are left to it.
    if (pl.once || pl.mode == PlatformMode::Sink || pl.mode == PlatformMode::Rise || pl.id.rfind("plate:", 0) == 0 ||
        pl.id == "seedhead" || pl.fleet || pl.crane || (mDish.on && pl.dead))
      continue;
    if (mFly.on && std::any_of(mFly.trusses.begin(), mFly.trusses.end(), [&](const auto& t) { return t.platform == int(i); }))
      continue;
    const float x = (float(pl.prevX) + (float(pl.x) - float(pl.prevX)) * alpha) * kCellPx - camX;
    const float y = (float(pl.prevY) + (float(pl.y) - float(pl.prevY)) * alpha) * kCellPx - camY;
    const float w = float(pl.w) * kCellPx;
    if (x > float(kScreenW) + 200.0f || x + w < -200.0f || y > float(kScreenH) + 200.0f || y < -200.0f)
      continue;
    const bool gondola = pl.mode == PlatformMode::Pulley || mFreeFall;
    const float y0 = gondola ? y : y - tex.anchorY() + float(top);
    const float y1 = gondola ? y + 16.0f : y - tex.anchorY() + float(bottom);
    const Texture* t = gondola ? nullptr : &tex;
    const Color steel = gondola ? rgb(150, 170, 205) : shade(1.0f), steelRear = gondola ? rgb(60, 70, 96) : shade(0.6f);
    const float v0 = float(top) / float(tex.h()), v1 = float(bottom) / float(tex.h());
    if (y0 > vy)
    {
      const float uv[8] = {0, v0, 1, v0, 1, v0 + (v1 - v0) * 0.6f, 0, v0 + (v1 - v0) * 0.6f};
      face(t, x, y0, x + w, y0, uv, steel, steelRear);
    }
    if (y1 < vy)
    {
      const float uv[8] = {0, v1, 1, v1, 1, v1, 0, v1};
      face(nullptr, x, y1, x + w, y1, uv, rgb(40, 44, 60), rgb(20, 22, 32));
    }
    const Color sideFront = gondola ? rgb(90, 104, 136) : scaled(mTheme.platform, 0.8f, 255);
    const Color sideRear = scaled(sideFront, 0.5f, 255);
    if (x > vx)
    {
      const float uv[8] = {0, v0, 0, v1, 0.2f, v1, 0.2f, v0};
      face(t, x, y0, x, y1, uv, sideFront, sideRear);
    }
    if (x + w < vx)
    {
      const float uv[8] = {1, v0, 1, v1, 0.8f, v1, 0.8f, v0};
      face(t, x + w, y0, x + w, y1, uv, sideFront, sideRear);
    }
  }
}

// Over the playfield, under the HUD: dark shapes much nearer than the
// play plane, built from the level's own blocks, sliding past faster than
// the level, only a low strip along the bottom edge so they hide no play.
void World::drawDepthFront(Renderer& r, float camX) const
{
  if (!depthOn())
    return;
  constexpr float kParallax = 1.55f; // how much faster than the play plane they pass
  constexpr float kSpacing = 760.0f; // a slot per this much of their plane
  constexpr float kScale = 1.7f;
  const float block = kTilePx * kScale;
  const float fx = camX * kParallax;
  const int n0 = int(std::floor(fx / kSpacing)) - 1, n1 = int(std::floor((fx + float(kScreenW)) / kSpacing)) + 1;
  // Boxes like the play plane's, but nearer: their tops and inner sides
  // reach further towards the vanishing point, and they are darker (out of
  // the light), with a lit rim along the top.
  const float k = depthK() * 0.45f; // kept thin: a near top would cover the play behind it
  const float vx = vanishX(), vy = vanishY();
  const Color rim = scaled(mTheme.trimGlow, 0.9f, 110);
  for (int n = n0; n <= n1; ++n)
  {
    const auto h = hash2(int(hash2(n, 977)), n); // hashed twice: once is too regular for neighbouring n
    if (h % 10u < 4u)
      continue; // an empty slot
    const int cols = 1 + int((h >> 4) % 3u);
    const float x0 = float(n) * kSpacing + float((h >> 8) % 300u) - fx;
    // 40 to 70 px of the front shows.
    const float top = float(kScreenH) - 40.0f - float((h >> 12) % 4u) * 10.0f;
    const float x1 = x0 + float(cols) * block, bottom = top + block;
    const Texture* tex = &mArt.solid[(h >> 20) % 3u];
    auto backOf = [&](float px, float py, float& bx, float& by) {
      bx = px + (vx - px) * k;
      by = py + (vy - py) * k;
    };
    float ax, ay, bx, by;
    // The inner side (towards the middle of the screen).
    const bool leftOfVp = x1 < vx;
    const float sx = leftOfVp ? x1 : x0;
    if ((leftOfVp && x1 < vx) || (!leftOfVp && x0 > vx))
    {
      backOf(sx, top, ax, ay);
      backOf(sx, bottom, bx, by);
      const float u0 = leftOfVp ? 1.0f : 0.0f, u1 = leftOfVp ? 0.6f : 0.4f;
      const Renderer::QuadCorner q[4] = {
        {sx, top, u0, 0, shade(0.3f)},
        {sx, bottom, u0, 1, shade(0.3f)},
        {bx, by, u1, 1, shade(0.16f)},
        {ax, ay, u1, 0, shade(0.16f)},
      };
      r.drawQuad(tex, q);
    }
    // The top, catching the light.
    for (int c = 0; c < cols; ++c)
    {
      const float cx0 = x0 + float(c) * block, cx1 = cx0 + block;
      backOf(cx0, top, ax, ay);
      backOf(cx1, top, bx, by);
      const Renderer::QuadCorner q[4] = {
        {cx0, top, 0, 0, shade(0.62f)},
        {cx1, top, 1, 0, shade(0.62f)},
        {bx, by, 1, 0.4f, shade(0.34f)},
        {ax, ay, 0, 0.4f, shade(0.34f)},
      };
      r.drawQuad(tex, q);
    }
    backOf(x0, top, ax, ay);
    backOf(x1, top, bx, by);
    r.drawLine(ax, ay, bx, by, kEdgeW, kEdgeInk);
    // The fronts, in shadow.
    DrawOpts o;
    o.scale = kScale;
    o.tint = shade(0.26f);
    for (int c = 0; c < cols; ++c)
      r.draw(*tex, x0 + float(c) * block, top, o);
    r.fillRect(x0, top, x1 - x0, 3.0f, rim);
  }
}

} // namespace gr
