Route103_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, Route103_OnTransition
	.byte 0

Route103_OnTransition:
	call Common_EventScript_SetupRivalGfxId
	call ProfBirch_EventScript_UpdateLocation
	call Route103_EventScript_UpdateBridgeRival
	end

@ The boss rival waits on the bridge from the visit to Birch's lab until being beaten
Route103_EventScript_UpdateBridgeRival::
	setflag FLAG_HIDE_ROUTE_103_BRIDGE_RIVAL
	goto_if_unset FLAG_DEFEATED_RIVAL_ROUTE103, Common_EventScript_NopReturn
	goto_if_eq VAR_ROUTE103_BRIDGE_STATE, 2, Route103_EventScript_BridgeRivalAlreadyBeaten
	setvar VAR_ROUTE103_BRIDGE_STATE, 1
	clearflag FLAG_HIDE_ROUTE_103_BRIDGE_RIVAL
	return

@ Saves from before the level cap existed can have the boss beaten without the flag
Route103_EventScript_BridgeRivalAlreadyBeaten::
	setflag FLAG_BEAT_ROUTE_103_BRIDGE_RIVAL
	return

@ Boss battle on the bridge
Route103_EventScript_BridgeRivalTriggerTop::
	setvar VAR_0x8008, 0
	goto Route103_EventScript_BridgeRivalScene
	end

Route103_EventScript_BridgeRivalTriggerMiddle::
	setvar VAR_0x8008, 1
	goto Route103_EventScript_BridgeRivalScene
	end

Route103_EventScript_BridgeRivalTriggerBottom::
	setvar VAR_0x8008, 2
	goto Route103_EventScript_BridgeRivalScene
	end

Route103_EventScript_BridgeRivalScene::
	lockall
	checkplayergender
	call_if_eq VAR_RESULT, MALE, Route103_EventScript_BridgeRivalMayMusic
	call_if_eq VAR_RESULT, FEMALE, Route103_EventScript_BridgeRivalBrendanMusic
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterRight
	applymovement LOCALID_ROUTE103_BRIDGE_RIVAL, Common_Movement_ExclamationMark
	waitmovement 0
	applymovement LOCALID_ROUTE103_BRIDGE_RIVAL, Common_Movement_Delay48
	waitmovement 0
	call_if_eq VAR_0x8008, 0, Route103_EventScript_BridgeRivalApproachTop
	call_if_eq VAR_0x8008, 1, Route103_EventScript_BridgeRivalApproachMiddle
	call_if_eq VAR_0x8008, 2, Route103_EventScript_BridgeRivalApproachBottom
	checkplayergender
	goto_if_eq VAR_RESULT, MALE, Route103_EventScript_BridgeRivalMay
	goto_if_eq VAR_RESULT, FEMALE, Route103_EventScript_BridgeRivalBrendan
	releaseall
	end

Route103_EventScript_BridgeRivalMayMusic::
	playbgm MUS_ENCOUNTER_MAY, TRUE
	return

Route103_EventScript_BridgeRivalBrendanMusic::
	playbgm MUS_ENCOUNTER_BRENDAN, TRUE
	return

Route103_EventScript_BridgeRivalApproachTop::
	applymovement LOCALID_ROUTE103_BRIDGE_RIVAL, Route103_Movement_BridgeRivalApproachTop
	waitmovement 0
	return

Route103_EventScript_BridgeRivalApproachMiddle::
	applymovement LOCALID_ROUTE103_BRIDGE_RIVAL, Route103_Movement_BridgeRivalApproachMiddle
	waitmovement 0
	return

Route103_EventScript_BridgeRivalApproachBottom::
	applymovement LOCALID_ROUTE103_BRIDGE_RIVAL, Route103_Movement_BridgeRivalApproachBottom
	waitmovement 0
	return

Route103_EventScript_BridgeRivalMay::
	msgbox Route103_Text_BridgeMayIntro, MSGBOX_DEFAULT
	switch VAR_STARTER_MON
	case 0, Route103_EventScript_BridgeRivalMayGrass
	case 1, Route103_EventScript_BridgeRivalMayFire
	case 2, Route103_EventScript_BridgeRivalMayWater
	end

Route103_EventScript_BridgeRivalMayGrass::
	trainerbattle_no_intro TRAINER_MAY_ROUTE_103_BRIDGE_TREECKO, Route103_Text_BridgeRivalDefeated
	goto Route103_EventScript_BridgeRivalMayAfter
	end

