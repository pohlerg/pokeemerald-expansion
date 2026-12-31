MauvilleCity_House1_MapScripts::
	.byte 0

MauvilleCity_House1_EventScript_Woman::
	lock
	faceplayer
	goto_if_set FLAG_BADGE03_GET, MauvilleCity_House1_EventScript_WomanSafe
	msgbox MauvilleCity_House1_Text_StayInside, MSGBOX_DEFAULT
	release
	end

MauvilleCity_House1_EventScript_WomanSafe::
	msgbox MauvilleCity_House1_Text_StormIsOver, MSGBOX_DEFAULT
	release
	end

MauvilleCity_House1_Text_StayInside:
	.string "AQUA and MAGMA fight on every corner,\n"
	.string "and that storm won't let up.\p"
	.string "I've never seen Wattson so angry.\n"
	.string "I'm staying inside!$"

MauvilleCity_House1_Text_StormIsOver:
	.string "The sky is clear and both teams have\n"
	.string "left town. What a relief!$"
