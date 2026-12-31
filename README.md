# Burnout 3 Native HDR

A Windows-focused fork of [Burnout 3 Native](https://github.com/u0rhs/burnout3-native) for players who want to revisit *Burnout 3: Takedown* on a modern PC. The aim is to keep the handling, pace, and visual character of the PS2 game while improving how it looks at high refresh rates and giving players more control over World Tour.

**In development** · [Test builds](https://github.com/fishp0cket/burnout3-native-hdr/actions/workflows/upgrades-dev.yml) · [Setup and controls](https://github.com/fishp0cket/burnout3-native-hdr/blob/upgrades-dev/tools/upgrades/README.md) · [Development source](https://github.com/fishp0cket/burnout3-native-hdr/tree/upgrades-dev)

> [!IMPORTANT]
> Bring your own North American PS2 copy of *Burnout 3: Takedown* (NTSC-U, **SLUS-21050**). This unofficial project supplies no disc image, game assets, or soundtrack.

## What this fork adds

The original [native port](https://github.com/u0rhs/burnout3-native) provides widescreen rendering, high frame rates, modern controller support, and the game's 60 Hz simulation. This fork builds on that work. The Windows test builds on `upgrades-dev` are where you can try the changes below. The game code on `main` is still the upstream 1.5.2 baseline.

| Area | What you can try |
| --- | --- |
| HDR | Native scRGB output on Windows for HDR displays. |
| World Tour | Opt into gameplay changes such as Moon Jump, Instant Crash, and extra Crashbreaker options. Leave World Tour Mods off for the original rules. |
| HUD and controls | Customise the information shown during a race, bind shortcuts, and switch between gameplay presets. |
| Lighting | Compare ambient occlusion on and off in a split view, and tune vehicle and environment shading separately. This experiment can make existing shadows too dark. |
| Launcher | Check for updates, transfer settings between portable builds, and back up saves separately. |

## Where we're heading

- **Preserve the look of each track.** Starting with Silver Lake, the goal is to recreate road surfaces, grass, and rock faces at higher detail while keeping the colours and landmarks recognisable at racing speed. Scenery geometry is a longer-term goal.
- **Make lighting work across the whole scene.** Study how the original lighting and shadows interact before adding more shading. Explore baked ambient occlusion for static scenery and real-time contact shading for moving cars.
- **Keep racing responsive.** Target smooth frame pacing at 120 Hz and beyond, with graphics options that scale down for less powerful PCs.
- **Make World Tour easy to personalise.** Keep gameplay changes optional and test how medals, unlocks, and saved progress behave across events and updates.

These are development goals. The test builds do not include a replacement texture pack or baked ambient occlusion.

## Try a Windows development build

1. Sign in to GitHub, open [Upgrades development builds](https://github.com/fishp0cket/burnout3-native-hdr/actions/workflows/upgrades-dev.yml), and choose a successful run with an available Windows artifact.
2. Extract the entire ZIP into a new writable folder, separate from your usual installation.
3. Run `Play.cmd`, select your US disc image under **Game Data**, and choose **Start Game**.
4. Open **Settings → Upgrades** to explore the options. For lighting comparisons, start with the split view and watch the shadows beneath the cars.

> [!WARNING]
> **Use a fresh profile for modified World Tour events.** The **Extras Count for Progress** setting also affects Single Event records and unlocks. Back up valued saves before testing.

When reporting a problem, include the build number, track, event, GPU, and whether HDR and ambient occlusion were enabled. For lighting issues, a comparison from the same camera position is especially useful.

## Original port and credits

Thanks to [u0rhs and the Burnout 3 Native contributors](https://github.com/u0rhs/burnout3-native/graphs/contributors) for the native port that makes this fork possible. The [original player guide](docs/PLAYING.md) covers the base game and launcher. For the fork's portable builds, follow the [development guide](https://github.com/fishp0cket/burnout3-native-hdr/blob/upgrades-dev/tools/upgrades/README.md).

## License

The port's own code (platform layer, renderer, launcher, tools, mod kit and SDK, tests, docs) is released under the
[MIT licence](LICENSE). It does not cover the game: no game data is in this repository, and `gen/` (code generated
from a decompilation of the game) and `src/libs/` remain the property of the game's owners. Third-party components
keep their own licences. Details: [LICENSING.md](LICENSING.md).

## Acknowledgements

Thank you to everyone whose work this port stands on.

- [Hidden Palace](https://hiddenpalace.org/) for preserving the Burnout prototype disc images. Their debug builds,
  link maps and symbols give the decomp its names, and through it this port's.
- [The Cutting Room Floor](https://tcrf.net/) for their research into those prototypes and what they contain.
- [Nahelam](https://github.com/Nahelam) ([PS2-Game-Mods](https://github.com/Nahelam/PS2-Game-Mods), [B3Mod](https://github.com/Nahelam/B3Mod))
  for the most extensive public reverse engineering of the retail game and its function names, and for the PS2 mods
  that inspired MIRROR MODE, CRASHBREAKER IN EVERY MODE, the PARTY MODES, and the race options: the rivals' names and
  distances, the rivals' cars, the standing start, the Road Rage time limit and rival style, Burnout points, traffic
  that changes each race, DEFORMATION, the Chrome finish and the crash camera switch. Also START AT, the idle pause
  and long-event switches, the Crashbreaker's full blast and the car viewer. Also the replay viewer. The ideas only,
  none of their code.
- [Takedawn](https://github.com/xenophobentx/takedawn) (xenophobentx), [sp00nznet/burnout3](https://github.com/sp00nznet/burnout3)
  with [xboxrecomp](https://github.com/sp00nznet/xboxrecomp), and [burnout3-sw](https://github.com/antoxa2584x/burnout3-sw)
  for their research notes on the Xbox version (race clock, crash cameras, effects, HUD, track formats).
- [Panda_Venom](https://gbatemp.net/threads/burnout-3-takedown-usa-hd-remaster.621068/) for the Burnout 3: Takedown
  USA HD Remaster texture pack ([download](https://www.mediafire.com/file/gec85ndkk6b4wm4/SLUS-21050.7z/file),
  [support them on Ko-fi](https://ko-fi.com/pandavenom)), which the launcher's HD Textures page links to and can download
  and install.
- [ThirteenAG's WidescreenFixesPack](https://github.com/ThirteenAG/WidescreenFixesPack) and
  [Aero_'s PCSX2 patches](https://github.com/AeroWidescreen/PCSX2-Cheats) for locating the widescreen and HUD code.
- bryan (Braia), for the PCSX2 mods that inspired:
  - the HUD: the RPM meter, the boost bar shake and the takedown streak pitch;
  - the cameras: camera roll and the finish camera's set pieces;
  - play: manual gears, TIMED ELIMINATION, the traffic presets, traffic checking in two-player races and loose parts
    in Road Rage;
  - the car select: car stats, the rivals' turn signals, the paint picker and painted car pictures;
  - the reflections that reach further.

  The ideas only, none of their code.
- escape209, for the mod that put the Heavyweights in the garage, the idea behind the Heavyweights in Single Event.
- Fresh_Burnout3, for the traffic-checking edit behind TRAFFIC CHECK (2 PLAYERS) Extreme.
- KaylinMajeure, for the Traffic Checking mod restoring Burnout Revenge's code, the reference for
  TRAFFIC CHECK (2 PLAYERS) Revenge.
- Remco (SuperType1), for the Revenge-style orbit camera mod behind the orbit camera's feel (stopping at walls, its
  easing).
- [Zezacle](https://github.com/Zezacle), for the mods made for this port (Difficulty Tweaks, Paradise Boost, Relentless
  Road Rage and Shutup Stryker, on the launcher's Get Mods page) and a video showing the project off.
- [librw](https://github.com/aap/librw) (aap) as a reference for RenderWare's PS2 rasters and geometry packets.
- [Burn3](https://github.com/UwUCammie/Burn3) (UwUCammie), [PS2Recomp](https://github.com/ran-j/PS2Recomp) (ran-j) and
  [burnout3-pc](https://github.com/danielgomesvieira2000/burnout3-pc): other PC projects for the game.
- [PCSX2](https://pcsx2.net/) for its texture-pack and memory-card formats, which the port reads, and
  [mymcplus](https://github.com/thestr4ng3r/mymcplus) for PS2 save tooling.
- [splat](https://github.com/ethteck/splat) and [decomp.me](https://decomp.me) for the decompilation tooling.
- The PS2 homebrew documentation community ([ps2tek](https://psi-rockin.github.io/ps2tek/), [PS2SDK](https://github.com/ps2dev/ps2sdk))
  for hardware references.

<br>

<p align="center"><sub>Burnout 3: Takedown, its code, data, names and logo belong to their owners.</sub></p>
