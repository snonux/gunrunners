#!/usr/bin/env bash
# Makes the README's pictures (docs/media) and the Android store screenshots
# (fastlane/.../phoneScreenshots) from the game itself: the bot plays each
# level headless and deterministic, in 2.5D graphics, and the frames picked
# below are saved. The box covers are made from four of these by
# tools/covers.sh, and the web page's own shots and clips by
# tools/site-media.sh.
#
# Usage: tools/readme-media.sh [shots|gifs|phone|story|all]   (default: all)
# Needs cmake and ffmpeg. Like the other media tools it
# (re)configures build/ as a Release build.
set -euo pipefail

ROOT=$(cd "$(dirname "$0")/.." && pwd)
BIN="$ROOT/build/gunrunners"
MEDIA="$ROOT/docs/media"
PHONE="$ROOT/fastlane/metadata/android/en-US/images/phoneScreenshots"
WHAT=${1:-all}

case $WHAT in
  shots | gifs | phone | story | all) ;;
  *) echo "usage: $0 [shots|gifs|phone|story|all]" >&2; exit 2 ;;
esac
for tool in cmake ffmpeg; do
  command -v "$tool" > /dev/null || { echo "$0: needs $tool" >&2; exit 1; }
done

TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT

build() {
  cmake -S "$ROOT" -B "$ROOT/build" -DCMAKE_BUILD_TYPE=Release > /dev/null
  cmake --build "$ROOT/build" --target gunrunners -j"$(nproc)" > /dev/null
}

# play OUT TICK ARGS...: run the game headless in 2.5D with a fresh profile
# and save frame TICK (60 a second) as OUT, a JPEG.
play() {
  local out=$1 tick=$2
  shift 2
  local dir="$TMP/$(basename "$out" .jpg)"
  mkdir -p "$dir"
  SDL_AUDIODRIVER=dummy "$BIN" --headless --no-audio --depth --save-dir "$dir/saves" \
    --frames $((tick + 1)) --screenshots "$tick" --screenshot-prefix "$dir/s_" "$@" > /dev/null
  ffmpeg -loglevel error -y -i "$dir/s_$tick.png" -q:v 3 "$out"
}

# level OUT LEVEL CHARACTER TICK [ARGS...]: the bot plays a campaign level.
level() {
  local out=$1 n=$2 character=$3 tick=$4
  shift 4
  play "$out" "$tick" --autoplay --skip-menu --no-cutscenes --start "$n" --character "$character" "$@"
}

# The frames are picked by hand from the bot's run: something going on, the
# blocks' tops and sides in view, a boss on screen in a boss level.
shots() {
  level "$MEDIA/level01.jpg" 1 2 1500
  level "$MEDIA/level02.jpg" 2 0 2400
  level "$MEDIA/level03.jpg" 3 1 1500
  level "$MEDIA/level04.jpg" 4 2 3300
  level "$MEDIA/level05.jpg" 5 0 4500
  level "$MEDIA/level06.jpg" 6 1 2400
  level "$MEDIA/level07.jpg" 7 2 2100
  level "$MEDIA/level14.jpg" 14 2 5700
  level "$MEDIA/level19.jpg" 19 1 2700
  level "$MEDIA/level21.jpg" 21 0 3900
  level "$MEDIA/level43.jpg" 43 0 600
  level "$MEDIA/level44.jpg" 44 4 1800
  level "$MEDIA/level49.jpg" 49 5 2700
  play "$MEDIA/motor_pool.jpg" 1200 --autoplay --skip-menu --level "$ROOT/levels/extra_motor_pool.txt" \
    --theme 27 --character 1
  play "$MEDIA/deep_dive.jpg" 1500 --autoplay --skip-menu --level "$ROOT/levels/extra_deep_dive.txt" \
    --theme 28 --character 3
  level "$MEDIA/tally.jpg" 3 1 4800 # the tally, just after Rocco reaches the exit
  play "$MEDIA/title.jpg" 150
}

# gif NAME LEVEL CHARACTER FROM: 5.5 seconds of the bot's run from tick FROM,
# 480x270 at 12 frames a second with one shared palette.
gif() {
  local name=$1 n=$2 character=$3 from=$4
  SDL_AUDIODRIVER=dummy "$BIN" --headless --no-audio --depth --save-dir "$TMP/gif_$name" --autoplay \
    --skip-menu --no-cutscenes --start "$n" --character "$character" --frames $((from + 330)) --raw-out - |
    ffmpeg -loglevel error -y -f rawvideo -pix_fmt bgra -s 1280x720 -r 60 -i - \
      -vf "trim=start_frame=$from,setpts=PTS-STARTPTS,fps=12,scale=480:270:flags=lanczos,split[a][b];[a]palettegen=max_colors=128:stats_mode=diff[p];[b][p]paletteuse=dither=bayer:bayer_scale=4" \
      "$MEDIA/$name.gif"
}

gifs() {
  gif rooftop_run 1 2 1200
  gif club_laserdisc 3 1 1200
  gif maglev_express 6 1 2100
  gif chopper_down 7 2 1800
}

# The store screenshots show the touch controls: the title screen, then
# five levels of Episode 1.
phone() {
  play "$PHONE/1.jpg" 150 --touch
  level "$PHONE/2.jpg" 1 2 1500 --touch
  level "$PHONE/3.jpg" 2 0 2400 --touch
  level "$PHONE/4.jpg" 3 1 1500 --touch
  level "$PHONE/5.jpg" 6 0 1020 --touch
  level "$PHONE/6.jpg" 7 1 3000 --touch
}

# The web page's story section: the gameplay pictures among the cutscene
# stills (those come from the cutscenes and are not made here).
story() {
  local shots="$ROOT/docs/site/shots"
  level "$shots/story_e1.jpg" 7 1 2550   # Rocco under the Black Halo
  level "$shots/story_e2.jpg" 14 1 6000  # Rocco facing Kaan-Tolok
  level "$shots/story_e4.jpg" 26 1 3900  # Atomic Breath at Gorgazilla, by the MR. G trailer
  level "$shots/story_e7.jpg" 43 2 900   # Nova's ship among the asteroids
  level "$shots/story_e7b.jpg" 49 1 2500 # the Hive Mother breathes in
}

build
case $WHAT in
  shots) shots ;;
  gifs) gifs ;;
  phone) phone ;;
  story) story ;;
  all) shots; gifs; phone; story ;;
esac
echo "wrote the README media to $MEDIA and the store screenshots to $PHONE"
