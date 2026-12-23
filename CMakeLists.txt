cmake_minimum_required(VERSION 3.16)
project(Gunrunners VERSION 0.12.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

if(ANDROID)
  include(android/android.cmake)
elseif(EMSCRIPTEN)
  include(web/web.cmake)
else()
  find_package(SDL2 REQUIRED)
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(CAIRO REQUIRED IMPORTED_TARGET cairo)
  find_package(CURL REQUIRED)
endif()

add_library(gunrunners_core STATIC
  src/base/atomic_file.cpp
  src/render/color.cpp
  src/render/renderer.cpp
  src/render/vector.cpp
  src/assets/art.cpp
  src/assets/enemy_art.cpp
  src/assets/art_alien.cpp
  src/assets/art_city.cpp
  src/assets/art_toon.cpp
  src/assets/art_signal.cpp
  src/assets/art_trench.cpp
  src/assets/art_storm.cpp
  src/assets/art_fleet34.cpp
  src/assets/art_dish.cpp
  src/assets/art_magma33.cpp
  src/assets/art_warehouse36.cpp
  src/assets/art_tower35.cpp
  src/assets/art_wardrobe37.cpp
  src/assets/art_writers38.cpp
  src/assets/art_gallery39.cpp
  src/assets/art_flytower40.cpp
  src/assets/art_sweeps41.cpp
  src/assets/art_finale42.cpp
  src/assets/art_garden.cpp
  src/assets/art_starfall.cpp
  src/assets/art_crystal.cpp
  src/assets/art_silk.cpp
  src/assets/art_plains.cpp
  src/assets/enemy_art_alien.cpp
  src/assets/enemy_art_station.cpp
  src/assets/enemy_art_cryo.cpp
  src/assets/enemy_art_green.cpp
  src/assets/enemy_art_grav.cpp
  src/assets/enemy_art_reactor.cpp
  src/assets/enemy_art_zero.cpp
  src/assets/enemy_art_west.cpp
  src/assets/enemy_art_manor.cpp
  src/assets/enemy_art_kitchen.cpp
  src/assets/enemy_art_city.cpp
  src/assets/enemy_art_toon.cpp
  src/assets/enemy_art_signal.cpp
  src/assets/enemy_art_trench.cpp
  src/assets/enemy_art_storm.cpp
  src/assets/enemy_art_fleet34.cpp
  src/assets/enemy_art_dish.cpp
  src/assets/enemy_art_magma33.cpp
  src/assets/enemy_art_warehouse36.cpp
  src/assets/enemy_art_tower35.cpp
  src/assets/enemy_art_wardrobe37.cpp
  src/assets/enemy_art_writers38.cpp
  src/assets/enemy_art_gallery39.cpp
  src/assets/enemy_art_flytower40.cpp
  src/assets/enemy_art_sweeps41.cpp
  src/assets/enemy_art_finale42.cpp
  src/assets/enemy_art_garden.cpp
  src/assets/enemy_art_hull.cpp
  src/assets/enemy_art_hive.cpp
  src/assets/enemy_art_starfall.cpp
  src/assets/enemy_art_crystal.cpp
  src/assets/enemy_art_silk.cpp
  src/assets/enemy_art_plains.cpp
  src/assets/enemy_art_mother.cpp
  src/assets/vehicle_art.cpp
  src/data/level.cpp
  src/data/hard_mode.cpp
  src/data/theme.cpp
  src/data/characters.cpp
  src/engine/camera.cpp
  src/audio/audio.cpp
  src/audio/synth.cpp
  src/audio/synth_named.cpp
  src/audio/music.cpp
  src/audio/voice_clip.cpp
  src/third_party/stb_vorbis.c
  src/game/collision.cpp
  src/game/player.cpp
  src/game/world.cpp
  src/game/world_draw.cpp
  src/game/world_save.cpp
  src/game/world_level.cpp
  src/game/world_proto.cpp
  src/game/world_guns.cpp
  src/game/world_platforms.cpp
  src/game/world_club.cpp
  src/game/world_hints.cpp
  src/game/world_actors.cpp
  src/game/world_dark.cpp
  src/game/world_depth.cpp
  src/game/world_sludge.cpp
  src/game/world_maglev.cpp
  src/game/world_chopper.cpp
  src/game/world_jungle.cpp
  src/game/world_temple.cpp
  src/game/world_light.cpp
  src/game/world_mine.cpp
  src/game/world_lava.cpp
  src/game/world_space.cpp
  src/game/world_hive.cpp
  src/game/world_starfall.cpp
  src/game/world_crystal.cpp
  src/game/world_silk.cpp
  src/game/world_plains.cpp
  src/game/world_mother.cpp
  src/game/world_boulder.cpp
  src/game/world_surf.cpp
  src/game/world_sanctum.cpp
  src/game/world_golden.cpp
  src/game/world_station.cpp
  src/game/world_station_draw.cpp
  src/game/world_drift.cpp
  src/game/world_cryo.cpp
  src/game/world_cryo_draw.cpp
  src/game/world_green_draw.cpp
  src/game/world_green.cpp
  src/game/world_grav_draw.cpp
  src/game/world_grav.cpp
  src/game/world_reactor.cpp
  src/game/world_reactor_draw.cpp
  src/game/world_zero.cpp
  src/game/world_zero_draw.cpp
  src/game/world_west.cpp
  src/game/world_west_draw.cpp
  src/game/world_manor.cpp
  src/game/world_manor_draw.cpp
  src/game/world_kitchen.cpp
  src/game/world_kitchen_draw.cpp
  src/game/world_garden.cpp
  src/game/world_garden_draw.cpp
  src/game/world_glide.cpp
  src/game/world_city.cpp
  src/game/world_city_draw.cpp
  src/game/world_noir.cpp
  src/game/world_noir_draw.cpp
  src/game/world_toon.cpp
  src/game/world_toon_draw.cpp
  src/game/world_signal.cpp
  src/game/world_signal_draw.cpp
  src/game/world_trench.cpp
  src/game/world_trench_draw.cpp
  src/game/world_storm.cpp
  src/game/world_storm_draw.cpp
  src/game/world_dish.cpp
  src/game/world_dish_draw.cpp
  src/game/world_magma.cpp
  src/game/world_magma_draw.cpp
  src/game/world_fleet.cpp
  src/game/world_fleet_draw.cpp
  src/game/world_tower.cpp
  src/game/world_tower_draw.cpp
  src/game/world_warehouse.cpp
  src/game/world_warehouse_draw.cpp
  src/game/world_wardrobe.cpp
  src/game/world_wardrobe_draw.cpp
  src/game/world_writers.cpp
  src/game/world_writers_draw.cpp
  src/game/world_gallery.cpp
  src/game/world_gallery_draw.cpp
  src/game/world_flytower.cpp
  src/game/world_flytower_draw.cpp
  src/game/world_sweeps.cpp
  src/game/world_sweeps_draw.cpp
  src/game/world_finale.cpp
  src/game/world_finale_boss.cpp
  src/game/world_finale_draw.cpp
  src/game/world_topdown.cpp
  src/game/world_turntable.cpp
  src/game/world_hull_draw.cpp
  src/game/world_hull.cpp
  src/game/world_orbit.cpp
  src/game/world_mine_draw.cpp
  src/game/world_pinball.cpp
  src/game/world_cheats.cpp
  src/game/world_map.cpp
  src/game/guide.cpp
  src/game/world_guide.cpp
  src/game/world_vehicle.cpp
  src/game/world_vehicle_draw.cpp
  src/game/world_sea.cpp
  src/data/weapons.cpp
  src/data/enemies.cpp
  src/game/savegame.cpp
  src/game/s3.cpp
  src/frontend/bot.cpp
  src/frontend/bot_drive.cpp
  src/frontend/bot_mother.cpp
  src/frontend/bot_zero.cpp
  src/frontend/bot_west.cpp
  src/frontend/bot_manor.cpp
  src/frontend/bot_kitchen.cpp
  src/frontend/bot_garden.cpp
  src/frontend/bot_city.cpp
  src/frontend/bot_toon.cpp
  src/frontend/bot_signal.cpp
  src/frontend/bot_trench.cpp
  src/frontend/bot_storm.cpp
  src/frontend/bot_dish.cpp
  src/frontend/bot_magma.cpp
  src/frontend/bot_fleet.cpp
  src/frontend/bot_tower.cpp
  src/frontend/bot_warehouse.cpp
  src/frontend/bot_wardrobe.cpp
  src/frontend/bot_writers.cpp
  src/frontend/bot_gallery.cpp
  src/frontend/bot_flytower.cpp
  src/frontend/bot_sweeps.cpp
  src/frontend/bot_finale.cpp
  src/frontend/bot_noir.cpp
  src/frontend/planner.cpp
  src/frontend/bindings.cpp
  src/frontend/controls.cpp
  src/frontend/game.cpp
  src/frontend/menus.cpp
  src/frontend/taps.cpp
  src/frontend/touch_events.cpp
  src/frontend/select.cpp
  src/frontend/runner_editor.cpp
  src/frontend/controls_menu.cpp
  src/frontend/settings_menu.cpp
  src/frontend/map_view.cpp
  src/frontend/cutscene.cpp
  src/frontend/cutscene_voices.cpp
  src/frontend/clips.cpp
  src/frontend/flow.cpp
  src/frontend/worlds.cpp
  src/frontend/voices.cpp
  src/frontend/window_renderer.cpp
  src/data/campaign.cpp
  src/game/profile.cpp
)
target_include_directories(gunrunners_core PUBLIC src)
# The Ogg Vorbis decoder for the runners' voices (public domain, upstream as is).
set_source_files_properties(src/third_party/stb_vorbis.c PROPERTIES
  COMPILE_DEFINITIONS STB_VORBIS_NO_PUSHDATA_API COMPILE_OPTIONS -w)
target_link_libraries(gunrunners_core PUBLIC SDL2::SDL2 PkgConfig::CAIRO CURL::libcurl)
target_compile_definitions(gunrunners_core PUBLIC GR_DATA_DIR="${CMAKE_SOURCE_DIR}")
if(NOT MSVC)
  target_compile_options(gunrunners_core PRIVATE -Wall -Wextra)
endif()

if(ANDROID)
  # The APK's libmain.so; no desktop binary, tools or tests.
  gr_add_android_main()
  return()
endif()
if(EMSCRIPTEN)
  # The page's gunrunners.html; no tools or tests.
  gr_add_web_main()
  return()
endif()

add_executable(gunrunners src/main.cpp src/frontend/touch_controls.cpp)
target_link_libraries(gunrunners PRIVATE gunrunners_core SDL2::SDL2)
if(TARGET SDL2::SDL2main)
  target_link_libraries(gunrunners PRIVATE SDL2::SDL2main)
endif()

include(GNUInstallDirs)
# Resolve the installed data relative to the executable, so a prefix can be
# relocated and launching from GNOME does not depend on the working directory.
file(RELATIVE_PATH GR_INSTALLED_DATA_RELATIVE "${CMAKE_INSTALL_FULL_BINDIR}"
  "${CMAKE_INSTALL_FULL_DATADIR}/gunrunners")
target_compile_definitions(gunrunners PRIVATE GR_INSTALLED_DATA_RELATIVE="${GR_INSTALLED_DATA_RELATIVE}")
configure_file(packaging/gunrunners.desktop.in gunrunners.desktop @ONLY)
install(TARGETS gunrunners RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
install(DIRECTORY levels cutscenes fonts voices DESTINATION "${CMAKE_INSTALL_DATADIR}/gunrunners")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/gunrunners.desktop" DESTINATION "${CMAKE_INSTALL_DATADIR}/applications")
install(FILES fastlane/metadata/android/en-US/images/icon.png
  DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/512x512/apps" RENAME gunrunners.png)
install(FILES LICENSE README.md DESTINATION "${CMAKE_INSTALL_DOCDIR}")

# Walks every level for places the runner can't get to (tools/navcheck).
add_executable(navcheck tools/navcheck/navcheck.cpp)
target_link_libraries(navcheck PRIVATE gunrunners_core SDL2::SDL2)

# Box art for the README (tools/covers.sh); not part of the default build.
add_executable(gunrunners_cover EXCLUDE_FROM_ALL tools/cover/cover.cpp)
target_link_libraries(gunrunners_cover PRIVATE gunrunners_core)

enable_testing()
add_executable(touch_test tests/touch_test.cpp src/frontend/touch_controls.cpp)
target_link_libraries(touch_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME touch_controls COMMAND touch_test)
add_executable(menu_taps_test tests/menu_taps_test.cpp src/frontend/touch_controls.cpp)
target_link_libraries(menu_taps_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME menu_taps COMMAND menu_taps_test WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
# The menus' level-file lookups ask the disk once per path (data/campaign.cpp),
# and the title screen's TRAINING STAGE goes by them.
add_executable(campaign_files_test tests/campaign_files_test.cpp)
target_link_libraries(campaign_files_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME campaign_files COMMAND campaign_files_test)
add_executable(gamepad_test tests/gamepad_test.cpp src/frontend/touch_controls.cpp)
target_link_libraries(gamepad_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME gamepad COMMAND gamepad_test)
add_executable(bindings_test tests/bindings_test.cpp src/frontend/touch_controls.cpp)
target_link_libraries(bindings_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME bindings COMMAND bindings_test WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
add_executable(runner_editor_test tests/runner_editor_test.cpp)
target_link_libraries(runner_editor_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME runner_editor COMMAND runner_editor_test)
add_executable(voices_test tests/voices_test.cpp)
target_link_libraries(voices_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME voices COMMAND voices_test ${CMAKE_SOURCE_DIR})
# The runner talks on the way through Rooftop Run: the opening line, the
# hover lenses and the giant sign.
add_test(NAME voices_rooftop_run COMMAND gunrunners --headless --autoplay --skip-menu --no-cutscenes --voice-log
  --quit-after-clear --frames 20000 --level ${CMAKE_SOURCE_DIR}/levels/01_rooftop_run.txt)
set_tests_properties(voices_rooftop_run PROPERTIES PASS_REGULAR_EXPRESSION "voice: say 01_rooftop_run_3 ")
# SAY A LINE: Jade says something of her own or of the level, on the key.
add_test(NAME voices_hotkey COMMAND gunrunners --headless --autoplay --skip-menu --no-cutscenes --voice-log
  --character 3 --frames 700 --press 500:say --level ${CMAKE_SOURCE_DIR}/levels/01_rooftop_run.txt)
set_tests_properties(voices_hotkey PROPERTIES PASS_REGULAR_EXPRESSION "voice: say [a-z0-9_]+ \\(jade\\) frame [0-9]+ \\[hotkey\\]")
add_executable(cutscene_voices_test tests/cutscene_voices_test.cpp)
target_link_libraries(cutscene_voices_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME cutscene_voices COMMAND cutscene_voices_test ${CMAKE_SOURCE_DIR})
add_executable(cutscene_skip_test tests/cutscene_skip_test.cpp)
target_link_libraries(cutscene_skip_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME cutscene_skip COMMAND cutscene_skip_test)
# The background renderers behind the music preloads (src/audio/render_queue.hpp)
# and the sound effects (src/audio/sound_bank.hpp).
add_executable(render_queue_test tests/render_queue_test.cpp)
target_link_libraries(render_queue_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME render_queue COMMAND render_queue_test)
add_executable(audit_test tests/audit_test.cpp)
target_link_libraries(audit_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME audit COMMAND audit_test)
add_executable(weapons_test tests/weapons_test.cpp)
target_link_libraries(weapons_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME weapons COMMAND weapons_test)
add_executable(aim_test tests/aim_test.cpp)
target_link_libraries(aim_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME aim COMMAND aim_test)
add_executable(swap_death_test tests/swap_death_test.cpp)
target_link_libraries(swap_death_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME swap_death COMMAND swap_death_test)
add_executable(guide_test tests/guide_test.cpp)
target_link_libraries(guide_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME guide COMMAND guide_test)

add_executable(vehicle_test tests/vehicle_test.cpp)
target_link_libraries(vehicle_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME vehicles COMMAND vehicle_test ${CMAKE_SOURCE_DIR}/levels)
# The bot drives the extra levels' vehicles to the exit.
foreach(extra motor_pool deep_dive)
  add_test(NAME bot_extra_${extra} COMMAND gunrunners --headless --autoplay --skip-menu --no-cutscenes
    --quit-after-clear --frames 20000 --level ${CMAKE_SOURCE_DIR}/levels/extra_${extra}.txt)
  set_tests_properties(bot_extra_${extra} PROPERTIES PASS_REGULAR_EXPRESSION "cleared:")
endforeach()
# The planner plans the same every time, also a big plan (over 4 * its node
# budget, task ne3); a runner out of play makes it skip the search; the goal
# key wraps instead of overflowing int (task oe3). Run it in a
# -fsanitize=address,undefined build too (-fno-sanitize-recover=undefined),
# with ASAN_OPTIONS=detect_leaks=0: Art::build leaks through fontconfig/cairo
# (pre-existing), which LeakSanitizer would report as a failure.
add_executable(planner_test tests/planner_test.cpp)
target_link_libraries(planner_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME planner COMMAND planner_test ${CMAKE_SOURCE_DIR}/levels/49_hive_mother.txt 3000)
# The web page (docs/index.html): its local links and its CNAME.
add_test(NAME site_links COMMAND bash ${CMAKE_SOURCE_DIR}/tests/site/links.sh ${CMAKE_SOURCE_DIR}/docs/index.html)
add_test(NAME site_links_self_test COMMAND bash ${CMAKE_SOURCE_DIR}/tests/site/links.sh --self-test)
add_executable(savegame_test tests/savegame_test.cpp)
target_link_libraries(savegame_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME savegame COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/level1.txt)
# A failed profile, runners or savegame write keeps the old file.
add_executable(atomic_file_test tests/atomic_file_test.cpp)
target_link_libraries(atomic_file_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME atomic_file COMMAND atomic_file_test)
# A refused load (the save does not fit, its level is gone), by F9 or from the
# slots, in a level, in its bonus level or on the title, leaves the running
# level (and the one parked behind a bonus), its number and HARD as they were.
# A campaign save that loads brings its level number: on the title after QUIT
# TO TITLE too (also for the level just quit), and from an old 'campaign 0'
# save of a numbered level; a stand-alone level (--level) stays without one.
# A level's own save loads inside its bonus level (and on the title after
# quitting from there), and in a Bonus Channel or EXTRAS level played after
# QUIT TO TITLE from the level (or on the title after a channel run). A save
# without a file loads against the level being played: in its bonus level
# too, and on the title after quitting from there.
add_executable(refused_load_test tests/refused_load_test.cpp)
target_link_libraries(refused_load_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME refused_load COMMAND refused_load_test)
add_executable(s3_test tests/s3_test.cpp)
target_link_libraries(s3_test PRIVATE gunrunners_core)
add_test(NAME s3 COMMAND s3_test)
# The window loop's frame limiter: it always sleeps until the next tick is due,
# vsync or not, and never lowers the frame rate a blocking present allows.
add_executable(frame_pacing_test tests/frame_pacing_test.cpp)
target_link_libraries(frame_pacing_test PRIVATE gunrunners_core)
add_test(NAME frame_pacing COMMAND frame_pacing_test)
# Quitting while a cloud sync is stuck on a silent server (stall_server.hpp).
add_executable(cloud_quit_test tests/cloud_quit_test.cpp)
target_link_libraries(cloud_quit_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME cloud_quit COMMAND cloud_quit_test)
# A stand-alone level (--level) never writes the player's profile: its
# settings last for the run, the campaign's progress stays on disk (task le3).
add_executable(profile_keep_test tests/profile_keep_test.cpp)
target_link_libraries(profile_keep_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME profile_keep COMMAND profile_keep_test)
add_test(NAME savegame_rooftop_run COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/01_rooftop_run.txt)
# Far enough up the tower for gondolas to have moved and hatches to be open.
add_test(NAME savegame_glass_canyon COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/02_glass_canyon.txt 700)
# Past the coat check's drop launch, with the Bass Cannon in hand.
add_test(NAME savegame_club_laserdisc COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/03_club_laserdisc.txt 700)
# Sectors A-C relit and a Grid Leech on the cable.
add_test(NAME savegame_blackout COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/04_blackout.txt 720)
# Into the low tunnels: the tide mid-cycle, rats out of their pipe.
add_test(NAME savegame_sludge_line COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/05_sludge_line.txt 600)
# On the train past the first gantries, Arc Caster in hand.
add_test(NAME savegame_maglev_express COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/06_maglev_express.txt 900)
# Across the rooftops under the hunter's light, Lock-On Rockets in hand.
add_test(NAME savegame_chopper_down COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/07_chopper_down.txt 500)
# Over the stream on the first vine, the Boomerang in hand.
add_test(NAME savegame_canopy_road COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/08_canopy_road.txt 600)
# A stone key in hand, the dud plate pressed, a Guardian down.
add_test(NAME savegame_hall_of_traps COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/09_hall_of_traps.txt 400)
add_test(NAME savegame_sun_mirrors COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/10_sun_mirrors.txt 400)
add_test(NAME savegame_idol_mines COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/11_idol_mines.txt 400)
# Over the stone chains past the first toads, Serpent Spears in hand.
add_test(NAME savegame_lava_heart COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/12_lava_heart.txt 400)
add_test(NAME savegame_crash_garden COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/44_crash_garden.txt 400)
add_test(NAME savegame_hive_gullets COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/45_hive_gullets.txt 400)
add_executable(hive_test tests/hive_test.cpp)
target_link_libraries(hive_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME hive_tubes COMMAND hive_test)
add_executable(ladder_test tests/ladder_test.cpp)
target_link_libraries(ladder_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME ladders COMMAND ladder_test ${CMAKE_SOURCE_DIR}/levels)

# Exercise Android's data refresh on the host with SDL's Android file lookup.
add_executable(android_data_test tests/android_data_test.cpp src/frontend/android_data.cpp)
target_include_directories(android_data_test PRIVATE tests/android_data_stubs src)
add_test(NAME android_data COMMAND android_data_test ${CMAKE_CURRENT_BINARY_DIR}/android-data-test ${CMAKE_SOURCE_DIR}/levels)
add_executable(reflection_test tests/reflection_test.cpp)
target_link_libraries(reflection_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME reflections COMMAND reflection_test)
# The text cache's eviction and the cutscene's typewriter reveal.
add_executable(text_cache_test tests/text_cache_test.cpp)
target_link_libraries(text_cache_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME text_cache COMMAND text_cache_test)
# Level 43: in the ship, through the asteroids.
add_test(NAME savegame_starfall COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/43_starfall.txt 500)
add_executable(starfall_test tests/starfall_test.cpp)
target_link_libraries(starfall_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME starfall_space COMMAND starfall_test)
add_executable(crystal_test tests/crystal_test.cpp)
target_link_libraries(crystal_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME crystal_swaps COMMAND crystal_test)
add_executable(silk_test tests/silk_test.cpp)
target_link_libraries(silk_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME silk_lines COMMAND silk_test)
add_executable(plains_test tests/plains_test.cpp)
target_link_libraries(plains_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME plains_bounders COMMAND plains_test)
add_executable(mother_test tests/mother_test.cpp)
target_link_libraries(mother_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME mother_boss COMMAND mother_test)
add_test(NAME savegame_crystal_drift COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/46_crystal_drift.txt 500)
add_test(NAME savegame_silk_canyon COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/47_silk_canyon.txt 500)
# Level 48: on the first Bounder, over the thorns.
add_test(NAME savegame_bounder_plains COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/48_bounder_plains.txt 400)
add_test(NAME savegame_hive_mother COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/49_hive_mother.txt 400)
add_test(NAME savegame_boulder_run COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/13_boulder_run.txt 420)
add_test(NAME savegame_idol_awakens COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/14_idol_awakens.txt 300)
add_test(NAME savegame_hangar_bay COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/15_hangar_bay.txt 800)
add_test(NAME savegame_cryo_labs COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/16_cryo_labs.txt 1000)
add_executable(station_test tests/station_test.cpp)
target_link_libraries(station_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME station_breach COMMAND station_test ${CMAKE_SOURCE_DIR}/levels/15_hangar_bay.txt
  ${CMAKE_SOURCE_DIR}/levels/15_bonus_asteroid_belt.txt)
add_executable(cryo_test tests/cryo_test.cpp)
target_link_libraries(cryo_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME cryo_labs COMMAND cryo_test ${CMAKE_SOURCE_DIR}/levels/16_bonus_air_hockey.txt)
add_executable(green_test tests/green_test.cpp)
target_link_libraries(green_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME hydroponics COMMAND green_test ${CMAKE_SOURCE_DIR}/levels/17_bonus_growth_spurt.txt)
add_test(NAME savegame_hydroponics COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/17_hydroponics.txt 1200)
add_executable(hull_test tests/hull_test.cpp)
target_link_libraries(hull_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME hull_walk COMMAND hull_test ${CMAKE_SOURCE_DIR}/levels/18_bonus_planetoids.txt)
add_test(NAME savegame_hull_walk COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/18_hull_walk.txt 1200)
add_test(NAME savegame_gravity_lab COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/19_gravity_lab.txt 330)
add_executable(grav_test tests/grav_test.cpp)
target_link_libraries(grav_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME gravity_lab COMMAND grav_test ${CMAKE_SOURCE_DIR}/levels/19_bonus_gun_gravity.txt)
add_test(NAME savegame_reactor_core COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/20_reactor_core.txt 330)
add_executable(reactor_test tests/reactor_test.cpp)
target_link_libraries(reactor_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME reactor_core COMMAND reactor_test ${CMAKE_SOURCE_DIR}/levels/20_bonus_stop_motion.txt)
add_test(NAME savegame_zero COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/21_zero.txt 330)
add_executable(zero_test tests/zero_test.cpp)
target_link_libraries(zero_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME zero COMMAND zero_test ${CMAKE_SOURCE_DIR}/levels/21_bonus_wireframe.txt)
add_test(NAME savegame_dry_gulch COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/22_dry_gulch.txt 330)
add_executable(west_test tests/west_test.cpp)
target_link_libraries(west_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME west COMMAND west_test ${CMAKE_SOURCE_DIR}/levels/22_bonus_high_noon.txt)
add_test(NAME savegame_fright_night_manor COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/23_fright_night_manor.txt 330)
add_executable(manor_test tests/manor_test.cpp)
target_link_libraries(manor_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME manor COMMAND manor_test ${CMAKE_SOURCE_DIR}/levels/23_bonus_both_sides.txt)
add_test(NAME savegame_too_many_cooks COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/24_too_many_cooks.txt 330)
add_executable(kitchen_test tests/kitchen_test.cpp)
target_link_libraries(kitchen_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME kitchen COMMAND kitchen_test ${CMAKE_SOURCE_DIR}/levels/24_bonus_turntable.txt)
add_test(NAME savegame_tiny_kingdom COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/25_tiny_kingdom.txt 330)
add_executable(garden_test tests/garden_test.cpp)
target_link_libraries(garden_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME garden COMMAND garden_test ${CMAKE_SOURCE_DIR}/levels/25_tiny_kingdom.txt
  ${CMAKE_SOURCE_DIR}/levels/25_bonus_dandelion_drift.txt)
add_test(NAME savegame_kaiju_tonight COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/26_kaiju_tonight.txt 330)
add_executable(city_test tests/city_test.cpp)
target_link_libraries(city_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME city COMMAND city_test ${CMAKE_SOURCE_DIR}/levels/26_bonus_top_down.txt)
add_test(NAME savegame_the_long_rain COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/27_the_long_rain.txt 330)
add_executable(noir_test tests/noir_test.cpp)
target_link_libraries(noir_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME noir COMMAND noir_test ${CMAKE_SOURCE_DIR}/levels/27_bonus_silent_picture.txt)
add_test(NAME savegame_toon_town_throwdown COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/28_toon_town_throwdown.txt 330)
add_executable(toon_test tests/toon_test.cpp)
target_link_libraries(toon_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME toon COMMAND toon_test ${CMAKE_SOURCE_DIR}/levels/28_bonus_inkwell.txt)
add_test(NAME savegame_dead_air COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/29_dead_air.txt 330)
add_test(NAME savegame_fiber_trench COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/30_fiber_trench.txt 330)
add_executable(signal_test tests/signal_test.cpp)
target_link_libraries(signal_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME signal COMMAND signal_test ${CMAKE_SOURCE_DIR}/levels/29_bonus_wraparound.txt)
add_executable(trench_test tests/trench_test.cpp)
target_link_libraries(trench_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME trench COMMAND trench_test ${CMAKE_SOURCE_DIR}/levels/30_bonus_bubble_up.txt)
add_executable(storm_test tests/storm_test.cpp)
target_link_libraries(storm_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME storm COMMAND storm_test ${CMAKE_SOURCE_DIR}/levels/31_bonus_bungee.txt)
add_test(NAME savegame_storm_relay COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/31_storm_relay.txt 330)
add_executable(dish_test tests/dish_test.cpp)
target_link_libraries(dish_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME dish COMMAND dish_test ${CMAKE_SOURCE_DIR}/levels/32_bonus_heatstroke.txt)
add_test(NAME savegame_dish_array COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/32_dish_array.txt 330)
add_executable(magma_test tests/magma_test.cpp)
target_link_libraries(magma_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME magma COMMAND magma_test ${CMAKE_SOURCE_DIR}/levels/33_bonus_overclock.txt)
add_test(NAME savegame_magma_mainframe COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/33_magma_mainframe.txt 330)
add_executable(fleet_test tests/fleet_test.cpp)
target_link_libraries(fleet_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME fleet COMMAND fleet_test ${CMAKE_SOURCE_DIR}/levels/34_bonus_human_cannonball.txt)
add_test(NAME savegame_zeppelin_relay COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/34_zeppelin_relay.txt 300)
add_executable(tower_test tests/tower_test.cpp)
target_link_libraries(tower_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME tower COMMAND tower_test ${CMAKE_SOURCE_DIR}/levels/35_bonus_copycat.txt)
add_test(NAME savegame_the_transmitter COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/35_the_transmitter.txt 300)
add_executable(warehouse_test tests/warehouse_test.cpp)
target_link_libraries(warehouse_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME warehouse COMMAND warehouse_test ${CMAKE_SOURCE_DIR}/levels/36_prop_warehouse.txt
  ${CMAKE_SOURCE_DIR}/levels/36_bonus_throw.txt)
add_test(NAME savegame_prop_warehouse COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/36_prop_warehouse.txt 300)
add_executable(wardrobe_test tests/wardrobe_test.cpp)
target_link_libraries(wardrobe_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME wardrobe COMMAND wardrobe_test ${CMAKE_SOURCE_DIR}/levels/37_wardrobe.txt
  ${CMAKE_SOURCE_DIR}/levels/37_bonus_totem.txt)
add_test(NAME savegame_wardrobe COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/37_wardrobe.txt 300)
add_executable(writers_test tests/writers_test.cpp)
target_link_libraries(writers_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME writers COMMAND writers_test ${CMAKE_SOURCE_DIR}/levels/38_writers_room.txt
  ${CMAKE_SOURCE_DIR}/levels/38_bonus_breakout.txt)
add_test(NAME savegame_writers_room COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/38_writers_room.txt 300)
add_executable(gallery_test tests/gallery_test.cpp)
target_link_libraries(gallery_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME gallery COMMAND gallery_test ${CMAKE_SOURCE_DIR}/levels/39_gallery.txt
  ${CMAKE_SOURCE_DIR}/levels/39_bonus_rewind.txt)
add_test(NAME savegame_gallery COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/39_gallery.txt 300)
add_executable(flytower_test tests/flytower_test.cpp)
target_link_libraries(flytower_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME flytower COMMAND flytower_test ${CMAKE_SOURCE_DIR}/levels/40_fly_tower.txt
  ${CMAKE_SOURCE_DIR}/levels/40_bonus_trigger.txt)
add_test(NAME savegame_fly_tower COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/40_fly_tower.txt 300)
# With the touch controls, whose textures the window renderer's reset
# answer (frontend/window_renderer) makes again.
add_executable(capture_test tests/capture_test.cpp src/frontend/touch_controls.cpp)
target_link_libraries(capture_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME capture COMMAND capture_test)
add_executable(sweeps_test tests/sweeps_test.cpp)
target_link_libraries(sweeps_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME sweeps COMMAND sweeps_test ${CMAKE_SOURCE_DIR}/levels/41_sweeps_week.txt
  ${CMAKE_SOURCE_DIR}/levels/41_bonus_paintball.txt)
add_test(NAME savegame_sweeps_week COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/41_sweeps_week.txt 300)
add_executable(finale_test tests/finale_test.cpp)
target_link_libraries(finale_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME finale COMMAND finale_test ${CMAKE_SOURCE_DIR}/levels/42_live_finale.txt
  ${CMAKE_SOURCE_DIR}/levels/42_bonus_bloopers.txt)
add_test(NAME savegame_live_finale COMMAND savegame_test ${CMAKE_SOURCE_DIR}/levels/42_live_finale.txt 300)

# Running: double tap and hold left or right runs at twice the walk.
add_executable(run_test tests/run_test.cpp)
target_link_libraries(run_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME run COMMAND run_test)
# Crawlspaces: a crouched runner crawls under a ceiling 4 cells high.
add_executable(crawl_test tests/crawl_test.cpp)
target_link_libraries(crawl_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME crawl COMMAND crawl_test)
# Double jump: every runner, its height by JUMP pips; running jumps flip.
add_executable(double_jump_test tests/double_jump_test.cpp)
target_link_libraries(double_jump_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME double_jump COMMAND double_jump_test)
add_executable(snonux_test tests/snonux_test.cpp)
target_link_libraries(snonux_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME snonux COMMAND snonux_test)

# The announcer shouts GUNRUNNERS as the title banner lands.
add_test(NAME title_shout COMMAND gunrunners --headless --voice-log --frames 30)
set_tests_properties(title_shout PROPERTIES PASS_REGULAR_EXPRESSION "voice: title shout frame [0-9]+ [1-9][.][0-9]+s")
# The title menu's Duke mode anthem (theme_title).
add_executable(title_music_test tests/title_music_test.cpp)
target_link_libraries(title_music_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME title_music COMMAND title_music_test)
# The level music's tune plays in at most half of each loop.
add_executable(melody_share_test tests/melody_share_test.cpp)
target_link_libraries(melody_share_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME melody_share COMMAND melody_share_test ${CMAKE_SOURCE_DIR}/levels)
# HARD: the extra enemies every campaign level gets (data/hard_mode.cpp).
add_executable(hard_mode_test tests/hard_mode_test.cpp)
target_link_libraries(hard_mode_test PRIVATE gunrunners_core SDL2::SDL2)
add_test(NAME hard_mode COMMAND hard_mode_test ${CMAKE_SOURCE_DIR}/levels)
