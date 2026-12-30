# Project notes

Pokémon Emerald ROM hack built on pokeemerald-expansion. The owner is new to coding: explain things in plain language and give step-by-step instructions. Work happens on the `baseline-rules` branch.

## Working here
- Build with `make -j$(nproc)`, which produces `pokeemerald.gba`. ROMs are git-ignored.
- Custom rules have tests: `make check TESTS="Baseline rules"` (see `test/baseline_rules.c`).
- Commit and push to GitHub when the owner asks for a backup.

## Rules already implemented
- EVs are always 0 (`P_ZERO_EVS`, `B_EV_CAP_TYPE`).
- Trainers' Pokémon have 31 IVs (`P_TRAINER_PERFECT_IVS`). Random IVs are 10-31 (`P_MIN_RANDOM_IV`).
- R switches between stats and IVs on the summary screen.
- Birch gives the Infinite Candy and Infinite Repel after the rescue. L in the overworld opens a menu with candy, Poké Vial (full heal) and a repel toggle (`data/scripts/quick_menu.inc`).
- Held items, including Berries, come back after battle (`B_RESTORE_HELD_BERRIES`). TMs are reusable.
- HM field moves only need the HM in the Bag, with no badge or teaching (`OW_HM_FIELD_MOVES_FROM_BAG`).
- Moves are never below 100% accuracy, except one-hit KO moves (`B_NO_INACCURATE_MOVES`).
- Character names use normal capitalization. Place names and words like TRAINER are still in capitals.
- The player's starters are Chespin (Battle Armor), Cyndaquil (Adaptability) and Piplup (Clear Body). The owner will rework their stats. Their evolutions still have normal abilities.
- The rival always has the Hoenn starter that beats the player's: Chespin -> Torchic, Cyndaquil -> Mudkip, Piplup -> Treecko. In trainer names the TREECKO/TORCHIC/MUDKIP suffix means the player's Grass/Fire/Water starter.
- First boss: the rival on the Route 103 bridge (`TRAINER_*_ROUTE_103_BRIDGE_*`). The scene appears after the level 5 rival battle and runs once (`VAR_ROUTE103_BRIDGE_STATE`).
- Bridge tiles painted over water in Porymap keep the water's elevation (1). Set them to 3 or the player cannot walk on them.
- Only 3 new trainer IDs are left before `MAX_TRAINERS_COUNT_EMERALD` (864) must be raised, which takes save space.
- Trainers use an AI modelled on Pokemon Run & Bun 1.07 (`AI_FLAG_RUN_AND_BUN_TRAINER`, scoring in `src/battle_ai_rnb.c`, switching in `src/battle_ai_switch.c`, search "RunAndBun"). `AI_RUN_AND_BUN_TRAINERS` in `include/config/ai.h` gives it to every normal trainer and overrides the `AI:` line in `trainers.party`; set it to FALSE to choose per trainer with `AI: Run And Bun Trainer`. The Battle Frontier and wild Pokemon keep the original AI.
- The AI rules come from Croven's "Pokemon Run and Bun (1.07) AI document" and the "Post-KO Switch-in AI" sheet (github.com/pranavmenonx/PokemonRunAndBunHelper). Rules that had to be made up are marked "Not in the document" in the code. The AI knows the player's stats, moves and abilities, but not held items it has not seen. Tests: `make check TESTS="Run and Bun AI"`.

## Planned: hard level caps
Caps in order: 9, 14, 20, 26, 33, 37, 42, 45, 49, 53, 58, 65, 71 (the last may change).
Each cap rises when a boss is beaten, not only at gyms. The owner marks bosses with `(boss)` in `my_edits/trainers.txt`. 13 caps means 12 bosses raise the cap.
Pokémon at the cap should gain no EXP, and the Infinite Candy should not go past it (proposed, not yet confirmed by the owner). See `src/caps.c` and `include/config/caps.h`.

## Planned next
1. Level caps
2. Pokémon types, abilities and stats, from `my_edits/pokemon.csv`
3. Shops and when items become available
4. Trainer battles, one gym section at a time, from `my_edits/trainers.txt`
5. Maps, which the owner will edit in Porymap, plus new trainers

`my_edits/` holds lists the owner edits by hand. They do not change the game until applied to `src/data/trainers.party` and `src/data/pokemon/species_info/`. Compare against git history to see what the owner changed.

## Open items
- The full test suite was run on 2026-12-30: 43 upstream tests fail, with or without the Run & Bun AI. They expect normal accuracy, IVs or EVs (such as `test/battle/trainer_control.c` and `test/pokemon.c`) and need updating. Any other failure is new.
- The Run & Bun AI has passed its tests but has not been played against yet.
- The Route 103 bridge scene has not been played through in an emulator yet.
- The bridge gives access to Route 110 before the first gym. The owner has not decided whether to block it.
