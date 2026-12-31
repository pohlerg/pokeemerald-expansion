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
- The player's starters are Chespin (Battle Armor), Cyndaquil (Adaptability) and Piplup (Clear Body). The owner will rework their stats. Their evolutions keep the same ability, and none of them has a second one.
- The male player is Gold (`graphics/object_events/pics/people/gold/`, see `CREDITS.txt` there). The female player is Leaf from FireRed/LeafGreen, set up the same way (`leaf_player/`, `TRAINER_PIC_LEAF`, `player_frlg.pal`, `OBJ_EVENT_GFX_MAY_*` is the player, `OBJ_EVENT_GFX_RIVAL_MAY_*` the rival May). Dawn was tried and rejected for being too large. `OBJ_EVENT_GFX_BRENDAN_*` and `TRAINER_PIC_GOLD` are the player; `OBJ_EVENT_GFX_RIVAL_BRENDAN_*` and `TRAINER_PIC_BRENDAN` are the rival, who is still Brendan. Effects such as the surf blob keep using Brendan's and May's palettes.
- After changing `walking.png` or `running.png` of a character, delete `build/emerald/src/event_object_movement.o` or the old picture may stay in the ROM.
- The rival always has the Hoenn starter that beats the player's: Chespin -> Torchic, Cyndaquil -> Mudkip, Piplup -> Treecko. In trainer names the TREECKO/TORCHIC/MUDKIP suffix means the player's Grass/Fire/Water starter.
- First rival battle and first boss: the rival on the Route 103 bridge (`TRAINER_*_ROUTE_103_BRIDGE_*`). The level 5 battle was removed. The scene appears after the visit to Birch's lab and runs once (`VAR_ROUTE103_BRIDGE_STATE`).
- Bridge tiles painted over water in Porymap keep the water's elevation (1). Set them to 3 or the player cannot walk on them.
- Trainer IDs of removed trainers can be reused (Brandi, Aisha, Melina and the nine removed from Route 116; the ones ending in _1 also have rematches). Only 3 new trainer IDs are left before `MAX_TRAINERS_COUNT_EMERALD` (864) must be raised, which takes save space.
- Trainers use an AI modelled on Pokemon Run & Bun 1.07 (`AI_FLAG_RUN_AND_BUN_TRAINER`, scoring in `src/battle_ai_rnb.c`, switching in `src/battle_ai_switch.c`, search "RunAndBun"). `AI_RUN_AND_BUN_TRAINERS` in `include/config/ai.h` gives it to every normal trainer and overrides the `AI:` line in `trainers.party`; set it to FALSE to choose per trainer with `AI: Run And Bun Trainer`. The Battle Frontier and wild Pokemon keep the original AI.
- The AI rules come from Croven's "Pokemon Run and Bun (1.07) AI document" and the "Post-KO Switch-in AI" sheet (github.com/pranavmenonx/PokemonRunAndBunHelper). Rules that had to be made up are marked "Not in the document" in the code. The AI knows the player's stats, moves and abilities, but not held items it has not seen. Tests: `make check TESTS="Run and Bun AI"`.
- Hard level cap: 8 until the Route 103 bridge boss, 12 until Aqua Admin Shelly on Route 110, 15 until Wattson, then 20 until Roxanne (`GetLevelCapFromFlags` in `src/caps.c`). No EXP or candy past the cap. Wild Pokemon stay at least 4 levels below the cap everywhere (`WILD_LEVELS_BELOW_CAP`). Caps are off in test builds.
- Opening order: Robin (Route 101), Finch (Route 103 south), Calvin, Allen, Rick, Tiana (Route 102), Luna (Route 104), then the beach fishermen Ned, Billy, Darian. All are placed so their line of sight cannot be avoided. The ledge on Route 104 (y=57) forces the beach; it can be jumped going south.
- Two Magma grunts block Petalburg Woods (`VAR_ROUTE104_MAGMA_STATE`). Beating them sets `FLAG_BEAT_ROUTE_104_MAGMA_DUO`, which removes the Lotad on the Route 103 bridge. They stay until `FLAG_CLEARED_VERDANTURF` is set, so Roxanne cannot be reached before Wattson.
- Fern (Route 104 berry trees) is optional and gives TM Bullet Seed and access to a Rare Candy. A fisherman by the bridge gives the Super Rod. Fishing never fails (`I_FISHING_ALWAYS_BITES`).
- Text speed has an INSTANT choice in the options menu, and new games start with it. Battles are always in Set mode; the option is gone from the menu.
- Berry trees give 50 Berries (`OW_BERRY_PICK_AMOUNT`). Poke Balls cost 50.
- Right after the rescue, Birch's lab gives the Pokédex and 30 Poké Balls. There is no trip north to the rival. `FLAG_DEFEATED_RIVAL_ROUTE103` is set in the lab and lets the rival wait on the bridge. After the bridge battle the rival gives the care package (99 each of Rawst, Chesto, Cheri, Aspear and Oran Berries, one each of Silk Scarf, Miracle Seed, Mystic Water and Charcoal, `src/care_package.c`).
- A Rare Candy can raise a Pokemon one level past the cap (`GetCandyLevelCap` in `src/caps.c`); the Infinite Candy cannot. Rare Candies are meant to be a limited resource: one is behind Fern on Route 104, who steps aside when beaten. Keep them out of shops.
- In battle, Select on the move list picks up a move to swap its place (`B_MOVE_REARRANGEMENT_IN_BATTLE`). The swap stays after the battle.
- Weather from moves and Abilities lasts until the battle ends or other weather replaces it (`B_PERMANENT_WEATHER`, off in test builds unless a test turns it on; see `test/battle/baseline_weather.c`). Terrain still lasts 5 turns. The weather rocks (Damp Rock etc.) now do nothing.
- Starters show "Prof. Birch" as the place they were met (`METLOC_PROF_BIRCH`).
- Trainer themes should be an idea or a story (breakfast, hide and seek, a girl band), not a single type. The idea behind each team is noted in `my_edits/trainers.txt`.
- Wild Pokemon: no species appears in two places before the bridge boss, and stronger ones are rarer. Oldale Town's grass has only baby Pokemon, all except Pichu and Wynaut (the owner does not want Wynaut as an encounter anywhere), in two lists picked at random (`NUM_OLDALE_TOWN_TABLES`).
- Trainer tiers C/B/A/S are described in `my_edits/tiers.txt`. Only C is defined: base stat total 300 or lower, with resist berries, Oran, Lum and small type boosters. Trainer teams for a tier must only use Pokemon and items from it.
- Wild Pokemon before the bridge boss are listed in `my_edits/wild_pokemon.txt`; the game uses `src/data/wild_encounters.json`.
- `my_edits/pokemon.csv` is the source of truth for types, abilities, base stats, level-up moves and evolutions, and `my_edits/moves.csv` for move type, category, power and PP. The build turns them into `src/data/pokemon/species_edits.h` and `src/data/moves_edits.h` (`tools/species_csv/`), which override `species_info/`, `level_up_learnsets/` and `moves_info.h`. Change the CSVs, not those. Test builds ignore them. The owner's guide is `my_edits/HOW_TO_EDIT_POKEMON.txt`.
- Both sheets were filled from Pokemon Radical Red (JwowSquared/Radical-Red-Pokedex, `data.js`), except the starters' abilities. Ability 1 is the stronger normal ability, Ability 2 the hidden one: 50/50. Radical Red's custom abilities (Striker, Bone Zone, Feline Prowess, Blazing Soul, Bull/Quill Rush, Sage Power, Self Sufficient, Phoenix Down, Alchemic Power) do not exist here, so those Pokemon use their other or original ability. Its custom moves were replaced by the closest existing ones, and only move numbers were copied, not effects.
- Wild Pokemon must not be Ghost (for now; Fairy is allowed since 2026-12-31) or belong to a line with a weather-setting Ability (never). Weather moves such as Rain Dance are allowed.
- A helper in every Pokémon Center changes nicknames and gives a status for free, and takes Heart Scales for relearning a move (1), changing nature (2) and maxing IVs (3) (`data/scripts/center_services.inc`, `src/center_services.c`). The free move relearner on the summary screen was turned off for this. Shelly drops 3 Heart Scales; nothing else gives them early.
- Road to Mauville (Route 110): Timmy, Edward, Joseph, Alyssa, then Admin Shelly with five Pokemon (`TRAINER_SHELLY_ROUTE_110`, `FLAG_BEAT_ROUTE_110_AQUA_ADMIN`), all unavoidable. The old rival battle there is hidden, and its Dowsing Machine with it.
- About half of the wild Pokemon before the bridge are lines whose final form is weak (Wurmple, Ledyba). None has a base stat total above 350 (owner rule, no exceptions for rare ones).
- Regular trainers (not bosses) are 2-3 levels below the cap and as strong as C tier allows (owner rule): four useful, creative moves with coverage, attacks of 60 power or lower, any status move, no filler such as Growl, Leer or Bind. Moves need not be learnable in the original games. The game should not be a boss rush with easy trainers in between. Done for the 39 trainers up to Roxanne; bosses were left alone.
- Regular trainers before the bridge boss are level 5-6. The owner found Lava Plume at that point too strong.
- Status moves have at most 4 PP for everyone and PP Ups do not raise it (`B_STATUS_MOVE_MAX_PP`, off in test builds); trainers' Pokemon have at most 3 (`B_TRAINER_STATUS_MOVE_PP`).
- The player's Pokemon can never have setup moves: status moves that raise the user's own stats, evasion and Curse included (`B_PLAYER_SETUP_MOVES`, on in test builds; `IsSetupMove` in `src/pokemon.c`). They are skipped for wild and gift Pokemon, level-up, TMs, tutors, eggs, the move relearner, Sketch and the Pokedex move lists, and removed from the party, boxes and Day Care on Continue. A Pokemon left without moves gets Tackle. Damaging moves such as Power-Up Punch are fine, trainers keep setup moves, and `my_edits/pokemon.csv` can still list them. Focus Energy and Tailwind are not counted. TM04 Calm Mind, TM08 Bulk Up and TM32 Double Team are useless now and need new moves.
- All 28 Poke Ball types up to Gen 9 already exist with art and effects (`graphics/balls/`, `ITEM_DUSK_BALL` and so on); they only have to be put in a shop or given by a script. Do not copy Radical Red's art: no permission or license was found.
- The hill on Route 103 (west) needs the Mach Bike and holds an Eviolite.
- After the bridge on Route 103: Altering Cave is open from the start (small room, `gAlteringCave1`, Barboach and Tympole in the pool). The tree maze has no Cut trees and three battles, level 12 at most: Marcos, Rhett, then the double battle with Nico and Skye, who give TM51 Icy Wind and a Rare Candy.
- Four Aqua grunts on Route 110 block the way to Slateport until the Slateport museum event (`FLAG_HIDE_ROUTE_110_TEAM_AQUA`). The way north to Mauville is open.
- On the southern part of Route 104 the only grass is above the ledge.
- The first Pokemon in the party that has not fainted walks behind the player (`OW_FOLLOWERS_ENABLED`). It hides while surfing or cycling, and very large Pokemon hide inside buildings. Use `hidefollower` in a script if it gets in the way of a scene.
- Decorating maps with scattered flowers was tried and rejected as making them look worse.
- Test builds contain no trainer data (`gTrainers`), so trainer teams cannot be checked with `make check`.

