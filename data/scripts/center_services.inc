@ The helper in every Pokémon Center. The C part is in src/center_services.c, the prices in
@ include/constants/center_services.h.
EventScript_CenterServices::
	lock
	faceplayer
	msgbox CenterServices_Text_Intro, MSGBOX_DEFAULT
	goto EventScript_CenterServices_Menu

EventScript_CenterServices_Again::
	msgbox CenterServices_Text_More, MSGBOX_DEFAULT
EventScript_CenterServices_Menu::
	dynmultichoice 0, 0, FALSE, 6, 0, DYN_MULTICHOICE_CB_NONE, CenterServices_Text_MenuName, CenterServices_Text_MenuStatus, CenterServices_Text_MenuMove, CenterServices_Text_MenuNature, CenterServices_Text_MenuIVs, gText_Exit
	switch VAR_RESULT
	case 0, EventScript_CenterServices_Nickname
	case 1, EventScript_CenterServices_Status
	case 2, EventScript_CenterServices_Move
	case 3, EventScript_CenterServices_Nature
	case 4, EventScript_CenterServices_IVs
	msgbox CenterServices_Text_Bye, MSGBOX_DEFAULT
	release
	end

EventScript_CenterServices_Egg::
	msgbox CenterServices_Text_Egg, MSGBOX_DEFAULT
	goto EventScript_CenterServices_Again

EventScript_CenterServices_NotEnoughScales::
	msgbox CenterServices_Text_NoScales, MSGBOX_DEFAULT
	goto EventScript_CenterServices_Again

EventScript_CenterServices_Nickname::
	msgbox CenterServices_Text_WhichMon, MSGBOX_DEFAULT
	special ChoosePartyMon
	goto_if_ge VAR_0x8004, PARTY_SIZE, EventScript_CenterServices_Again
	callnative CenterServiceCheckMon
	goto_if_eq VAR_RESULT, CENTER_SERVICE_MON_EGG, EventScript_CenterServices_Egg
	msgbox CenterServices_Text_NewName, MSGBOX_DEFAULT
	call Common_EventScript_NameReceivedPartyMon
	callnative CenterServiceCheckMon
	msgbox CenterServices_Text_Named, MSGBOX_DEFAULT
	goto EventScript_CenterServices_Again

EventScript_CenterServices_Status::
	msgbox CenterServices_Text_WhichMon, MSGBOX_DEFAULT
	special ChoosePartyMon
	goto_if_ge VAR_0x8004, PARTY_SIZE, EventScript_CenterServices_Again
	callnative CenterServiceCheckMon
	goto_if_eq VAR_RESULT, CENTER_SERVICE_MON_EGG, EventScript_CenterServices_Egg
	goto_if_eq VAR_RESULT, CENTER_SERVICE_MON_FAINTED, EventScript_CenterServices_Fainted
	msgbox CenterServices_Text_WhichStatus, MSGBOX_DEFAULT
	dynmultichoice 0, 0, FALSE, 6, 0, DYN_MULTICHOICE_CB_NONE, CenterServices_Text_Burn, CenterServices_Text_Poison, CenterServices_Text_Toxic, CenterServices_Text_Paralysis, CenterServices_Text_Sleep, CenterServices_Text_Freeze
	switch VAR_RESULT
	case 0, EventScript_CenterServices_Burn
	case 1, EventScript_CenterServices_Poison
	case 2, EventScript_CenterServices_Toxic
	case 3, EventScript_CenterServices_Paralysis
	case 4, EventScript_CenterServices_Sleep
	case 5, EventScript_CenterServices_Freeze
	goto EventScript_CenterServices_Again

EventScript_CenterServices_Burn::
	setstatus1 STATUS1_BURN, VAR_0x8004
	goto EventScript_CenterServices_StatusDone

EventScript_CenterServices_Poison::
	setstatus1 STATUS1_POISON, VAR_0x8004
	goto EventScript_CenterServices_StatusDone

EventScript_CenterServices_Toxic::
	setstatus1 STATUS1_TOXIC_POISON, VAR_0x8004
	goto EventScript_CenterServices_StatusDone