Route103_EventScript_BridgeRivalMayFire::
	trainerbattle_no_intro TRAINER_MAY_ROUTE_103_BRIDGE_TORCHIC, Route103_Text_BridgeRivalDefeated
	goto Route103_EventScript_BridgeRivalMayAfter
	end

Route103_EventScript_BridgeRivalMayWater::
	trainerbattle_no_intro TRAINER_MAY_ROUTE_103_BRIDGE_MUDKIP, Route103_Text_BridgeRivalDefeated
	goto Route103_EventScript_BridgeRivalMayAfter
	end

Route103_EventScript_BridgeRivalMayAfter::
	msgbox Route103_Text_BridgeMayAfter, MSGBOX_DEFAULT
	goto Route103_EventScript_BridgeRivalExit
	end

Route103_EventScript_BridgeRivalBrendan::
	msgbox Route103_Text_BridgeBrendanIntro, MSGBOX_DEFAULT
	switch VAR_STARTER_MON
	case 0, Route103_EventScript_BridgeRivalBrendanGrass
	case 1, Route103_EventScript_BridgeRivalBrendanFire
	case 2, Route103_EventScript_BridgeRivalBrendanWater
	end

Route103_EventScript_BridgeRivalBrendanGrass::
	trainerbattle_no_intro TRAINER_BRENDAN_ROUTE_103_BRIDGE_TREECKO, Route103_Text_BridgeRivalDefeated
	goto Route103_EventScript_BridgeRivalBrendanAfter
	end

Route103_EventScript_BridgeRivalBrendanFire::
	trainerbattle_no_intro TRAINER_BRENDAN_ROUTE_103_BRIDGE_TORCHIC, Route103_Text_BridgeRivalDefeated
	goto Route103_EventScript_BridgeRivalBrendanAfter
	end

Route103_EventScript_BridgeRivalBrendanWater::
	trainerbattle_no_intro TRAINER_BRENDAN_ROUTE_103_BRIDGE_MUDKIP, Route103_Text_BridgeRivalDefeated
	goto Route103_EventScript_BridgeRivalBrendanAfter
	end

Route103_EventScript_BridgeRivalBrendanAfter::
	msgbox Route103_Text_BridgeBrendanAfter, MSGBOX_DEFAULT
	goto Route103_EventScript_BridgeRivalExit
	end

Route103_EventScript_BridgeRivalExit::
	msgbox Route103_Text_CarePackageIntro, MSGBOX_DEFAULT
	callnative GiveCarePackage
	playfanfare MUS_OBTAIN_ITEM
	message Route103_Text_ReceivedCarePackage
	waitmessage
	waitfanfare
	waitbuttonpress
	msgbox Route103_Text_CarePackageContents, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ROUTE103_BRIDGE_RIVAL, Route103_Movement_BridgeRivalExit
	waitmovement 0
	removeobject LOCALID_ROUTE103_BRIDGE_RIVAL
	setvar VAR_ROUTE103_BRIDGE_STATE, 2
	setflag FLAG_BEAT_ROUTE_103_BRIDGE_RIVAL
	playfanfare MUS_LEVEL_UP
	msgbox Route103_Text_LevelCapRaised, MSGBOX_DEFAULT
	waitfanfare
	closemessage
	savebgm MUS_DUMMY
	fadedefaultbgm
	releaseall
	end

Route103_Movement_BridgeRivalApproachTop:
	walk_left
	walk_left
	walk_left
	walk_left
	walk_up
	walk_in_place_faster_left
	step_end

Route103_Movement_BridgeRivalApproachMiddle:
	walk_left
	walk_left
	walk_left
	walk_left
	step_end

Route103_Movement_BridgeRivalApproachBottom:
	walk_left
	walk_left
	walk_left
	walk_left
	walk_down
	walk_in_place_faster_left
	step_end

Route103_Movement_BridgeRivalExit:
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	step_end

Route103_EventScript_Boy::
	msgbox Route103_Text_ShouldHaveBroughtPotion, MSGBOX_NPC
	end

Route103_EventScript_Man::
	msgbox Route103_Text_ShortcutToOldale, MSGBOX_NPC
	end

Route103_EventScript_RouteSign::
	msgbox Route103_Text_RouteSign, MSGBOX_SIGN
	end

Route103_EventScript_Daisy::
	trainerbattle_single TRAINER_DAISY, Route103_Text_DaisyIntro, Route103_Text_DaisyDefeated
	msgbox Route103_Text_DaisyPostBattle, MSGBOX_AUTOCLOSE
	end

