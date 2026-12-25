// Direct touch in the menus, through the whole game: taps on the title
// screen, WORLD SELECT, runner select, the runner editor's name keyboard, the CONTROLS
// menu, the pause menu and the savegame slots, a drag down the pause menu,
// and the map. Positions are the 1280x720 picture's, as the screens draw
// themselves for a fresh profile.

#include "frontend/controls.hpp"
#include "frontend/game.hpp"
#include "frontend/touch_controls.hpp"

#include <SDL.h>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

using namespace gr;

namespace
{

int gFailures = 0;

void check(bool ok, const char* what)
{
  std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
  if (!ok)
    ++gFailures;
}

// Ticks and draws like the game's loop (taps hit what was drawn last).
void run(Game& g, int ticks, Input in = {})
{
  for (int i = 0; i < ticks; ++i)
    g.tick(in);
  g.render();
}

void tap(Game& g, float x, float y)
{
  g.tapAt(x, y);
  run(g, 2);
}

// Through the actual overlay too, with the large optional menu pad enabled.
void fingerTap(Game& g, TouchControls& touch, float x, float y)
{
  touch.configure(TouchControls::Layout::Menu, 2, g.tapScreen());
  touch.setMenuPad(true);
  touch.setMenuNavigation(g.touchNavigationTargets());
  touch.touch(1, x, y);
  touch.release(1);
  for (const auto& point : touch.takeTaps())
    g.tapAt(point.x, point.y);
  const Input in = touch.read();
  check(!in.confirm && !in.back && !in.up && !in.down,
    "navigation: a finger reaches the menu, never the overlay pad");
  run(g, 2, in);
}

Input pressed(bool Input::*button)
{
  Input in;
  in.*button = true;
  return in;
}

// The title screen's items for a fresh profile, 64 apart from NEW GAME.
float titleItem(int i)
{
  return 252.0f + 64.0f * float(i);
}

// CONTROLS, the second row of SETTINGS (DIFFICULTY, CONTROLS, ASSISTS, PLAY
// OPTIONS, BACK), at its middle.
constexpr float kSettingsControls = 232.0f + 64.0f + 15.0f;

} // namespace