EventScript_CenterServices_Paralysis::
	setstatus1 STATUS1_PARALYSIS, VAR_0x8004
	goto EventScript_CenterServices_StatusDone

EventScript_CenterServices_Sleep::
	setstatus1 STATUS1_SLEEP_TURN(3), VAR_0x8004
	goto EventScript_CenterServices_StatusDone

EventScript_CenterServices_Freeze::
	setstatus1 STATUS1_FROSTBITE, VAR_0x8004
	goto EventScript_CenterServices_StatusDone

EventScript_CenterServices_StatusDone::
	playse SE_SUCCESS
	msgbox CenterServices_Text_StatusDone, MSGBOX_DEFAULT
	goto EventScript_CenterServices_Again

EventScript_CenterServices_Fainted::
	msgbox CenterServices_Text_Fainted, MSGBOX_DEFAULT
	goto EventScript_CenterServices_Again

EventScript_CenterServices_Move::
	checkitem ITEM_HEART_SCALE, CENTER_SERVICE_PRICE_MOVE
	goto_if_eq VAR_RESULT, FALSE, EventScript_CenterServices_NoScale
	msgbox CenterServices_Text_WhichMon, MSGBOX_DEFAULT
	special ChoosePartyMon
	goto_if_ge VAR_0x8004, PARTY_SIZE, EventScript_CenterServices_Again
	callnative CenterServiceCheckMon
	goto_if_eq VAR_RESULT, CENTER_SERVICE_MON_EGG, EventScript_CenterServices_Egg
	setmoverelearnerstate MOVE_RELEARNER_LEVEL_UP_MOVES
	special Special_HasMoveToRelearn
	goto_if_eq VAR_RESULT, FALSE, EventScript_CenterServices_NoMoves
	msgbox CenterServices_Text_WhichMove, MSGBOX_DEFAULT
	special TeachMoveRelearnerMove
	goto_if_eq VAR_RESULT, FALSE, EventScript_CenterServices_Again
	removeitem ITEM_HEART_SCALE, CENTER_SERVICE_PRICE_MOVE
	msgbox CenterServices_Text_MoveDone, MSGBOX_DEFAULT
	goto EventScript_CenterServices_Again

EventScript_CenterServices_NoScale::
	msgbox CenterServices_Text_NoScale, MSGBOX_DEFAULT
	goto EventScript_CenterServices_Again

EventScript_CenterServices_NoMoves::
	msgbox CenterServices_Text_NoMoves, MSGBOX_DEFAULT
	goto EventScript_CenterServices_Again

EventScript_CenterServices_Nature::
	buffernumberstring STR_VAR_3, CENTER_SERVICE_PRICE_NATURE
	checkitem ITEM_HEART_SCALE, CENTER_SERVICE_PRICE_NATURE
	goto_if_eq VAR_RESULT, FALSE, EventScript_CenterServices_NotEnoughScales
	msgbox CenterServices_Text_WhichMon, MSGBOX_DEFAULT
	special ChoosePartyMon
	goto_if_ge VAR_0x8004, PARTY_SIZE, EventScript_CenterServices_Again
	callnative CenterServiceCheckMon
	goto_if_eq VAR_RESULT, CENTER_SERVICE_MON_EGG, EventScript_CenterServices_Egg
	msgbox CenterServices_Text_WhichNature, MSGBOX_DEFAULT
	dynmultichoice 0, 0, FALSE, 6, 0, DYN_MULTICHOICE_CB_NONE, CenterServices_Text_NatureHardy, CenterServices_Text_NatureLonely, CenterServices_Text_NatureBrave, CenterServices_Text_NatureAdamant, CenterServices_Text_NatureNaughty, CenterServices_Text_NatureBold, CenterServices_Text_NatureDocile, CenterServices_Text_NatureRelaxed, CenterServices_Text_NatureImpish, CenterServices_Text_NatureLax, CenterServices_Text_NatureTimid, CenterServices_Text_NatureHasty, CenterServices_Text_NatureSerious, CenterServices_Text_NatureJolly, CenterServices_Text_NatureNaive, CenterServices_Text_NatureModest, CenterServices_Text_NatureMild, CenterServices_Text_NatureQuiet, CenterServices_Text_NatureBashful, CenterServices_Text_NatureRash, CenterServices_Text_NatureCalm, CenterServices_Text_NatureGentle, CenterServices_Text_NatureSassy, CenterServices_Text_NatureCareful, CenterServices_Text_NatureQuirky
	goto_if_eq VAR_RESULT, MULTI_B_PRESSED, EventScript_CenterServices_Again
	callnative CenterServiceSetNature
	goto_if_eq VAR_RESULT, FALSE, EventScript_CenterServices_SameNature
	removeitem ITEM_HEART_SCALE, CENTER_SERVICE_PRICE_NATURE
	playse SE_SUCCESS
	msgbox CenterServices_Text_NatureDone, MSGBOX_DEFAULT
	goto EventScript_CenterServices_Again

