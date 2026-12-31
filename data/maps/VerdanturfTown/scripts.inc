VerdanturfTown_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, VerdanturfTown_OnTransition
	.byte 0

VerdanturfTown_OnTransition:
	setflag FLAG_VISITED_VERDANTURF_TOWN
	setvar VAR_CONTEST_HALL_STATE, 0
	call_if_set FLAG_RESCUED_RYDEL, VerdanturfTown_EventScript_DisableRescue
	end

VerdanturfTown_EventScript_DisableRescue::
	setvar VAR_TEMP_1, 1
	return

@ Two Magma grunts hold Rydel, the owner of the bike shop. Their battles come back to back with no healing in between.
@ Runs from every tile around them, so nothing here may depend on where the player stands
VerdanturfTown_EventScript_RescueRydel::
	lockall
	playbgm MUS_ENCOUNTER_MAGMA, FALSE
	applymovement LOCALID_VERDANTURF_HOSTAGE_GRUNT_1, Common_Movement_FacePlayer
	applymovement LOCALID_VERDANTURF_HOSTAGE_GRUNT_2, Common_Movement_FacePlayer
	applymovement LOCALID_VERDANTURF_RYDEL, Common_Movement_FacePlayer
	waitmovement 0
	msgbox VerdanturfTown_Text_RydelSeesPlayer, MSGBOX_DEFAULT
	playse SE_PIN
	applymovement LOCALID_VERDANTURF_HOSTAGE_GRUNT_1, Common_Movement_ExclamationMark
	waitmovement 0
	msgbox VerdanturfTown_Text_BackToBackIntro, MSGBOX_DEFAULT
	closemessage
	trainerbattle_no_intro TRAINER_GRUNT_VERDANTURF_1, VerdanturfTown_Text_HostageGrunt1Defeat
	msgbox VerdanturfTown_Text_SecondIntro, MSGBOX_DEFAULT
	closemessage
	trainerbattle_no_intro TRAINER_GRUNT_VERDANTURF_2, VerdanturfTown_Text_HostageGrunt2Defeat
	msgbox VerdanturfTown_Text_BackToBackAfter, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_VERDANTURF_HOSTAGE_GRUNT_1
	removeobject LOCALID_VERDANTURF_HOSTAGE_GRUNT_2
	playse SE_EXIT
	delay 30
	fadescreen FADE_FROM_BLACK
	savebgm MUS_DUMMY
	fadedefaultbgm
	applymovement LOCALID_VERDANTURF_RYDEL, Common_Movement_FacePlayer
	waitmovement 0
	msgbox VerdanturfTown_Text_RydelThanks, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_VERDANTURF_RYDEL
	setflag FLAG_RESCUED_RYDEL
	setvar VAR_TEMP_1, 1
	playse SE_EXIT
	delay 30
	fadescreen FADE_FROM_BLACK
	releaseall
	end

VerdanturfTown_EventScript_TabithaRydelFirst::
	msgbox VerdanturfTown_Text_TabithaRydelFirst, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

VerdanturfTown_Text_TabithaRydelFirst:
	.string "Tabitha: You want to fight me? Beat\n"
	.string "the two in the town square first.\p"
	.string "They're guarding our bike expert.$"

VerdanturfTown_Text_RydelSeesPlayer:
	.string "Rydel: You came all the way from\n"
	.string "MAUVILLE to help me!$"

VerdanturfTown_Text_BackToBackIntro:
	.string "GRUNT: It's that kid again! How did\n"
	.string "you get past our wall?\p"
	.string "GRUNT: Who cares? You can fight both\n"
	.string "of us, one after the other!$"

VerdanturfTown_Text_HostageGrunt1Defeat:
	.string "Heh. You're worn out now.$"

VerdanturfTown_Text_SecondIntro:
	.string "GRUNT: My turn! And no, you don't get\n"
	.string "to heal first!$"

VerdanturfTown_Text_HostageGrunt2Defeat:
	.string "How are you still standing?!$"

VerdanturfTown_Text_BackToBackAfter:
	.string "GRUNT: Fine, keep your bikes! You'll\n"
	.string "never get past Tabitha anyway!$"

VerdanturfTown_Text_RydelThanks:
	.string "Rydel: You saved me! I can't thank you\n"
	.string "enough, {PLAYER}.\p"
	.string "I'm going back to my shop in MAUVILLE.\n"
	.string "Come and see me. A BIKE is yours!$"

VerdanturfTown_EventScript_Twin::
	lock
	faceplayer
	goto_if_set FLAG_RUSTURF_TUNNEL_OPENED, VerdanturfTown_EventScript_TwinTunnelOpen
	msgbox VerdanturfTown_Text_ManTryingToDigTunnel, MSGBOX_DEFAULT
	applymovement LOCALID_VERDANTURF_TWIN, Common_Movement_FaceOriginalDirection
	waitmovement 0
	release
	end

