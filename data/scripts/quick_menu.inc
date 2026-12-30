@ Opened by pressing L in the overworld once the player owns the Infinite Candy. See TryOpenQuickMenu.
.set QUICK_MENU_CANDY, 0
.set QUICK_MENU_VIAL,  1
.set QUICK_MENU_REPEL, 2

EventScript_QuickMenu::
	lockall
	playse SE_WIN_OPEN
	goto_if_set FLAG_INFINITE_REPEL, EventScript_QuickMenu_ShowRepelOn
	dynmultichoice 0, 0, FALSE, 4, 0, DYN_MULTICHOICE_CB_NONE, QuickMenu_Text_Candy, QuickMenu_Text_Vial, QuickMenu_Text_RepelOff, gText_Exit
	goto EventScript_QuickMenu_HandleChoice

EventScript_QuickMenu_ShowRepelOn:
	dynmultichoice 0, 0, FALSE, 4, 0, DYN_MULTICHOICE_CB_NONE, QuickMenu_Text_Candy, QuickMenu_Text_Vial, QuickMenu_Text_RepelOn, gText_Exit
EventScript_QuickMenu_HandleChoice:
	goto_if_eq VAR_RESULT, QUICK_MENU_CANDY, EventScript_QuickMenu_Candy
	goto_if_eq VAR_RESULT, QUICK_MENU_VIAL, EventScript_QuickMenu_Vial
	goto_if_eq VAR_RESULT, QUICK_MENU_REPEL, EventScript_QuickMenu_Repel
	releaseall
	end

EventScript_QuickMenu_Candy:
	callnative QuickMenu_UseInfiniteCandy
	releaseall
	end

EventScript_QuickMenu_Vial:
	special HealPlayerParty
	playfanfare MUS_HEAL
	message QuickMenu_Text_Healed
	waitmessage
	waitfanfare
	closemessage
	releaseall
	end

EventScript_QuickMenu_Repel:
	goto_if_set FLAG_INFINITE_REPEL, EventScript_QuickMenu_SwitchRepelOff
	setflag FLAG_INFINITE_REPEL
	playse SE_REPEL
	msgbox QuickMenu_Text_SwitchedOn, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

EventScript_QuickMenu_SwitchRepelOff:
	clearflag FLAG_INFINITE_REPEL
	playse SE_PC_OFF
	msgbox QuickMenu_Text_SwitchedOff, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

QuickMenu_Text_Candy:
	.string "Infinite Candy$"

QuickMenu_Text_Vial:
	.string "Poké Vial$"

QuickMenu_Text_RepelOn:
	.string "Repel: On$"

QuickMenu_Text_RepelOff:
	.string "Repel: Off$"

QuickMenu_Text_Healed:
	.string "Your POKéMON were fully healed!$"

QuickMenu_Text_SwitchedOn:
	.string "The Infinite Repel was switched on.$"

QuickMenu_Text_SwitchedOff:
	.string "The Infinite Repel was switched off.$"