EventScript_CenterServices_SameNature::
	msgbox CenterServices_Text_SameNature, MSGBOX_DEFAULT
	goto EventScript_CenterServices_Again

EventScript_CenterServices_IVs::
	buffernumberstring STR_VAR_3, CENTER_SERVICE_PRICE_IVS
	checkitem ITEM_HEART_SCALE, CENTER_SERVICE_PRICE_IVS
	goto_if_eq VAR_RESULT, FALSE, EventScript_CenterServices_NotEnoughScales
	msgbox CenterServices_Text_WhichMon, MSGBOX_DEFAULT
	special ChoosePartyMon
	goto_if_ge VAR_0x8004, PARTY_SIZE, EventScript_CenterServices_Again
	callnative CenterServiceCheckMon
	goto_if_eq VAR_RESULT, CENTER_SERVICE_MON_EGG, EventScript_CenterServices_Egg
	goto_if_eq VAR_RESULT, CENTER_SERVICE_MON_FAINTED, EventScript_CenterServices_Fainted
	goto_if_eq VAR_RESULT, CENTER_SERVICE_MON_PERFECT_IVS, EventScript_CenterServices_PerfectIVs
	msgbox CenterServices_Text_ConfirmIVs, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, EventScript_CenterServices_Again
	callnative CenterServiceMaxIVs
	removeitem ITEM_HEART_SCALE, CENTER_SERVICE_PRICE_IVS
	playse SE_SUCCESS
	msgbox CenterServices_Text_IVsDone, MSGBOX_DEFAULT
	goto EventScript_CenterServices_Again

EventScript_CenterServices_PerfectIVs::
	msgbox CenterServices_Text_PerfectIVs, MSGBOX_DEFAULT
	goto EventScript_CenterServices_Again

CenterServices_Text_Intro:
	.string "Welcome! I look after POKéMON in ways\n"
	.string "the nurse can't.\p"
	.string "What can I do for you?$"

CenterServices_Text_More:
	.string "Anything else?$"

CenterServices_Text_Bye:
	.string "Come back anytime!$"

CenterServices_Text_WhichMon:
	.string "Which POKéMON?$"

CenterServices_Text_Egg:
	.string "That's an EGG. Let it hatch first.$"

CenterServices_Text_Fainted:
	.string "{STR_VAR_1} has fainted.\n"
	.string "Please have the nurse heal it first.$"

CenterServices_Text_NewName:
	.string "What should its new name be?$"

CenterServices_Text_Named:
	.string "From now on, it's {STR_VAR_1}!$"

CenterServices_Text_WhichStatus:
	.string "Which status should it have?$"

CenterServices_Text_StatusDone:
	.string "Done! The nurse can cure it whenever\n"
	.string "you like.$"

CenterServices_Text_NoScales:
	.string "That costs {STR_VAR_3} HEART SCALES, and\n"
	.string "you don't have enough.$"

CenterServices_Text_NoScale:
	.string "That costs one HEART SCALE, and you\n"
	.string "don't have one.$"

CenterServices_Text_WhichMove:
	.string "Which move should it remember?$"

CenterServices_Text_NoMoves:
	.string "There is no move it can remember\n"
	.string "right now.$"

