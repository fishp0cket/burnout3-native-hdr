# Windows HDR renderer for v1.5.2

This experimental DLL adds native scRGB output to the existing 64-bit
Windows port. It requires a working v1.5.2 installation and your own game
data. The test kit contains only the renderer, two launch scripts, and
documentation. It does not change your saves, settings, or installed mods.

## First run

1. Close the game and launcher. Make a spare copy of your working v1.5.2
   folder so the original stays intact. Extract the test zip separately.
2. In the spare folder, rename b3render.dll to b3render.original.dll.
   Copy the new b3render.dll, Play-HDR.cmd, and Check-HDR.cmd into that
   folder beside Burnout3Launcher.exe and native_play.exe.
3. In Windows Settings > System > Display, select the screen you intend
   to play on and turn on Use HDR. Disable Auto HDR and any third-party
   HDR conversion for this game while testing. In the port, keep the
   PS2 output simulation off.
4. Run Check-HDR.cmd and start the game from the launcher. In the game,
   five grey patches should appear near the top centre. From left to
   right they show black, paper white, two progressively brighter steps,
   and the peak reported by Windows. The launcher itself stays unchanged.
5. Close the game and launcher, then run Play-HDR.cmd for normal play.
   Start Burnout3Launcher.exe directly to compare with the stock SDR pass.

If no patches appear, check the run log for [HDR]. The line "scRGB FP16
active" reports the white and peak targets. A fallback message means the
game is using SDR. Check Windows HDR and PS2 output first. If Vulkan
cannot present scRGB, select D3D12 in Graphics API and restart the game.
If highlights look the same despite the bars, check the display's HDR
calibration and any monitor tone mapping. F12 screenshots are still SDR.

To remove the test, close the game, move the new DLL and the two scripts
out of the spare folder, then rename b3render.original.dll back to
b3render.dll. Alternatively use your original installation. Keep the DLL
paired with v1.5.2. Use a matching renderer after a game update.

## What to compare

Try the same daylight drive, a night race with headlights, reflections,
sparks, and a bright menu in both modes. Watch for lost detail around
bright lights, lifted blacks, too-bright HUD elements, changes to game
speed, and stutter. Use the same resolution, MSAA, and frame cap for both.
If reporting results, include the GPU, graphics API, resolution, the
[HDR] log line, and measured FPS for both runs.

## Output and controls

B3_HDR=1 opts into the HDR display pass. The scripts set this for their
own launcher and game process only. B3_HDR_CHECK=1 enables the patches.
Windows supplies the default SDR white level and HDR headroom. Optional
B3_HDR_WHITE (80 to 400) and B3_HDR_PEAK (100 to 10000) accept whole
nits, for example 180 and 600. Set them before running either script.
The effective peak is limited to the reported display peak. White must
be below that limit, or the renderer stays in SDR.

The new shader samples the existing floating-point scene before the
usual SDR clamp. It applies the game brightness multiplier, interprets
the result as extended sRGB, and converts to linear scRGB. An exponential
roll-off above white preserves linear RGB ratios. There is no frame
generation or additional full-screen copy. The FP16 swapchain does cost
more bandwidth than SDR. The original lighting, textures, and earlier
effects are unchanged. Detail already clipped in earlier passes cannot
be recovered. HUD and menus share the scene's curve. Independent HUD
paper white and wide-gamut grading are outside this first test.

## Building

The hdr-development workflow uses the upstream checked MinGW and SDL
packages. Set B3_HDR_DXC to the absolute path of DXC v1.9.2609 and run
tools/render/build_win.sh in the normal Windows build environment to
generate both the SPIR-V and DXIL variants. Leaving B3_HDR_DXC unset
builds the stock SDR renderer. Linux and macOS use the original shaders.
The automated tests check the curve and simulated window transitions.
Actual HDR output and performance require a Windows HDR display.
