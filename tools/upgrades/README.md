# Burnout 3 Native • Upgrades 03 gameplay test

Extract the entire Windows artifact into a fresh writable folder. Double-click Play.cmd.
Choose your own US SLUS-21050 disc image under Game Data on the first run.
Select Start Game, then Settings > Upgrades. The HUD is already enabled.
No game assets, ISO, saves or music are provided. This is an unofficial test build.
Keep your normal installation separate. Skip upstream launcher updates on this copy.

Use left/right on Category to select World Tour, Road Rage, Boost, Traffic,
Display, Crash Physics, Rivals, Presets or HUD. World Tour Mods is off by default. Switch it on and enable
Extras Count for Progress before your first modified race on a fresh profile.
The latter is shared with Single Event. It affects records and unlocks.
Confirm medal, unlock and reload behaviour before using any valued save.

Suggested test: Moon Jump 100%, Instant Crash on, Full Crashbreaker after zero.
Start a World Tour race. Hold 4 to lift and press 5 to crash. Follow the
breaker prompt. Shortcuts can be bound under Controls. Leave and re-enter
events for gameplay changes. Crash junctions keep their native rules.
Road Rage Unlimited can prevent a timed event ending. Use Game for progression.
Blast radius affects player explosions. Full mode includes rivals. Driving gravity affects player
driving forces. Circuit laps applies to stock 2–8 lap races. G and gaps are estimates.

HDR is requested where available. Use Windows HDR and disable PS2 output simulation.
The standard 160 KiB track layout is selected. Never install enlarged Track640
assets in this profile. The default launcher uses bin/appdata/native for portable
data. Remove this test folder only after preserving any saves you need.

Gameplay checks
1. Finish a normal World Tour race on a new profile. Restart and check the medal.
2. Save gameplay to A. Enable World Tour Mods and try a capped field of two
   rivals, three laps on a circuit and 0% catch-up. Save to B. Load A and B to
   compare. Save and Load are one-shot controls. Back out normally to save.
   Slots include traffic and crash camera. They exclude HUD and progress consent.
3. Hold Aftertouch through a crash. Release to recover. Try Instant Recovery
   separately. It ends the physics timer immediately and overrides the hold.
   The camera and respawn sequence may still take time.
4. Use 120 Custom Seconds in Road Rage. Zero restores the selected time preset.
   Check damage, takedowns, timer expiry, medals and return to menu.
5. Extended Laps overrides Circuit Laps. Rival Limit only reduces existing
   race fields. It never adds cars. AI Difficulty scales speed matching targets.
   Rival Impact scales AI wreck launch impulses, including non-takedown crashes.

Optional data edits
Copy bin/WorldTour.pnach.example to bin/WorldTour.pnach. Enable PNACH DATA
and World Tour Mods, then restart with Play.cmd. Use SLUS-21050 only.
Only patch=1,EE,ADDRESS,word,VALUE with eight hexadecimal digits per field
is supported. Values are IEEE-754 single precision encoded in hexadecimal.
004C9CC4 accepts integer gravity from -40 through -1 (stock -20).
0064E740 accepts Road Rage duration in whole seconds from 1 through 1800.
File values override the corresponding controls. A duplicate, unknown address,
unsupported code or invalid value rejects the entire file. No raw code executes.
Remove the file and restart to clear imported values.

Source base: fishp0cket/burnout3-native-hdr, branch hdr-development.
The separate upgrades-dev workflow tests the settings model, builds the
Windows player and renderer and packages the HUD with the portable launcher.
The executable has not been validated in a live World Tour campaign.