CenterServices_Text_MoveDone:
	.string "One HEART SCALE, thank you!$"

CenterServices_Text_WhichNature:
	.string "Which nature would you like?$"

CenterServices_Text_SameNature:
	.string "{STR_VAR_1} already has the\n"
	.string "{STR_VAR_2} nature.$"

CenterServices_Text_NatureDone:
	.string "{STR_VAR_1}'s nature is now {STR_VAR_2}!\n"
	.string "Two HEART SCALES, thank you!$"

CenterServices_Text_ConfirmIVs:
	.string "Raise all of {STR_VAR_1}'s IVs to 31\n"
	.string "for three HEART SCALES?$"

CenterServices_Text_PerfectIVs:
	.string "{STR_VAR_1}'s IVs are already perfect!$"

CenterServices_Text_IVsDone:
	.string "All of {STR_VAR_1}'s IVs are now 31!$"

CenterServices_Text_MenuName:
	.string "Change nickname$"

CenterServices_Text_MenuStatus:
	.string "Give a status$"

CenterServices_Text_MenuMove:
	.string "Remember a move (1)$"

CenterServices_Text_MenuNature:
	.string "Change nature (2)$"

CenterServices_Text_MenuIVs:
	.string "Max all IVs (3)$"

CenterServices_Text_Burn:
	.string "Burn$"

CenterServices_Text_Poison:
	.string "Poison$"

CenterServices_Text_Toxic:
	.string "Bad poison$"

CenterServices_Text_Paralysis:
	.string "Paralysis$"

CenterServices_Text_Sleep:
	.string "Sleep$"

CenterServices_Text_Freeze:
	.string "Frostbite$"

CenterServices_Text_NatureHardy:
	.string "Hardy (neutral)$"

CenterServices_Text_NatureLonely:
	.string "Lonely (+Atk -Def)$"

CenterServices_Text_NatureBrave:
	.string "Brave (+Atk -Speed)$"

CenterServices_Text_NatureAdamant:
	.string "Adamant (+Atk -Sp. Atk)$"

CenterServices_Text_NatureNaughty:
	.string "Naughty (+Atk -Sp. Def)$"

CenterServices_Text_NatureBold:
	.string "Bold (+Def -Atk)$"

CenterServices_Text_NatureDocile:
	.string "Docile (neutral)$"

CenterServices_Text_NatureRelaxed:
	.string "Relaxed (+Def -Speed)$"

CenterServices_Text_NatureImpish:
	.string "Impish (+Def -Sp. Atk)$"

CenterServices_Text_NatureLax:
	.string "Lax (+Def -Sp. Def)$"

CenterServices_Text_NatureTimid:
	.string "Timid (+Speed -Atk)$"

CenterServices_Text_NatureHasty:
	.string "Hasty (+Speed -Def)$"

CenterServices_Text_NatureSerious:
	.string "Serious (neutral)$"

CenterServices_Text_NatureJolly:
	.string "Jolly (+Speed -Sp. Atk)$"

CenterServices_Text_NatureNaive:
	.string "Naive (+Speed -Sp. Def)$"

CenterServices_Text_NatureModest:
	.string "Modest (+Sp. Atk -Atk)$"

CenterServices_Text_NatureMild:
	.string "Mild (+Sp. Atk -Def)$"

CenterServices_Text_NatureQuiet:
	.string "Quiet (+Sp. Atk -Speed)$"

CenterServices_Text_NatureBashful:
	.string "Bashful (neutral)$"

CenterServices_Text_NatureRash:
	.string "Rash (+Sp. Atk -Sp. Def)$"

CenterServices_Text_NatureCalm:
	.string "Calm (+Sp. Def -Atk)$"

CenterServices_Text_NatureGentle:
	.string "Gentle (+Sp. Def -Def)$"

CenterServices_Text_NatureSassy:
	.string "Sassy (+Sp. Def -Speed)$"

CenterServices_Text_NatureCareful:
	.string "Careful (+Sp. Def -Sp. Atk)$"

CenterServices_Text_NatureQuirky:
	.string "Quirky (neutral)$"