VerdanturfTown_EventScript_TwinTunnelOpen::
	msgbox VerdanturfTown_Text_ManDugTunnelForLove, MSGBOX_DEFAULT
	applymovement LOCALID_VERDANTURF_TWIN, Common_Movement_FaceOriginalDirection
	waitmovement 0
	release
	end

VerdanturfTown_EventScript_Man::
	goto_if_unset FLAG_CLEARED_VERDANTURF, VerdanturfTown_EventScript_ManScared
	msgbox VerdanturfTown_Text_AirCleanHere, MSGBOX_NPC
	end

VerdanturfTown_EventScript_Camper::
	goto_if_unset FLAG_CLEARED_VERDANTURF, VerdanturfTown_EventScript_CamperScared
	msgbox VerdanturfTown_Text_MakeBattleTentDebut, MSGBOX_NPC
	end

VerdanturfTown_EventScript_Boy::
	lock
	faceplayer
	goto_if_unset FLAG_CLEARED_VERDANTURF, VerdanturfTown_EventScript_BoyScared
	goto_if_set FLAG_RUSTURF_TUNNEL_OPENED, VerdanturfTown_EventScript_BoyTunnelOpen
	msgbox VerdanturfTown_Text_GuyTryingToBustThroughCave, MSGBOX_DEFAULT
	release
	end

VerdanturfTown_EventScript_BoyTunnelOpen::
	msgbox VerdanturfTown_Text_EasyToGetToRustboroNow, MSGBOX_DEFAULT
	release
	end

VerdanturfTown_EventScript_TownSign::
	msgbox VerdanturfTown_Text_TownSign, MSGBOX_SIGN
	end

VerdanturfTown_EventScript_WandasHouseSign::
	msgbox VerdanturfTown_Text_WandasHouse, MSGBOX_SIGN
	end

VerdanturfTown_EventScript_BattleTentSign::
	msgbox VerdanturfTown_Text_BattleTentSign, MSGBOX_SIGN
	end

VerdanturfTown_EventScript_RusturfTunnelSign::
	msgbox VerdanturfTown_Text_RusturfTunnelSign, MSGBOX_SIGN
	end

VerdanturfTown_Text_ManTryingToDigTunnel:
	.string "My papa told me.\p"
	.string "He says this tunnel is full of\n"
	.string "timid POKéMON.\p"
	.string "They get all scared of loud noise and\n"
	.string "make a big uproar.\p"
	.string "So they had to stop the big tunnel\n"
	.string "project.\p"
	.string "But there's one man. He's trying to dig\n"
	.string "the tunnel by himself!$"

VerdanturfTown_Text_ManDugTunnelForLove:
	.string "There was a man who dug a tunnel for\n"
	.string "a lady he loved.\p"
	.string "I don't really get it, but hey!$"

VerdanturfTown_Text_AirCleanHere:
	.string "The way the winds blow, volcanic ash\n"
	.string "is never blown in this direction.\p"
	.string "The air is clean and delicious here.\n"
	.string "Living here should do wonders for even\l"
	.string "frail and sickly people.$"

VerdanturfTown_Text_MakeBattleTentDebut:
	.string "My POKéMON and I, we've been riding\n"
	.string "a hot winning streak.\p"
	.string "So I decided to make my BATTLE TENT\n"
	.string "debut in this town.$"

VerdanturfTown_Text_GuyTryingToBustThroughCave:
	.string "Did you see the cave next to the\n"
	.string "POKéMON MART?\p"
	.string "There's a guy in there who's trying to\n"
	.string "bust up boulders so he can bust out\l"
	.string "through to the other side.\p"
	.string "It'd be great if we could go through…\n"
	.string "It'll make it easy to visit RUSTBORO.$"

VerdanturfTown_Text_EasyToGetToRustboroNow:
	.string "That cave next to the POKéMON MART\n"
	.string "is now a tunnel to the other side.\p"
	.string "It's great--it's easy to go shop for\n"
	.string "new DEVON products in RUSTBORO now.$"

VerdanturfTown_Text_TownSign:
	.string "VERDANTURF TOWN\p"
	.string "“The windswept highlands with the\n"
	.string "sweet fragrance of grass.”$"

VerdanturfTown_Text_WandasHouse:
	.string "Wanda's HOUSE$"

VerdanturfTown_Text_BattleTentSign:
	.string "BATTLE TENT VERDANTURF SITE\n"
	.string "“Feast Your Eyes on Battles!”$"

VerdanturfTown_Text_RusturfTunnelSign:
	.string "RUSTURF TUNNEL\n"
	.string "“Linking RUSTBORO and VERDANTURF\p"
	.string "“The tunnel project has been\n"
	.string "canceled.”$"

VerdanturfTown_EventScript_ManScared::
	msgbox VerdanturfTown_Text_ManScared, MSGBOX_NPC
	end

VerdanturfTown_EventScript_CamperScared::
	msgbox VerdanturfTown_Text_CamperScared, MSGBOX_NPC
	end