int main()
{
  SDL_Init(0);
  SDL_Surface* surface = SDL_CreateRGBSurfaceWithFormat(0, kScreenW, kScreenH, 32, SDL_PIXELFORMAT_ARGB8888);
  SDL_Renderer* sdl = SDL_CreateSoftwareRenderer(surface);
  const std::string saves = "menu_taps_test_saves";
  std::filesystem::remove_all(saves);
  {
    Renderer renderer(sdl);
    GameOptions o;
    o.saveDir = saves;
    o.touch = true;
    o.noCutscenes = true;
    Game g(o, renderer, nullptr);
    TouchControls touch(renderer, true);
    run(g, 30);

    // A one-run graphics override lasts until the player changes it.
    for (int depth : {0, 1})
    {
      GameOptions options = o;
      options.saveDir = saves + "/depth" + std::to_string(depth);
      options.depth = depth;
      options.skipMenu = true;
      Profile profile;
      profile.controls["opt.depth"] = {1 - depth};
      profile.save(options.saveDir);
      Game level(options, renderer, nullptr);
      run(level, 20);
      check(level.depthOn() == bool(depth) && level.world()->playOptions().depth == bool(depth),
        "graphics: the launch override wins at startup");
      run(level, 2, pressed(&Input::pause));
      run(level, 2);
      tap(level, 1180, 340); // NEXT
      tap(level, 640, 221); // SETTINGS
      tap(level, 640, 439); // PLAY OPTIONS
      tap(level, 1180, 340); // NEXT
      tap(level, 640, 230); // 2.5D GRAPHICS
      check(level.depthOn() != bool(depth) && level.world()->playOptions().depth != bool(depth) &&
          Profile::load(options.saveDir).controls["opt.depth"] == std::vector<int>{1 - depth},
        "graphics: Play Options switches the actual level and saves the displayed choice");
      tap(level, 640, 230);
      check(level.depthOn() == bool(depth) && level.world()->playOptions().depth == bool(depth) &&
          Profile::load(options.saveDir).controls["opt.depth"] == std::vector<int>{depth},
        "graphics: switching back updates the profile on disk");
    }

    // Large title rows have pages; the disabled first-page PREV does nothing.
    fingerTap(g, touch, 100, 380);
    fingerTap(g, touch, 1180, 380); // NEXT
    fingerTap(g, touch, 1180, 380); // disabled NEXT
    fingerTap(g, touch, 100, 380); // PREV

    // A new press on a newly drawn menu should act immediately. A held
    // confirm, in contrast, must never choose the next screen's first row.
    {
      Game fast(o, renderer, nullptr);
      run(fast, 6);
      tap(fast, 640, titleItem(1));
      check(fast.worldSelect(), "fast menus: WORLD SELECT responds on the first tap");
      tap(fast, 190, 240); // Episode 1
      tap(fast, 640, 140); // Level 1
      tap(fast, 640, 400); // selected runner
      check(fast.inLevel(), "fast menus: one deliberate tap per screen starts the level");
    }
    {
      Game keys(o, renderer, nullptr);
      run(keys, 30);
      run(keys, 6, pressed(&Input::confirm));
      check(!keys.inLevel(), "fast menus: held confirm does not start the level");
      run(keys, 1);
      run(keys, 2, pressed(&Input::confirm));
      check(keys.inLevel(), "fast menus: releasing and pressing again starts immediately");
    }

    // Both fingers went down on the title. Lifting the second after
    // runner select has been drawn must not pick the runner underneath.
    {
      Game menus(o, renderer, nullptr);
      TouchControls fingers(renderer, true);
      run(menus, 30);
      auto sync = [&] {
        fingers.configure(TouchControls::Layout::Menu, menus.touchSize(), menus.tapScreen());
        fingers.setMenuNavigation(menus.touchNavigationTargets());
      };
      auto lift = [&](SDL_FingerID id) {
        fingers.release(id);
        for (const auto& point : fingers.takeTaps())
          menus.tapAt(point.x, point.y);
        run(menus, 3, fingers.read());
        sync();
      };
      sync();
      fingers.touch(1, 640, titleItem(0));
      fingers.touch(2, 640, titleItem(1));
      lift(1);
      lift(2);
      check(!menus.inLevel(), "fast menus: an old finger cannot choose the runner after redraw");
      fingers.touch(3, 640, 400);
      lift(3);
      check(menus.inLevel(), "fast menus: a new finger can still choose the runner immediately");
    }

    // SDL maps the mouse into the same logical coordinates as the renderer.
    // Ignore its duplicate of a touch, and let right click back out.
    {
      GameOptions desktop = o;
      desktop.touch = false;
      Game mouse(desktop, renderer, nullptr);
      run(mouse, 30);
      SDL_MouseButtonEvent button{};
      button.x = 640;
      button.y = 296; // WORLD SELECT
      button.button = SDL_BUTTON_LEFT;
      button.which = SDL_TOUCH_MOUSEID;
      mouse.menuClick(button);
      run(mouse, 2);
      check(!mouse.worldSelect(), "mouse: a synthetic touch click is ignored");
      button.which = 0;
      mouse.menuClick(button);
      run(mouse, 2);
      check(mouse.worldSelect(), "mouse: a left click opens World Select");
      button.button = SDL_BUTTON_RIGHT;
      mouse.menuClick(button);
      run(mouse, 2);
      check(!mouse.worldSelect(), "mouse: a right click backs out");
    }

    // WORLD SELECT: a locked episode stays shut, DEEP SPACE lists its first
    // level, BACK goes up a screen at a time.
    tap(g, 640.0f, titleItem(1));
    run(g, 20);
    check(g.worldSelect(), "world select: opens from the title screen");
    tap(g, 490.0f, 240.0f); // Episode 2, locked on a fresh profile
    check(g.worldSelect(), "world select: a locked episode does not open");
    tap(g, 790.0f, 500.0f); // DEEP SPACE
    run(g, 20);
    check(!g.worldSelect(), "world select: DEEP SPACE opens its levels");
    tap(g, 640.0f, 140.0f); // Level 43
    run(g, 20);
    run(g, 2, pressed(&Input::back));
    run(g, 2);
    check(!g.worldSelect(), "runner select backs out to the episode's levels");
    run(g, 2, pressed(&Input::back));
    run(g, 2);
    check(g.worldSelect(), "list: BACK goes back to world select");
    run(g, 20);
    run(g, 2, pressed(&Input::back));
    run(g, 20);
    check(!g.worldSelect(), "world select: BACK goes to the title screen");

    // Gamepad A both confirms a choice and jumps. The menu press must
    // finish before it counts as a new jump in the level.
    {
      Game pad(o, renderer, nullptr);
      run(pad, 30);
      tap(pad, 640, titleItem(0));
      run(pad, 24);
      Input a;
      a.confirm = a.jump = true;
      run(pad, 9, a);
      check(pad.inLevel() && pad.world()->player().state == PlayerState::OnGround,
        "gamepad: holding A on the runner card does not jump into the level");
      run(pad, 2);
      pad.pauseLevel();
      run(pad, 1, pressed(&Input::confirm));
      run(pad, 4, pressed(&Input::jump));
      check(pad.inLevel() && pad.world()->player().state == PlayerState::Jumping,
        "gamepad: a fresh jump right after resuming works");
    }

    // SETTINGS, then CONTROLS: one tap picks a cell, a second listens, any
    // tap gives up.
    tap(g, 640.0f, titleItem(5));
    tap(g, 640.0f, kSettingsControls);
    tap(g, 770.0f, 205.0f);
    check(!g.listening(), "controls: a first tap on a cell only picks it");
    tap(g, 770.0f, 205.0f);
    check(g.listening(), "controls: a second tap listens for a key");
    tap(g, 300.0f, 650.0f);
    check(!g.listening(), "controls: a tap while listening gives up");
    // Every touch setting remains reachable through large paged rows.
    tap(g, 1180.0f, 340.0f);
    tap(g, 1180.0f, 340.0f);
    tap(g, 640.0f, 196.0f + 3 * 64.0f + 40.0f);
    check(!g.touchThumbs(), "controls: a tap near the bottom of the scheme row switches scheme");
    tap(g, 640.0f, 196.0f + 3 * 64.0f + 40.0f);
    check(g.touchThumbs(), "controls: the scheme switches back");
    tap(g, 640.0f, 196.0f + 4 * 64.0f + 40.0f);
    check(g.touchSize() == 2, "controls: TOUCH PAD size is reachable on page three");
    tap(g, 640.0f, 196.0f + 5 * 64.0f + 40.0f);
    check(g.touchEditing(), "controls: EDIT TOUCH LAYOUT opens from page three");
    run(g, 2, pressed(&Input::back));
    run(g, 2);
    tap(g, 1180.0f, 340.0f);
    tap(g, 1180.0f, 340.0f); // disabled NEXT on the last page
    tap(g, 640.0f, 230.0f); // RESET TO DEFAULTS
    check(g.touchSize() == 1 && g.touchThumbs(), "controls: last-page reset restores touch defaults");
    for (int i = 0; i < 3; ++i)
      tap(g, 100.0f, 340.0f);
    run(g, 2, pressed(&Input::back)); // to SETTINGS
    run(g, 2);
    // ASSISTS and PLAY OPTIONS keep their last option and BACK reachable.
    tap(g, 640.0f, 232.0f + 2 * 64.0f + 15.0f);
    tap(g, 1180.0f, 340.0f);
    tap(g, 640.0f, 230.0f); // SWAP RUNNER ON DEATH, selected by paging
    check(Profile::load(saves).controls["opt.swapdeath"] == std::vector<int>{1},
      "assists: last-page option changes the saved preference");
    tap(g, 640.0f, 230.0f); // restore it
    tap(g, 640.0f, 310.0f);
    tap(g, 640.0f, 310.0f); // BACK to settings
    tap(g, 640.0f, 232.0f + 3 * 64.0f + 15.0f);
    tap(g, 640.0f, 230.0f); // HOLD TO FIRE
    check(Profile::load(saves).controls["opt.holdfire"] == std::vector<int>{1},
      "play options: large first row changes the saved preference");
    tap(g, 640.0f, 230.0f); // restore it
    tap(g, 1180.0f, 340.0f);
    tap(g, 640.0f, 500.0f); // blank space cannot activate an option
    check(Profile::load(saves).controls["opt.holdfire"] == std::vector<int>{0},
      "play options: blank last-page rows do nothing");
    tap(g, 640.0f, 230.0f); // 2.5D GRAPHICS (on at first), alone on the last page
    check(Profile::load(saves).controls["opt.depth"] == std::vector<int>{0},
      "play options: the last page's option changes the saved preference");
    tap(g, 640.0f, 230.0f); // restore it
    tap(g, 640.0f, 310.0f);
    tap(g, 640.0f, 310.0f); // BACK to settings
    run(g, 2, pressed(&Input::back)); // to the title screen
    run(g, 2);

    // NEW GAME, then REMIX under the card, then the name keyboard.
    g.tapAt(640.0f, titleItem(0));
    for (int i = 0; i < 25; ++i)
      g.tick({});
    // Runner select has not been drawn yet: a tap meant for the title
    // screen must not reach it (as OK, it would start the level).
    g.tapAt(640.0f, titleItem(1));
    run(g, 5);
    check(!g.inLevel(), "a tap on a screen that has gone is ignored");
    fingerTap(g, touch, 1180, 380); // Rocco
    fingerTap(g, touch, 100, 380); // Dash
    fingerTap(g, touch, 1180, 380); // Rocco again, without any swiping
    check(!g.inLevel() && !g.wantsText(), "select: PREV/NEXT only choose a runner");
    tap(g, 640.0f, 655.0f);
    run(g, 12);
    check(!g.wantsText(), "editor: open, not naming yet");
    fingerTap(g, touch, 820, 660); // NEXT, clear of the pad's BACK button
    fingerTap(g, touch, 600, 660); // PREV
    check(!g.inLevel() && !g.wantsText(), "editor: finger taps page without leaving or naming");
    tap(g, 700.0f, 108.0f);
    check(g.wantsText(), "editor: a tap on NAME opens the keyboard");
    tap(g, 300.0f + 8.5f * 68.0f, 280.0f + 4.5f * 64.0f);
    check(!g.wantsText(), "editor: a tap on DONE closes it");
    run(g, 2, pressed(&Input::back));
    run(g, 25);
    check(!g.inLevel(), "back on runner select");

    // A tap on the chosen card runs.
    tap(g, 640.0f, 400.0f);
    run(g, 5);
    check(g.inLevel(), "select: a tap on the chosen card starts the level");
    check(g.world() && g.world()->characterIndex() == 1, "select: NEXT/PREV taps picked Rocco");

    // Pause, SAVE GAME, then slot 2: picked by one tap, saved by a second.
    run(g, 60);
    run(g, 2, pressed(&Input::pause));
    run(g, 2);
    check(!g.inLevel(), "pause menu open");
    tap(g, 640.0f, 206.0f + 64.0f + 15.0f);
    tap(g, 640.0f, 296.0f);
    check(!std::filesystem::exists(saves + "/slot2.sav"), "slots: one tap only picks a slot to save over");
    tap(g, 640.0f, 296.0f);
    check(std::filesystem::exists(saves + "/slot2.sav"), "slots: a second tap saves there");
    check(g.inLevel(), "slots: saving goes back to the level");

    // The previously used slot is already highlighted when SAVE GAME reopens.
    // Highlighting alone must never count as confirmation to replace it.
    const std::string slot = slotPath(saves, 1);
    const auto original = readSave(slot);
    run(g, 20);
    run(g, 2, pressed(&Input::pause));
    run(g, 2);
    tap(g, 640, 285);
    tap(g, 640, 296);
    const auto afterTap = readSave(slot);
    check(original && afterTap && afterTap->frames == original->frames && !g.inLevel(),
      "slots: one tap on the highlighted save leaves the original intact");
    tap(g, 640, 226);
    tap(g, 640, 296);
    check(!g.inLevel() && !readSave(slotPath(saves, 0)), "slots: changing rows cancels confirmation");
    run(g, 2, pressed(&Input::back));
    run(g, 2);
    tap(g, 640, 285);
    tap(g, 640, 296);
    check(!g.inLevel(), "slots: returning from the pause menu needs a fresh confirmation");
    tap(g, 640, 296);
    const auto replaced = readSave(slot);
    check(g.inLevel() && original && replaced && replaced->frames > original->frames,
      "slots: a second tap on the same row replaces the save and resumes");
    run(g, 2, pressed(&Input::pause));
    run(g, 2);
    tap(g, 640, 349); // LOAD GAME
    tap(g, 640, 296);
    check(g.inLevel() && replaced && g.world()->stats().frames == replaced->frames + 1,
      "slots: one tap still loads and resumes");

    // On desktop an empty row needs no confirmation, but an occupied
    // one does, including when it is already selected.
    {
      GameOptions desktop = o;
      desktop.touch = false;
      desktop.skipMenu = true;
      desktop.saveDir = saves + "/desktop";
      Game keys(desktop, renderer, nullptr);
      auto press = [&](bool Input::*button) {
        keys.tick(pressed(button));
        keys.tick({});
      };
      auto openSave = [&] {
        press(&Input::pause);
        press(&Input::down);
        press(&Input::confirm);
      };
      run(keys, 16);
      openSave();
      press(&Input::confirm);
      check(keys.inLevel() && readSave(slotPath(desktop.saveDir, 0)), "slots: Enter saves an empty slot");
      openSave();
      press(&Input::confirm);
      check(!keys.inLevel(), "slots: Enter requests confirmation on an occupied slot");
      press(&Input::down);
      press(&Input::up);
      press(&Input::confirm);
      check(!keys.inLevel(), "slots: moving the cursor clears confirmation");
      press(&Input::confirm);
      check(keys.inLevel(), "slots: confirming twice saves over the occupied slot");
    }

    // A drag down the pause menu: six rows to SETTINGS, then OK, then CONTROLS.
    run(g, 2, pressed(&Input::pause));
    run(g, 2);
    g.dragBy(0.0f, -46.0f * 6.0f);
    run(g, 8);
    run(g, 2, pressed(&Input::confirm));
    run(g, 2);
    tap(g, 640.0f, kSettingsControls);
    tap(g, 600.0f, 205.0f);
    tap(g, 600.0f, 205.0f);
    check(g.listening(), "pause: a drag up six rows reaches SETTINGS, then CONTROLS");
    tap(g, 300.0f, 650.0f);
    run(g, 2, pressed(&Input::back)); // to SETTINGS
    run(g, 2);
    run(g, 2, pressed(&Input::back)); // to the pause menu
    run(g, 2);
    tap(g, 100.0f, 340.0f); // PREV returns to the first page
    tap(g, 640.0f, 206.0f + 15.0f);
    check(g.inLevel(), "pause: a tap on RESUME goes back to the level");

    // The map: a drag pans, a tap zooms, BACK closes it.
    run(g, 2, pressed(&Input::map));
    run(g, 2);
    check(!g.inLevel(), "map open");
    g.dragBy(-300.0f, 40.0f);
    tap(g, 640.0f, 360.0f);
    run(g, 2, pressed(&Input::back));
    run(g, 2);
    check(g.inLevel(), "map: BACK closes it");

    // RANDOM RUNNER: the hotkey always lands on another runner, and over a
    // dozen presses on more than two of them.
    {
      bool alwaysNew = true;
      bool seen[64] = {};
      int distinct = 0;
      for (int i = 0; i < 12; ++i)
      {
        const int before = g.world()->characterIndex();
        run(g, 2, pressed(&Input::randomRunner));
        run(g, 2);
        const int after = g.world()->characterIndex();
        alwaysNew = alwaysNew && after != before;
        if (after >= 0 && after < 64 && !seen[after])
        {
          seen[after] = true;
          ++distinct;
        }
      }
      check(alwaysNew, "random runner: never the one already playing");
      check(distinct > 2, "random runner: picks among all the runners");
    }

    // ...and on touch, from CHANGE RUNNER in the pause menu.
    {
      const int before = g.world()->characterIndex();
      run(g, 2, pressed(&Input::pause));
      run(g, 2);
      for (int i = 0; i < 5; ++i)
      {
        run(g, 2, pressed(&Input::down));
        run(g, 2);
      }
      run(g, 2, pressed(&Input::confirm));
      run(g, 2);
      check(!g.inLevel(), "change runner menu open");
      fingerTap(g, touch, 1180, 380);
      fingerTap(g, touch, 100, 380);
      fingerTap(g, touch, 1180, 380);
      check(!g.inLevel(), "change runner: PREV/NEXT do not confirm a swap");
      tap(g, 640, 300);
      check(g.inLevel() && g.world()->characterIndex() == (before + 1) % characterCount(),
        "change runner: PREV/NEXT select the runner confirmed by tapping the middle");
      const int beforeRandom = g.world()->characterIndex();
      run(g, 2, pressed(&Input::pause));
      run(g, 2);
      for (int i = 0; i < 5; ++i)
      {
        run(g, 2, pressed(&Input::down));
        run(g, 2);
      }
      run(g, 2, pressed(&Input::confirm));
      run(g, 2);
      tap(g, 640.0f, 514.0f);
      check(g.inLevel(), "change runner: a tap on RANDOM RUNNER goes back to the level");
      check(g.world()->characterIndex() != beforeRandom, "...as another runner");
    }

    // Follow a held finger through the real input latch and the blaster.
    // The muzzle recoils for one logic frame per shot.
    {
      GameOptions aimOptions = o;
      aimOptions.skipMenu = true;
      aimOptions.saveDir = saves + "/aim";
      Game aim(aimOptions, renderer, nullptr);
      run(aim, 20);
      TouchControls controls(renderer, true);
      controls.configure(TouchControls::Layout::Play, 1);
      float x = 0, y = 0;
      check(aim.runnerOnScreen(x, y), "aim: runner is visible");
      controls.setRunner(x, y, true);
      auto shots = [&](int frames) {
        int count = 0;
        for (int i = 0; i < frames; ++i)
        {
          for (int tick = 0; tick < kTicksPerLogicFrame; ++tick)
            aim.tick(controls.read());
          if (aim.world()->player().recoil)
            ++count;
        }
        return count;
      };
      controls.touch(1, 900, 260, 1000);
      controls.advance(1100);
      check(shots(10) == 4, "aim: holding a spot repeats the blaster without HOLD TO FIRE");
      controls.release(1);
      check(shots(4) == 0, "aim: lifting stops automatic fire");
      controls.touch(2, 900, 260, 2000);
      controls.release(2);
      check(shots(5) == 1, "aim: a short tap still fires only once");
      controls.touch(3, 1160, 580, 3000); // the thumb scheme's fire mark
      controls.advance(3100);
      check(shots(7) == 3, "aim: holding the fire mark repeats straight ahead");
      controls.release(3);
      shots(1);
      controls.setThumbs(false);
      controls.touch(4, 988, 628, 4000); // classic Fire
      check(shots(7) == 1, "aim: classic Fire still respects HOLD TO FIRE being off");
      controls.release(4);
    }

    // Double-tap the actual tank drawn by a real Game, using the same target
    // bounds and Input path as syncTouch and the windowed loop.
    const std::string vehicleFile = saves + "/vehicle.txt";
    {
      std::ofstream file(vehicleFile);
      file << "name=DOUBLE TAP TEST\ntheme=neon_rooftops\n[map]\n";
      for (int y = 0; y < 16; ++y)
      {
        std::string row(64, y == 0 || y >= 14 ? '#' : '.');
        row.front() = row.back() = '#';
        if (y == 13)
        {
          row[2] = 'P';
          row[60] = 'X';
        }
        file << row << '\n';
      }
      file << "[entities]\n@ tank 3 13\n";
    }
    GameOptions vehicleOptions = o;
    vehicleOptions.levelPath = std::filesystem::absolute(vehicleFile).string();
    vehicleOptions.skipMenu = true;
    vehicleOptions.saveDir = saves + "/vehicle_saves";
    for (bool thumbs : {false, true})
    {
      Game vehicle(vehicleOptions, renderer, nullptr);
      run(vehicle, 20);
      run(vehicle, 4, pressed(&Input::use));
      run(vehicle, 4);
      check(vehicle.world()->riding(), "double-tap: a real Game boards the tank");
      SDL_FRect bounds{};
      const int target = vehicle.vehicleOnScreen(bounds);
      check(target >= 0 && bounds.w > 0 && bounds.h > 0, "double-tap: the drawn vehicle supplies a touch target");
      if (target < 0)
        continue;
      TouchControls controls(renderer, true);
      controls.configure(TouchControls::Layout::Play, 1);
      controls.setThumbs(thumbs);
      controls.setVehicle(true, vehicle.world()->canLeaveVehicle());
      controls.setVehicleTarget(bounds, target);
      const float x = bounds.x + bounds.w * 0.5f, y = bounds.y + bounds.h * 0.5f;
      controls.touch(1, x, y, 1000);
      controls.release(1);
      const Input first = controls.read();
      check(!first.use, "double-tap: one tap does not get out");
      run(vehicle, 4, first);
      controls.touch(1, x + 8, y + 6, 1200);
      controls.release(1);
      const Input second = controls.read();
      check(second.use, "double-tap: the second tap produces USE");
      run(vehicle, 4, second);
      run(vehicle, 4);
      check(!vehicle.world()->riding(), "double-tap: the runner actually gets out of the tank");
      check(vehicle.vehicleOnScreen(bounds) < 0, "double-tap: leaving removes the vehicle's target");
    }

    // A custom Pause binding can also mean Back. Only Escape or system
    // Back should quit from either entry screen.
    Controls keyboard;
    Bindings bindings = Bindings::defaults();
    bindings.bindKey(Act::Pause, 0, SDL_SCANCODE_BACKSPACE);
    keyboard.setBindings(bindings);
    auto key = [&](SDL_Scancode code) {
      Uint8 keys[SDL_NUM_SCANCODES] = {};
      keys[code] = 1;
      return keyboard.readKeys(keys, true);
    };
    const Input rebound = key(SDL_SCANCODE_BACKSPACE);
    check(rebound.pause && rebound.back && !rebound.escape, "title: Backspace can pause without becoming Escape");
    for (bool campaign : {true, false})
    {
      GameOptions options = o;
      if (!campaign)
        options.levelPath = std::string(GR_DATA_DIR) + "/levels/level1.txt";
      Game title(options, renderer, nullptr);
      run(title, 30);
      check(title.tick(pressed(&Input::pause)), "title: Pause alone does not quit");
      title.tick({});
      check(title.tick(rebound), "title: a remapped Pause and Back does not quit");
      title.tick({});
      check(!title.tick(key(SDL_SCANCODE_ESCAPE)), "title: Escape still quits");
      Game phone(options, renderer, nullptr);
      run(phone, 30);
      check(!phone.tick(key(SDL_SCANCODE_AC_BACK)), "title: system Back still quits");
    }
  }
  std::filesystem::remove_all(saves);
  SDL_DestroyRenderer(sdl);
  SDL_FreeSurface(surface);
  SDL_Quit();
  if (gFailures == 0)
    std::puts("all passed");
  return gFailures == 0 ? 0 : 1;
}