Route103_EventScript_Amy::
	trainerbattle_double TRAINER_AMY_AND_LIV_1, Route103_Text_AmyIntro, Route103_Text_AmyDefeated, Route103_Text_AmyNotEnoughPokemon, Route102_EventScript_AmyRegisterMatchCallAfterBattle
	specialvar VAR_RESULT, ShouldTryRematchBattle
	goto_if_eq VAR_RESULT, TRUE, Route102_EventScript_AmyRematch
	msgbox Route103_Text_AmyPostBattle, MSGBOX_AUTOCLOSE
	end

Route102_EventScript_AmyRegisterMatchCallAfterBattle::
	msgbox Route103_Text_AmyLivRegister, MSGBOX_DEFAULT
	register_matchcall TRAINER_AMY_AND_LIV_1
	release
	end

Route102_EventScript_AmyRematch::
	trainerbattle_rematch_double TRAINER_AMY_AND_LIV_1, Route103_Text_AmyRematchIntro, Route103_Text_AmyRematchDefeated, Route103_Text_AmyRematchNotEnoughPokemon
	msgbox Route103_Text_AmyRematchPostBattle, MSGBOX_AUTOCLOSE
	end

Route103_EventScript_Liv::
	trainerbattle_double TRAINER_AMY_AND_LIV_1, Route103_Text_LivIntro, Route103_Text_LivDefeated, Route103_Text_LivNotEnoughPokemon, Route102_EventScript_LivRegisterMatchCallAfterBattle
	specialvar VAR_RESULT, ShouldTryRematchBattle
	goto_if_eq VAR_RESULT, TRUE, Route102_EventScript_LivRematch
	msgbox Route103_Text_LivPostBattle, MSGBOX_AUTOCLOSE
	end

Route102_EventScript_LivRegisterMatchCallAfterBattle::
	msgbox Route103_Text_AmyLivRegister, MSGBOX_DEFAULT
	register_matchcall TRAINER_AMY_AND_LIV_1
	release
	end

Route102_EventScript_LivRematch::
	trainerbattle_rematch_double TRAINER_AMY_AND_LIV_1, Route103_Text_LivRematchIntro, Route103_Text_LivRematchDefeated, Route103_Text_LivRematchNotEnoughPokemon
	msgbox Route103_Text_LivRematchPostBattle, MSGBOX_AUTOCLOSE
	end

Route103_EventScript_Andrew::
	trainerbattle_single TRAINER_ANDREW, Route103_Text_AndrewIntro, Route103_Text_AndrewDefeated
	msgbox Route103_Text_AndrewPostBattle, MSGBOX_AUTOCLOSE
	end

Route103_EventScript_Miguel::
	trainerbattle_single TRAINER_MIGUEL_1, Route103_Text_MiguelIntro, Route103_Text_MiguelDefeated, Route102_EventScript_MiguelRegisterMatchCallAfterBattle
	specialvar VAR_RESULT, ShouldTryRematchBattle
	goto_if_eq VAR_RESULT, TRUE, Route103_EventScript_MiguelRematch
	msgbox Route103_Text_MiguelPostBattle, MSGBOX_DEFAULT
	release
	end

Route102_EventScript_MiguelRegisterMatchCallAfterBattle::
	special PlayerFaceTrainerAfterBattle
	waitmovement 0
	msgbox Route103_Text_MiguelRegister, MSGBOX_DEFAULT
	register_matchcall TRAINER_MIGUEL_1
	release
	end

Route103_EventScript_MiguelRematch::
	trainerbattle_rematch TRAINER_MIGUEL_1, Route103_Text_MiguelRematchIntro, Route103_Text_MiguelRematchDefeated
	msgbox Route103_Text_MiguelRematchPostBattle, MSGBOX_AUTOCLOSE
	end

Route103_EventScript_Marcos::
	trainerbattle_single TRAINER_MARCOS, Route103_Text_MarcosIntro, Route103_Text_MarcosDefeated
	msgbox Route103_Text_MarcosPostBattle, MSGBOX_AUTOCLOSE
	end

Route103_EventScript_Rhett::
	trainerbattle_single TRAINER_RHETT, Route103_Text_RhettIntro, Route103_Text_RhettDefeated
	msgbox Route103_Text_RhettPostBattle, MSGBOX_AUTOCLOSE
	end

Route103_EventScript_Pete::
	trainerbattle_single TRAINER_PETE, Route103_Text_PeteIntro, Route103_Text_PeteDefeated
	msgbox Route103_Text_PetePostBattle, MSGBOX_AUTOCLOSE
	end

