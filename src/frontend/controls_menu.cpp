// The CONTROLS menu: rebinding the keyboard and gamepad, the on-screen
// gamepad's size and layout, and a way back to the defaults. Also the
// ASSISTS and PLAY OPTIONS pages. All three are in SETTINGS (from the title
// screen and the pause menu); everything is saved in the profile.

#include "frontend/game.hpp"

#include <SDL.h>

#include <algorithm>
#include <cmath>

namespace gr
{

namespace
{

constexpr Color kInk = rgb(16, 12, 26);
constexpr int kListenTicks = 6 * 60; // a listen nobody answers gives up
constexpr int kPadColumn = Bindings::kKeySlots;

enum class RowKind
{
  Action,
  TouchScheme,
  TouchSize,
  TouchLayout,
  Reset,
};

// ASSISTS (page 0) and PLAY OPTIONS (page 1): profile key, label, and what
// each one does.
struct AssistRow
{
  int page;
  const char* key;
  const char* label;
  const char* help;
};
const AssistRow kAssistRows[] = {
  {0, "assist.jump", "JUMP HELP", "A jump pressed just before landing still jumps; more time at ledges."},
  {0, "assist.damage", "HALF DAMAGE", "Hits take half the hearts."},
  {0, "assist.slow", "GAME SPEED 75%", "Everything moves slower (not in levels that keep time with the music)."},
  {0, "assist.guide", "GUIDE ARROW", "A blinking arrow points to every item and bot left, then the exit (not in bonus levels)."},
  {0, "assist.hints", "HINTS", "Tips on how to get on; stuck for a minute, an arrow shows the way to the exit."},
  {0, "opt.swapdeath", "SWAP RUNNER ON DEATH", "A runner who dies is out for the level; lose them all and it starts over."},
  {1, "opt.holdfire", "HOLD TO FIRE", "Holding fire keeps shooting (rapid fire is still faster)."},
  {1, "opt.downjump", "DOWN + JUMP LEAVES A RIDE", "Off: only USE gets you out of a vehicle."},
  {1, "opt.calm", "REDUCED EFFECTS", "No screen shake and no flashes of light."},
  {1, "opt.voices", "RUNNER VOICES", "The runners talk about what they see. SAY A LINE (V) for more."},
  {1, "opt.subtitles", "VOICE SUBTITLES", "What the runners say, written at the bottom of the screen."},
  {1, "opt.depth", "2.5D GRAPHICS", "Blocks become boxes with sides and tops, with shadows (F3). Looks only: play is the same."},
};
const char* const kVoiceLevels[] = {"OFF", "QUIET", "NORMAL", "LOUD"};
constexpr int kVoiceDefault = 2;

// The rows of one page.
std::vector<const AssistRow*> assistPage(int page)
{
  std::vector<const AssistRow*> rows;
  for (const auto& row : kAssistRows)
    if (row.page == page)
      rows.push_back(&row);
  return rows;
}

} // namespace

struct Game::ControlRow
{
  RowKind kind;
  Act act;
};

std::vector<Game::ControlRow> Game::controlRows() const
{
  std::vector<ControlRow> rows;
  for (int a = 0; a < kActCount; ++a)
    rows.push_back({RowKind::Action, Act(a)});
  if (mOptions.touch)
  {
    rows.push_back({RowKind::TouchScheme, Act::Count});
    rows.push_back({RowKind::TouchSize, Act::Count});
    rows.push_back({RowKind::TouchLayout, Act::Count});
  }
  rows.push_back({RowKind::Reset, Act::Count});
  return rows;
}

void Game::openControls()
{
  mMenu = Menu::Controls;
  mListening = false;
  mControlsCursor = std::clamp(mControlsCursor, 0, int(controlRows().size()) - 1);
}

const std::vector<int>& Game::touchLayout() const
{
  static const std::vector<int> kNone;
  auto it = mProfile.controls.find("touch.layout");
  return it == mProfile.controls.end() ? kNone : it->second;
}

void Game::setTouchLayout(const std::vector<int>& offsets)
{
  // Saved when the editor closes, not on every finger move.
  mProfile.controls["touch.layout"] = offsets;
}

void Game::saveBindings()
{
  mBindings.toProfile(mProfile.controls);
  saveProfile();
}

void Game::captureKey(int scancode)
{
  if (!mListening)
    return;
  const Act act = controlRows()[std::size_t(mControlsCursor)].act;
  if (scancode == SDL_SCANCODE_ESCAPE)
  {
    mListening = false;
    sound(Sfx::MenuMove);
  }
  else if (mControlsColumn < kPadColumn)
  {
    mBindings.bindKey(act, mControlsColumn, scancode);
    saveBindings();
    mListening = false;
    sound(Sfx::MenuSelect);
  }
  mMenuHold = !mListening;
}

void Game::capturePad(int code)
{
  if (!mListening || mControlsColumn != kPadColumn)
    return;
  mBindings.bindPad(controlRows()[std::size_t(mControlsCursor)].act, code);
  saveBindings();
  mListening = false;
  mMenuHold = true;
  sound(Sfx::MenuSelect);
}

void Game::tickControls(const Input& in, bool ok, bool cancel, int dir, int side)
{
  (void)in;
  if (mMenu == Menu::TouchEdit)
  {
    // DONE on the screen reads as a back press, like Esc or B.
    if (cancel)
    {
      saveProfile();
      mMenu = Menu::Controls;
      mMenuHold = true;
      sound(Sfx::MenuSelect);
    }
    return;
  }
  if (mListening)
  {
    // Keys and pad buttons arrive through captureKey / capturePad; a touch
    // BACK or a long wait gives up.
    if (cancel || ++mListenTicks > kListenTicks)
      mListening = false;
    return;
  }

  const auto rows = controlRows();
  const int n = int(rows.size());
  mControlsCursor = (mControlsCursor + dir + n) % n;
  mControlsColumn = (mControlsColumn + side + kPadColumn + 1) % (kPadColumn + 1);
  const ControlRow& row = rows[std::size_t(mControlsCursor)];
  if (cancel)
  {
    mMenu = Menu::Settings;
    return;
  }
  if (!ok)
    return;
  sound(Sfx::MenuSelect);
  switch (row.kind)
  {
    case RowKind::Action:
      mListening = true;
      mListenTicks = 0;
      break;
    case RowKind::TouchScheme:
      mProfile.controls["touch.thumbs"] = {touchThumbs() ? 0 : 1};
      saveProfile();
      break;
    case RowKind::TouchSize:
      cycleTouchSize();
      break;
    case RowKind::TouchLayout:
      mMenu = Menu::TouchEdit;
      break;
    case RowKind::Reset:
      mBindings = Bindings::defaults();
      mProfile.controls.erase("touch.layout");
      mProfile.controls.erase("touch.thumbs");
      mProfile.touchSize = 1;
      saveBindings();
      notice("CONTROLS RESET TO THE DEFAULTS");
      break;
  }
}

std::string Game::keysHint() const
{
  auto key = [this](Act a) { return keyName(mBindings.keys[std::size_t(a)][0]); };
  auto pad = [this](Act a) {
    std::string s;
    for (int c : mBindings.pad[std::size_t(a)])
      s += (s.empty() ? "" : "/") + padName(c);
    return s.empty() ? std::string("-") : s;
  };
  return "KEYS  arrows move  -  " + key(Act::Jump) + " jump  -  " + key(Act::Fire) + " fire  -  " + key(Act::Swap) +
    " runner  -  Esc menu      PAD  stick  -  " + pad(Act::Jump) + " jump  -  " + pad(Act::Fire) + " fire  -  " +
    pad(Act::Swap) + " runner  -  Start menu";
}

void Game::renderControls()
{
  auto& r = mRenderer;
  const auto& t = theme();
  const TextStyle hint{16.0f, rgb(190, 188, 214), kInk};
  if (mMenu == Menu::TouchEdit)
  {
    // The on-screen gamepad draws itself on top, with DONE and RESET.
    r.fillRect(0, 0, float(kScreenW), float(kScreenH), rgba(0, 0, 0, 180));
    r.drawText("TOUCH LAYOUT", 640, 150, {40.0f, t.accentA, kInk, true}, Align::Center);
    r.drawText("Drag the stick and the buttons to where your thumbs want them.", 640, 214, hint, Align::Center);
    r.drawText("TOUCH PAD in CONTROLS sets their size.", 640, 240, hint, Align::Center);
    return;
  }

  // The panel is see-through, and a full table over the title's own menu
  // reads as clutter, so dim the screen further first.
  r.fillRect(0, 0, float(kScreenW), float(kScreenH), rgba(0, 0, 0, 150));
  r.draw(mSlotPanel, 140, 100);
  r.drawText("CONTROLS", 640, 116, {40.0f, t.accentA, kInk, true}, Align::Center);
  const float colX[kPadColumn + 1] = {600.0f, 770.0f, 960.0f};
  const char* const heads[kPadColumn + 1] = {"KEY", "KEY 2", "GAMEPAD"};
  for (int c = 0; c <= kPadColumn; ++c)
    r.drawText(heads[c], colX[c], 168, {15.0f, t.accentB, kInk}, Align::Center);

  const auto rows = controlRows();
  // The rows share the panel down to the help line, closer as more come.
  const float step = mOptions.touch ? 64.0f : std::min(30.0f, std::floor(360.0f / float(std::max<std::size_t>(rows.size(), 2) - 1)));
  const float textSize = mOptions.touch ? 24.0f : step < 22.0f ? 18.0f : 20.0f;
  const int first = mListening ? (mOptions.touch ? mControlsCursor / 6 * 6 : 0)
    : menuPage(int(rows.size()), mControlsCursor, 6);
  const int end = mOptions.touch ? std::min(int(rows.size()), first + 6) : int(rows.size());
  // While it listens, a tap anywhere gives up (like BACK).
  if (mListening)
    tapTarget(0, 0, float(kScreenW), float(kScreenH), [this](float, float) { tapPress(&Input::back); });
  for (int i = first; i < end; ++i)
  {
    const ControlRow& row = rows[std::size_t(i)];
    const bool sel = i == mControlsCursor;
    const float y = 196.0f + float(i - first) * step + (!mOptions.touch && row.kind != RowKind::Action ? 10.0f : 0.0f);
    if (!mListening && row.kind != RowKind::Action)
    {
      tapTarget(400, y - 4, 480, step, [this, i](float, float) {
        mControlsCursor = i;
        tapPress(&Input::confirm);
      });
    }
    else if (!mListening)
    {
      // A key or button cell: the first tap picks it, a second one listens
      // for the new key (a tap on the action's name just picks the row).
      tapTarget(180, y - 4, 330, step, [this, i](float, float) {
        if (mControlsCursor != i)
          sound(Sfx::MenuMove);
        mControlsCursor = i;
      });
      for (int c = 0; c <= kPadColumn; ++c)
        tapTarget(colX[c] - 80, y - 4, 160, step, [this, i, c](float, float) {
          if (mControlsCursor == i && mControlsColumn == c)
          {
            tapPress(&Input::confirm);
            return;
          }
          mControlsCursor = i;
          mControlsColumn = c;
          sound(Sfx::MenuMove);
        });
    }
    const TextStyle plain{textSize, t.hudText, kInk};
    const TextStyle chosen{textSize, t.accentA, kInk, true};
    if (row.kind != RowKind::Action)
    {
      if (sel || mOptions.touch)
        r.fillRect(400, y - 3, 480, step - 4, withAlpha(t.accentA, sel ? 60 : 20));
      const std::string label = row.kind == RowKind::TouchScheme
        ? (touchThumbs() ? "TOUCH: THUMB ZONES" : "TOUCH: CLASSIC BUTTONS")
        : row.kind == RowKind::TouchSize                      ? touchSizeLabel()
        : row.kind == RowKind::TouchLayout                    ? "EDIT TOUCH LAYOUT"
                                                              : "RESET TO DEFAULTS";
      r.drawText(label, 640, y, sel ? chosen : plain, Align::Center);
      continue;
    }
    r.drawText(actName(row.act), 200, y, sel ? chosen : plain);
    for (int c = 0; c <= kPadColumn; ++c)
    {
      const bool cell = sel && c == mControlsColumn;
      if (cell || mOptions.touch)
        r.fillRect(colX[c] - 80, y - 3, 160, step - 4, withAlpha(t.accentA, cell ? (mListening ? 140 : 60) : 20));
      std::string text = c < kPadColumn ? keyName(mBindings.keys[std::size_t(row.act)][std::size_t(c)])
                                        : padNames(mBindings.pad[std::size_t(row.act)]);
      if (cell && mListening)
        text = "...";
      r.drawText(text, colX[c], y, cell ? chosen : plain, Align::Center);
    }
  }

  std::string help = mOptions.touch ? "TAP a key or button, TAP it again to change it   BACK to leave"
                                    : "UP/DOWN choose   LEFT/RIGHT key or gamepad   ENTER / A change   ESC / B back";
  if (mListening)
  {
    const std::string act = actName(rows[std::size_t(mControlsCursor)].act);
    help = mControlsColumn < kPadColumn ? "PRESS A KEY FOR " + act + "   -   ESC cancels"
                                        : "PRESS A GAMEPAD BUTTON FOR " + act + "   -   ESC cancels";
    if (mOptions.touch)
      help += " (or TAP)";
  }
  r.drawText(help, 640, mOptions.touch ? 626.0f : rows.size() > 15 ? 601.0f : rows.size() > 13 ? 596.0f : 584.0f, {mListening ? 20.0f : 16.0f, mListening ? t.accentA : rgb(190, 188, 214), kInk},
    Align::Center);
}

bool Game::assistOn(const char* key) const
{
  // Subtitles, the guide arrow, the hints and 2.5D graphics are on until
  // switched off; everything else starts off.
  const std::string k = key;
  if (k == "opt.depth" && mOptions.depth >= 0)
    return mOptions.depth != 0;
  return playOption(key, k == "opt.subtitles" || k == "assist.guide" || k == "assist.hints" || k == "opt.depth");
}

bool Game::playOption(const char* key, bool fallback) const
{
  const auto it = mProfile.controls.find(key);
  return it == mProfile.controls.end() || it->second.empty() ? fallback : it->second[0] != 0;
}

void Game::toggleDepth()
{
  const bool on = !playOptions().depth;
  mOptions.depth = -1; // the profile decides from now on
  mProfile.controls["opt.depth"] = {on ? 1 : 0};
  saveProfile();
  for (World* w : {mWorld.get(), mMainWorld.get()})
    if (w)
      w->setPlayOptions(playOptions());
  notice(on ? "2.5D GRAPHICS ON  (F3)" : "2.5D GRAPHICS OFF  (F3)");
}

World::PlayOptions Game::playOptions() const
{
  World::PlayOptions o;
  o.touch = mOptions.touch;
  o.airAim = !mOptions.autoplay;
  o.holdFire = playOption("opt.holdfire");
  o.downJumpLeaves = playOption("opt.downjump");
  o.jumpHelp = playOption("assist.jump");
  o.lowDamage = playOption("assist.damage");
  o.quickRetry = !mOptions.autoplay;
  o.calm = playOption("opt.calm");
  o.swapOnDeath = playOption("opt.swapdeath");
  o.guide = assistOn("assist.guide");
  o.hints = assistOn("assist.hints");
  o.depth = assistOn("opt.depth");
  return o;
}

void Game::tickAssists(bool ok, bool cancel, int dir)
{
  const auto rows = assistPage(mAssistPage);
  const int count = int(rows.size());
  const int n = count + 1; // the rows, then BACK
  mAssistCursor = (mAssistCursor + dir + n) % n;
  if (cancel || (ok && mAssistCursor == count))
  {
    mMenu = Menu::Settings;
    mMenuHold = true;
    sound(Sfx::MenuSelect);
    return;
  }
  if (!ok)
    return;
  sound(Sfx::MenuSelect);
  const char* key = rows[std::size_t(mAssistCursor)]->key;
  if (std::string(key) == "opt.depth")
    return toggleDepth();
  if (std::string(key) == "opt.voices")
  {
    // NORMAL, LOUD, OFF, QUIET, NORMAL...
    const auto it = mProfile.controls.find(key);
    const int v = it == mProfile.controls.end() || it->second.empty() ? kVoiceDefault : it->second[0];
    mProfile.controls[key] = {(std::clamp(v, 0, 3) + 1) % 4};
    if (voiceVolume() <= 0.0f)
      mVoice.stop(mAudio);
  }
  else
  {
    mProfile.controls[key] = {assistOn(key) ? 0 : 1};
  }
  saveProfile();
  // The level being played (and one parked behind a bonus level) changes now.
  for (World* w : {mWorld.get(), mMainWorld.get()})
    if (w)
      w->setPlayOptions(playOptions());
}

void Game::renderAssists()
{
  auto& r = mRenderer;
  const auto& t = theme();
  r.fillRect(0, 0, float(kScreenW), float(kScreenH), rgba(0, 0, 0, 150));
  r.draw(mSlotPanel, 140, 100);
  const auto rows = assistPage(mAssistPage);
  const int count = int(rows.size());
  r.drawText(mAssistPage == 0 ? "ASSISTS" : "PLAY OPTIONS", 640, 116, {40.0f, t.accentA, kInk, true}, Align::Center);
  r.drawText(mAssistPage == 0 ? "They keep records and bonus stars: none of them is a cheat."
                                : "How the game plays, sounds and looks.",
    640, 168, {16.0f, t.accentB, kInk}, Align::Center);
  // The rows close up as more options join, so BACK stays above the help line.
  const float step = mOptions.touch ? 76.0f : std::min(56.0f, 360.0f / float(count));
  const int first = menuPage(count + 1, mAssistCursor, 5);
  const int end = mOptions.touch ? std::min(count + 1, first + 5) : count + 1;
  for (int i = first; i < end; ++i)
  {
    const bool sel = i == mAssistCursor;
    const float y = 196.0f + float(i - first) * step + (!mOptions.touch && i == count ? 6.0f : 0.0f);
    tapTarget(300, y - 6, 680, step - 6, [this, i](float, float) {
      if (mAssistCursor != i)
      {
        mAssistCursor = i;
        sound(Sfx::MenuMove);
        return;
      }
      tapPress(&Input::confirm);
    });
    if (sel || mOptions.touch)
      r.fillRect(300, y - 2, 680, step - 1, withAlpha(t.accentA, sel ? 60 : 20)); // the row and its help line
    const TextStyle plain{22.0f, t.hudText, kInk};
    const TextStyle chosen{22.0f, t.accentA, kInk, true};
    if (i == count)
    {
      r.drawText("BACK", 640, y, sel ? chosen : plain, Align::Center);
      continue;
    }
    const AssistRow& row = *rows[std::size_t(i)];
    std::string value = assistOn(row.key) ? ": ON" : ": OFF";
    if (std::string(row.key) == "opt.voices")
    {
      const auto it = mProfile.controls.find(row.key);
      const int v = it == mProfile.controls.end() || it->second.empty() ? kVoiceDefault : it->second[0];
      value = std::string(": ") + kVoiceLevels[std::clamp(v, 0, 3)];
    }
    r.drawText(std::string(row.label) + value, 640, y, sel ? chosen : plain, Align::Center);
    // Closer rows: the help line tucks up under its label in smaller type.
    r.drawText(row.help, 640, y + std::min(24.0f, step - 14.0f), {step < 40.0f ? 13.0f : 14.0f, rgb(190, 188, 214), kInk},
      Align::Center);
  }
  r.drawText(mOptions.touch ? "TAP a row to pick it, TAP it again to switch it   BACK to leave"
                            : "UP/DOWN choose   ENTER / A switch   ESC / B back",
    640, mOptions.touch ? 626.0f : count > 8 ? 596.0f : 584.0f, {16.0f, rgb(190, 188, 214), kInk}, Align::Center);
}

} // namespace gr
