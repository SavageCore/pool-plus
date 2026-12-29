# Notes for agents working on Pool+

## Build and test

```cmd
cd /d C:\Users\SavageCore\Documents\Git\pool-plus && set "VISE_SDK=C:\SDK\VISE-Offline-Luau-0.1.0-windows-x64" && build.cmd
cd /d C:\Users\SavageCore\Documents\Git\pool-plus && tests\run.cmd
```

`tests\run.cmd` should end with `8848 checks, 0 failed`.
The build output is `bin\PoolPlus.asi`; its config is `src\PoolPlus.ini`.

## Deploying to larp-hub (do this every time)

**Every build that is deployed must be pushed into larp-hub and enabled on every runner
that has mods** — not just copied to one runner. Do this after every code or ini change,
in the same task, and say in the final reply what was deployed.

larp-hub keeps the installed mods here:

- `C:\Users\SavageCore\AppData\Local\larp-hub\mods\3b6486f0\PoolPlus.asi` and `PoolPlus.ini`
  — the library copy of the **Pool+** plugin mod (id `3b6486f0`).
- `C:\Users\SavageCore\AppData\Local\larp-hub\mods\ff818140\poolplus_hud.luau`
  — the library copy of the **Pool+** script mod (id `ff818140`), matching
  `scripts\poolplus_hud.luau`.

The runner copies are hardlinked to the library copy, so writing the library file
updates every runner that has Pool+ enabled. Copy to the library copy first, then
verify each runner's file hash below.

Steps:

1. Check no runner is holding the `.asi` (`larp`, `vodka`, `tequila`,
   `game_scarlett_master` processes). If one is running, queue the copy until it
   closes (the file is locked while the game runs) instead of overwriting.
2. Copy the build into the library:
   - `bin\PoolPlus.asi` → `...\larp-hub\mods\3b6486f0\PoolPlus.asi`
   - `src\PoolPlus.ini` → `...\larp-hub\mods\3b6486f0\PoolPlus.ini`
   - `scripts\poolplus_hud.luau` → `...\larp-hub\mods\ff818140\poolplus_hud.luau`
     (whenever the script changed; it is hash-compared against the repo).
3. Make sure both Pool+ mods are enabled on **every runner that has mods**:
   - larp-more-better (`5d454768`)
   - Vodka (`19889abe`)
   - Tequila (`ef4e2ee9`)
   - Hustler-dev-win64 (`b0c4caf2`)
   - qfv (`3a0c14fe`)
   - Suspect (`180fd2a8`)
   - Darner (`d816bca7`)

   Use the larp-hub `enable_mod` tool with the mod id (`3b6486f0` for the plugin,
   `ff818140` for the script) and the runner name for any runner missing it, and
   check `list_mods` shows the runner in `enabled_in` for both. `Sunset` has no
   mods folders and is not a target.
4. Verify with `Get-FileHash` that every runner's `PoolPlus.asi` matches
   `bin\PoolPlus.asi`, every `PoolPlus.ini` matches `src\PoolPlus.ini`, and every
   `poolplus_hud.luau` matches `scripts\poolplus_hud.luau`. Current runner plugin
   paths:
   - `...\runner-builds\5d454768\plugins\`
   - `...\runner-builds\19889abe\plugins\`
   - `...\runner-builds\ef4e2ee9\plugins\`
   - `...\runner-builds\b0c4caf2\bin\plugins\`
   - `...\runner-builds\qfv\plugins\`
   - `C:\Users\SavageCore\AppData\Local\Suspect\native\native\plugins\`
   - `...\runner-builds\Darner\plugins\`

   The script goes in each runner's `scripts\` folder (Hustler's is `bin\scripts\`).

`C:\Games\GTAVI-Recomps\tequila` is a junction to the Tequila runner folder, so the
two are the same files.

Runtime logs live beside each runner's exe: `...\runner-builds\<runner>\vise.log`
(Pool+ lines are `Pool+ ...`). The runners' older `Plugins` layout and
`PoolPlus-local.log` files are leftovers and not used by the current build.