Route103_EventScript_Isabelle::
	trainerbattle_single TRAINER_ISABELLE, Route103_Text_IsabelleIntro, Route103_Text_IsabelleDefeated
	msgbox Route103_Text_IsabellePostBattle, MSGBOX_AUTOCLOSE
	end

Route103_Text_ShouldHaveBroughtPotion:
	.string "My POKéMON is staggeringly tired…\n"
	.string "I should have brought a POTION…$"

Route103_Text_ShortcutToOldale:
	.string "If you cross the sea from here,\n"
	.string "it'll be a shortcut to OLDALE TOWN.\p"
	.string "Fufufu, that's useful, isn't it?$"

Route103_Text_RouteSign:
	.string "ROUTE 103\n"
	.string "{DOWN_ARROW} OLDALE TOWN$"

Route103_Text_BridgeMayIntro:
	.string "May: There you are, {PLAYER}!\p"
	.string "My team and I have been training\n"
	.string "since last time.\p"
	.string "You're not crossing this bridge\n"
	.string "until you beat us!$"

Route103_Text_BridgeMayAfter:
	.string "May: Okay, you win.\p"
	.string "The road ahead gets tougher,\n"
	.string "so keep training.$"

Route103_Text_BridgeBrendanIntro:
	.string "Brendan: There you are, {PLAYER}!\p"
	.string "My team and I have been training\n"
	.string "since last time.\p"
	.string "You're not crossing this bridge\n"
	.string "until you beat us!$"

Route103_Text_BridgeBrendanAfter:
	.string "Brendan: Okay, you win.\p"
	.string "The road ahead gets tougher,\n"
	.string "so keep training.$"

Route103_Text_BridgeRivalDefeated:
	.string "No way…\n"
	.string "You've gotten even stronger!$"

Route103_EventScript_Finch::
	trainerbattle_single TRAINER_FINCH_ROUTE_103, Route103_Text_FinchIntro, Route103_Text_FinchDefeat
	msgbox Route103_Text_FinchPostBattle, MSGBOX_AUTOCLOSE
	end

Route103_Text_FinchIntro:
	.string "The early bird gets the worm!\n"
	.string "Mine found one in an apple.$"

Route103_Text_FinchDefeat:
	.string "Up too early…$"

Route103_Text_FinchPostBattle:
	.string "That apple is a DRAGON, you know.\n"
	.string "Look closely before you bite!$"

Route103_EventScript_Mike::
	trainerbattle_single TRAINER_MIKE_ROUTE_103, Route103_Text_MikeIntro, Route103_Text_MikeDefeat
	msgbox Route103_Text_MikePostBattle, MSGBOX_AUTOCLOSE
	end

Route103_Text_MikeIntro:
	.string "Fuel, gears, engine!\n"
	.string "I'm building a car out of POKéMON!$"

Route103_Text_MikeDefeat:
	.string "It broke down…$"

Route103_Text_MikePostBattle:
	.string "Someone is waiting further along\n"
	.string "the bridge. They look strong!$"

Route103_EventScript_Kenji::
	trainerbattle_single TRAINER_KENJI_ROUTE_103, Route103_Text_KenjiIntro, Route103_Text_KenjiDefeat
	msgbox Route103_Text_KenjiPostBattle, MSGBOX_AUTOCLOSE
	end

Route103_Text_KenjiIntro:
	.string "You see me? Then my hiding\n"
	.string "was only a test!$"

Route103_Text_KenjiDefeat:
	.string "Vanishing… any second now…$"

Route103_Text_KenjiPostBattle:
	.string "A true ninja strikes first.\n"
	.string "FAKE OUT is the way!$"

Route103_EventScript_BridgeLotad::
	lock
	faceplayer
	waitse
	playmoncry SPECIES_LOTAD, CRY_MODE_NORMAL
	msgbox Route103_Text_BridgeLotad, MSGBOX_DEFAULT
	waitmoncry
	release
	end

Route103_EventScript_SuperRodFisherman::
	lock
	faceplayer
	goto_if_set FLAG_RECEIVED_SUPER_ROD, Route103_EventScript_SuperRodFishermanAfter
	msgbox Route103_Text_TakeSuperRod, MSGBOX_DEFAULT
	giveitem ITEM_SUPER_ROD
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	setflag FLAG_RECEIVED_SUPER_ROD
Route103_EventScript_SuperRodFishermanAfter::
	msgbox Route103_Text_SuperRodAdvice, MSGBOX_DEFAULT
	release
	end

