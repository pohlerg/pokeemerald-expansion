@ Talking to the Pokémon next to a boss
BossAce_EventScript::
	lock
	faceplayer
	callnative BossAce_CryAndBufferName
	msgbox BossAce_Text_WatchingYou, MSGBOX_DEFAULT
	waitmoncry
	release
	end

BossAce_Text_WatchingYou:
	.string "{STR_VAR_1} won't take its eyes off\n"
	.string "you…$"
