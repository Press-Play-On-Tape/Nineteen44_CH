# Nineteen 44: Return to Midway, for CHGame

A vertical shooter over the Pacific. Shoot down fighters, bombers and destroyers, loop out of trouble, and keep an eye on your fuel, health and ammunition.

This is Filmote's Arduboy game ported to CHGame. The Arduboy version is kept in [Nineteen44/](Nineteen44/) and [Artwork/](Artwork/), with its [README](docs/README_Arduboy.md). MIT licence.

## Controls

| Button | Title | Playing |
|---|---|---|
| D-pad | LEFT / RIGHT: easy, medium, hard | Fly |
| A | Start | Fire (tap, or hold) |
| B | Credits, then A for the high scores | Loop the loop: nothing can hit you |
| SELECT | Sound on or off | |
| START | Start | Pause (hold 3 s: the CHGame menu) |

On the high score table, hold UP and DOWN together to clear it. Easy ends after 30 missions, medium after 60, hard never.

## Art

Every picture is a PNG in [art/](art/), at the size it is drawn. Edit one, then:

```
python3 scripts/make_art.py
```

and build. `art/sheet.png` is a preview of everything (it is not read).

- **Colours:** the 15 in [scripts/palette.py](scripts/palette.py). Anything else becomes the nearest. Change one there and it changes in the game too.
- **See-through:** transparent, or magenta (#FF00FF).
- **Strips:** these hold several frames side by side. The width must still divide by the number of frames.

| Picture | Frames |
|---|---|
| `Player` | 3: level, banking a little, banking hard (to the right; the left is mirrored) |
| `Player_Loop` | 12, round the loop |
| `Player_Fall` | 4, out of fuel |
| `Fighter`, `Ace` | 17, turning clockwise from straight up to straight down (mirrored for the other side: 32 directions) |
| `Explosion`, `Splash_Water` | 7 and 4 |

`scripts/draw_art.py` drew the first versions: the planes are small 3D models, lit and turned in the script. It never replaces a PNG that exists unless you name it: `python3 scripts/draw_art.py --force Bomber`.

## Flight paths

They are at the top of [src/Missions.h](src/Missions.h). A path is a starting direction, a speed, and legs of (frames, turn per frame), so a corner is always an arc. The formations and missions are below them.

## Changes from the Arduboy version

- It scrolls up the screen, not across, and uses the whole 128 x 128. Formations are spread across twice the width.
- Enemies fly curves, in 32 directions. They shoot the way they point, and destroyers' guns turn smoothly.
- One new formation (14) loops in pairs. The tunes are new.
- Holding A fires. Triple shots spread by 20 degrees, not 45. Bullets are faster.
- The speed, and how scarce items are, now build up over the missions. They were reset at each mission.

Fixed:

- Mirrored attacks: `setInvertX` / `setInvertY` always stored 0, so every plane flew the unmirrored path.
- The formation table had one entry twice, which shifted the rest: boats turned up in slots not marked as boat slots, so could cross islands.
- On hard, fuel, health and ammunition now carry over between missions, as the code meant them to. They were always refilled.
- Picking up fuel can no longer leave you with less.

## Building

Open `Nineteen44_CH.ino` in the Arduino IDE with the CHGame board package, or:

```
sh scripts/build.sh                 # both boards, into build/
python3 scripts/make_chgame.py      # build/Nineteen44_CH.chgame, for the SD card menu
```

It takes 41 KB of 50.9 KB of flash and 13.5 KB of 18.4 KB of RAM.

## Testing on a computer

`sh scripts/host_test/run.sh` plays the real sketch with an autopilot in about 10 seconds: every screen, every path, and whole games on each level. Pictures go to `scripts/host_test/shots/`, including `paths.png`, a plot of every formation. `python3 scripts/make_cart.py` then makes the menu picture from the title.