- Gym order: Wattson first (Badge 3), then Roxanne (Badge 1). In both gyms the leader only battles after all trainers are beaten. Every trainer in Wattson's gym has an answer to Ground types. The switch and beam puzzle in Wattson's gym was removed at the owner's request; its five trainers stand so that none can be avoided (Ben, Kirk, Vivian, Angelo, Shawn from the entrance up).
- Mauville is full of Team Magma until Wattson is beaten (`FLAG_BADGE03_GET`): seven grunts who only talk, and a wall of five on Route 117 right outside Verdanturf. On entering Mauville from the south, the player sees two grunts run off to Verdanturf with Rydel, the bike shop owner (`MauvilleCity_EventScript_RydelTakenAway`, `FLAG_RYDEL_TAKEN_TO_VERDANTURF`). The rescue is in the middle of Verdanturf after Wattson: two battles back to back with no healing (`VerdanturfTown_EventScript_RescueRydel`, `TRAINER_GRUNT_VERDANTURF_1/2`, `FLAG_RESCUED_RYDEL`). Tabitha refuses to battle before it. Rydel then gives a bike in his shop. Policemen close the north (Route 111) and east (Route 118) until Roxanne is beaten. Their text must not say who has to be beaten (owner rule). On Route 118 four of them also cover the ledge at x=5, which can be jumped going east but not back; talking to one from behind takes the player back to the west side. Always include one-way ledges when checking a road block. The opening after Roxanne is a placeholder.
- Route 117 (Isaac, Lydia, Anna & Meg) is open before Wattson. After Wattson: Verdanturf (boss Tabitha, `TRAINER_TABITHA_VERDANTURF`), Rusturf Tunnel (Mike, a Magma digger, then rocks for Rock Smash; Tabitha is the only source of the HM, the man in Mauville was removed), Route 116 (Devan), Roxanne. All unavoidable. Magma's reason: use the tunnel to reach Devon in Rustboro and take Mauville from the land. Tabitha does not raise the level cap.
- Every Gym Leader has 6 Pokemon (owner rule). Only Wattson and Roxanne are done.
- Mauville City and Wattson's gym have a thunderstorm on the map, Roxanne's gym a sandstorm (`"weather"` in `map.json`). Battles there keep it to the end and weather moves cannot replace it; the thunderstorm also brings Electric Terrain, which only another terrain can replace. The Mauville storm is Wattson's anger at Team Magma and stops for good when he is beaten.
- Every boss (Gym Leaders, team admins and leaders, rivals, Wally) has their ace next to them on the map (`src/boss_ace.c`). In `map.json` the ace is the object right after the boss, with `OBJ_EVENT_GFX_BOSS_ACE`, `BossAce_EventScript` and the trainer constant in the sight field. The species is the highest level Pokemon of that team, so it follows `trainers.party`. It copies walking, adding and removing of its boss. Give new bosses one too, and check it does not end on the player's tile.
- All item balls and hidden items of the original game were removed. Only the owner's own (Eviolite on Route 103, Rare Candy on Route 104, TM Earthquake on Route 102) and the Abandoned Ship keys and Scanner are left.
- Route 111 has no trainers before the desert. Gabby and Ty are hidden there, and since their first battle is on that route they do not appear anywhere yet. The Winstrates are on hold until the owner picks the battle that brings them back; their house is locked (see `Route111_EventScript_HideWinstratesAndGabbyAndTy`).
- Route 102, above the waterfall (Surf and Waterfall needed): only Dratini and Bagon (`gRoute102_AboveWaterfall`, must stay right after `gRoute102` in `wild_encounters.json`) and TM Earthquake on the ledge, the only one in the game.
- Rose, Wade, Dalton and Deandre were removed from the west side of Route 118. Rock Smash always lowers Defense.
- Object graphics between `#if IS_FRLG` are blank in Emerald: the character is invisible but still blocks the way. The Policeman was enabled for Emerald.
- Continuing a save on a map whose characters changed since then reloads that map (`AreSavedObjectsOutdated` in `src/overworld.c`), so adding or removing characters does not mix up scripts.
- The Pokedex uses the HeartGold/SoulSilver look (`POKEDEX_PLUS_HGSS`).
- Route 110, Route 117 and Verdanturf (grass in the south west) only have wild C tier Pokemon (stat total 300 or lower), all different from each other and from the grass before the bridge.
- Every early area's wild Pokemon follow a theme (an idea, not only a type), with similar power inside an area and the better ones rare (owner request). Route 101 rodents and birds, 102 bugs, 103 only Grass types, 104 Fire and Water, 110 power lines and fumes, 117 flowers and diggers, Verdanturf daydreams, Rusturf Tunnel building site, 116 school rascals. The themes are written in `my_edits/wild_pokemon.txt`; give new areas one too.
- Bosses should have good but not guaranteed answers among the wild Pokemon nearby, still low power (owner rule). For Shelly (Drizzle, so permanent rain): Bellsprout, Croagunk, Helioptile, Tadbulb on Route 110. For Wattson: Baltoy in Altering Cave, Sandshrew, Sandile and Fomantis on Route 117. When the owner changes a boss team, check these again. Wingull has Drizzle as Hidden Ability only for Shelly.
- Poke Balls use the original size. Drawing them twice as big in battle was tried and rejected as far too big. Inclement Emerald's public files have the same balls and battle boxes as this project, so there is nothing to copy from there.
- Pokemon the player caught always obey (`B_OBEDIENCE_MECHANICS` is GEN_7).
- Do not change the landscape of any map unless the owner asks for that exact change. The redesigns of Routes 101, 102, 103 (west), 116 and 117 were undone on 2026-12-31 because they had too many visual errors; those maps are the original ones again. Kept because the owner asked for them: the bridge and tree maze on Route 103, the hill with the Eviolite (Route 103), the waterfall on Route 102, the beach ledge on Route 104, Altering Cave, and the grass in Littleroot, Oldale and Verdanturf.
- Tileset notes: cliffs are stacked rectangles of General tiles 104-125 with top 113, deep water is 368 with edges 384-402, waterfalls are 179/185/187/188, walkable stairs are 175 and 207. 232 is the muddy slope that only the Mach Bike gets up. A second cliff layer must lie fully inside the first. Water maps need a fishing table.

