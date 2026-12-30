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
- The Route 103 rival has a level 5 Eevee in all six versions.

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
- The full test suite has not been run to completion with these rules. Some upstream tests that expect normal IVs, EVs or accuracy (such as `test/battle/trainer_control.c`) are expected to fail and need updating.
- The tests for Trainer IVs and 100% accuracy were written but not yet run.