Route103_Text_BridgeLotad:
	.string "LOTAD: Lo… tad…\p"
	.string "The LOTAD are napping across the\n"
	.string "bridge. They won't budge.\p"
	.string "Something near PETALBURG WOODS must\n"
	.string "have scared them here.$"

Route103_Text_TakeSuperRod:
	.string "The bridge is packed with LOTAD, so\n"
	.string "I'm just fishing here instead.\p"
	.string "I have a spare rod. Take it!$"

Route103_Text_SuperRodAdvice:
	.string "Face the water and use the rod.\n"
	.string "You'll get a bite every time!\p"
	.string "The spot just south of the bridge\n"
	.string "is a good one.$"

Route103_Text_LevelCapRaised:
	.string "Your POKéMON can now grow\n"
	.string "up to Lv. 12!$"

Route103_Text_CarePackageIntro:
	.string "Oh, and Dad and I packed something\n"
	.string "for you. It's really heavy!$"

Route103_Text_ReceivedCarePackage:
	.string "{PLAYER} received\n"
	.string "the CARE PACKAGE!$"

Route103_Text_CarePackageContents:
	.string "It's full of BERRIES, plus four items\n"
	.string "that power up your POKéMON's moves!\p"
	.string "See you out there!$"

@ Nico and Skye wait at the end of the tree maze
Route103_EventScript_MazePair::
	lockall
	applymovement VAR_LAST_TALKED, Common_Movement_FacePlayer
	waitmovement 0
	goto_if_set FLAG_RECEIVED_ROUTE_103_MAZE_RARE_CANDY, Route103_EventScript_MazePairAfter
	goto_if_defeated TRAINER_NICO_ROUTE_103, Route103_EventScript_MazePairPrize
	msgbox Route103_Text_MazePairAsk, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Route103_EventScript_MazePairDeclined
	special HasEnoughMonsForDoubleBattle
	goto_if_ne VAR_RESULT, PLAYER_HAS_TWO_USABLE_MONS, Route103_EventScript_MazePairNeedTwoMons
	closemessage
	playbgm MUS_ENCOUNTER_COOL, FALSE
	trainerbattle_two_trainers TRAINER_NICO_ROUTE_103, Route103_Text_NicoDefeat, TRAINER_SKYE_ROUTE_103, Route103_Text_SkyeDefeat
Route103_EventScript_MazePairPrize::
	msgbox Route103_Text_MazePairPrize, MSGBOX_DEFAULT
	call_if_unset FLAG_RECEIVED_TM_ICY_WIND, Route103_EventScript_MazePairGiveTM
	goto_if_unset FLAG_RECEIVED_TM_ICY_WIND, Route103_EventScript_MazePairBagFull
	giveitem ITEM_RARE_CANDY
	goto_if_eq VAR_RESULT, FALSE, Route103_EventScript_MazePairBagFull
	setflag FLAG_RECEIVED_ROUTE_103_MAZE_RARE_CANDY
Route103_EventScript_MazePairAfter::
	msgbox Route103_Text_MazePairAfter, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

Route103_EventScript_MazePairGiveTM::
	giveitem ITEM_TM_ICY_WIND
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_NopReturn
	setflag FLAG_RECEIVED_TM_ICY_WIND
	return

Route103_EventScript_MazePairBagFull::
	msgbox gText_TooBadBagIsFull, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

Route103_EventScript_MazePairDeclined::
	msgbox Route103_Text_MazePairDeclined, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

Route103_EventScript_MazePairNeedTwoMons::
	msgbox Route103_Text_MazePairNeedTwoMons, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

Route103_Text_MazePairAsk:
	.string "Nico: You made it to the end!\p"
	.string "Skye: Out here, every day is a\n"
	.string "snow day. We fight side by side, and we\l"
	.string "don't hold back.\p"
	.string "Are you ready?$"

Route103_Text_MazePairDeclined:
	.string "Skye: Smart. Get ready first.$"

Route103_Text_MazePairNeedTwoMons:
	.string "Nico: We battle two on two. Come back\n"
	.string "with two POKéMON that can fight.$"

Route103_Text_NicoDefeat:
	.string "Wiped out!$"

Route103_Text_SkyeDefeat:
	.string "Our snow melted…$"

Route103_Text_MazePairPrize:
	.string "Nico: Nobody has beaten us before!\n"
	.string "These are for you.$"

Route103_Text_MazePairAfter:
	.string "Skye: ICY WIND always lowers\n"
	.string "the foe's Speed.\p"
	.string "Nico: It hits both foes, too!$"