## Planned: later level caps
Caps in order: 8, 12, 15, 20, 26, 33, 37, 42, 45, 49, 53, 58, 65, 71 (the last may change).
Each cap rises when a boss is beaten, not only at gyms. The owner marks bosses with `(boss)` in `my_edits/trainers.txt`. Only the first four bosses are chosen (bridge rival, Shelly, Wattson, Roxanne), so Gym Badges temporarily stand in for the rest in `src/caps.c`.

## Planned next
1. Bosses for the later level caps
2. Pokémon types, abilities, stats, moves and evolutions: the owner edits `my_edits/pokemon.csv`, the build applies it
3. Shops and when items become available
4. Trainer battles, one gym section at a time, from `my_edits/trainers.txt`
5. Maps, which the owner will edit in Porymap, plus new trainers

`my_edits/` holds lists the owner edits by hand. Except for `pokemon.csv`, they do not change the game until applied to `src/data/trainers.party` or `src/data/wild_encounters.json`. Compare against git history to see what the owner changed.

## Open items
- The full test suite was run on 2026-12-30: 43 upstream tests fail, with or without the Run & Bun AI. They expect normal accuracy, IVs or EVs (such as `test/battle/trainer_control.c` and `test/pokemon.c`) and need updating. Any other failure is new.
- The Run & Bun AI has passed its tests but has not been played against yet.
- The Route 103 bridge scene has not been played through in an emulator yet.
- The road from Wattson to Roxanne and the new Route 117 have not been played in an emulator yet.
- The scene with Rydel in Mauville, his rescue in Verdanturf, Wattson ending the storm, and the bosses' aces have not been played in an emulator yet.
- Gold and Leaf have not been seen in an emulator yet. Still Brendan and May: the opening movie, the credits, the Frontier Pass head icon, the diving pose and the dowsing machine picture.
- The opening section (trainers, Magma double battle, Lotad, fishing, instant text) has not been played in an emulator yet.