VerdanturfTown_EventScript_BoyScared::
	msgbox VerdanturfTown_Text_BoyScared, MSGBOX_DEFAULT
	release
	end

VerdanturfTown_EventScript_MagmaGrunt2::
	msgbox VerdanturfTown_Text_MagmaGrunt2, MSGBOX_NPC
	end

VerdanturfTown_EventScript_MagmaGrunt3::
	msgbox VerdanturfTown_Text_MagmaGrunt3, MSGBOX_NPC
	end

@ Admin Tabitha and a grunt stand in the only gap in front of Rusturf Tunnel
VerdanturfTown_EventScript_Tabitha::
	lockall
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterUp
	waitmovement 0
	goto_if_unset FLAG_RESCUED_RYDEL, VerdanturfTown_EventScript_TabithaRydelFirst
	playbgm MUS_ENCOUNTER_MAGMA, FALSE
	msgbox VerdanturfTown_Text_TabithaIntro, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, VerdanturfTown_EventScript_TabithaDeclined
	msgbox VerdanturfTown_Text_TabithaBattle, MSGBOX_DEFAULT
	trainerbattle_no_intro TRAINER_TABITHA_VERDANTURF, VerdanturfTown_Text_TabithaDefeat
	msgbox VerdanturfTown_Text_TabithaAfter, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	setflag FLAG_CLEARED_VERDANTURF
	removeobject LOCALID_VERDANTURF_TABITHA
	removeobject LOCALID_VERDANTURF_GRUNT_1
	removeobject LOCALID_VERDANTURF_GRUNT_2
	removeobject LOCALID_VERDANTURF_GRUNT_3
	setflag FLAG_HIDE_ROUTE_116_WANDAS_BOYFRIEND
	clearflag FLAG_HIDE_RUSTURF_TUNNEL_WANDAS_BOYFRIEND
	clearflag FLAG_HIDE_RUSTURF_TUNNEL_WANDA
	playse SE_EXIT
	delay 30
	fadescreen FADE_FROM_BLACK
	savebgm MUS_DUMMY
	fadedefaultbgm
	call_if_unset FLAG_RECEIVED_HM_ROCK_SMASH, VerdanturfTown_EventScript_FindRockSmash
	closemessage
	releaseall
	end

VerdanturfTown_EventScript_TabithaDeclined::
	msgbox VerdanturfTown_Text_TabithaDeclined, MSGBOX_DEFAULT
	closemessage
	savebgm MUS_DUMMY
	fadedefaultbgm
	releaseall
	end

VerdanturfTown_EventScript_FindRockSmash::
	msgbox VerdanturfTown_Text_TabithaDroppedHM, MSGBOX_DEFAULT
	giveitem ITEM_HM_ROCK_SMASH
	setflag FLAG_RECEIVED_HM_ROCK_SMASH
	setflag FLAG_HIDE_ROUTE_111_ROCK_SMASH_TIP_GUY
	return

VerdanturfTown_Text_ManScared:
	.string "TEAM MAGMA marched in at dawn. They\n"
	.string "chased everyone out of the tunnel!$"

VerdanturfTown_Text_CamperScared:
	.string "Only the POKéMON CENTER is safe.\n"
	.string "Rest there before you try them.$"

VerdanturfTown_Text_BoyScared:
	.string "They want to blast that tunnel all\n"
	.string "the way through to RUSTBORO!$"

VerdanturfTown_Text_MagmaGrunt2:
	.string "Tabitha only fights TRAINERS worth\n"
	.string "his time. That's not you, kid.$"

VerdanturfTown_Text_MagmaGrunt3:
	.string "TEAM AQUA is after MAUVILLE. So we\n"
	.string "grabbed the town next door first!$"

VerdanturfTown_Text_TabithaIntro:
	.string "Tabitha: So you're the one who beat\n"
	.string "Wattson. Hehehe!\p"
	.string "AQUA wants MAUVILLE from the sea.\n"
	.string "We will take it from the land.\p"
	.string "This tunnel leads straight to\n"
	.string "RUSTBORO and DEVON's machines.\p"
	.string "With those, no city can stop us.\n"
	.string "Do you still want to pass?$"

VerdanturfTown_Text_TabithaDeclined:
	.string "Tabitha: Smart. Go and heal your\n"
	.string "POKéMON. We'll keep digging.$"

VerdanturfTown_Text_TabithaBattle:
	.string "Tabitha: Then my digging crew will\n"
	.string "bury you right here!$"

VerdanturfTown_Text_TabithaDefeat:
	.string "Hehe… My crew hit solid rock.$"

VerdanturfTown_Text_TabithaAfter:
	.string "Tabitha: Keep your little town.\n"
	.string "We're pulling out!\p"
	.string "The rest of our crew is still in the\n"
	.string "tunnel. Good luck with them!$"

VerdanturfTown_Text_TabithaDroppedHM:
	.string "TEAM MAGMA left something behind.\n"
	.string "It can break the rocks in the tunnel!$"
