#include "global.h"
#include "field_weather.h"
#include "test/battle.h"
#include "constants/weather.h"

SINGLE_BATTLE_TEST("Baseline rules: Weather from moves and Abilities never runs out")
{
    bool32 useMove;
    PARAMETRIZE { useMove = TRUE; }
    PARAMETRIZE { useMove = FALSE; }
    GIVEN {
        WITH_CONFIG(B_PERMANENT_WEATHER, TRUE);
        PLAYER(SPECIES_POLITOED) { Ability(useMove ? ABILITY_DAMP : ABILITY_DRIZZLE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        if (useMove)
            TURN { MOVE(player, MOVE_RAIN_DANCE); }
        TURN {}
        TURN {}
        TURN {}
        TURN {}
        TURN {}
        TURN {}
        TURN {}
        TURN {}
    } SCENE {
        NOT MESSAGE("The rain stopped.");
    } THEN {
        EXPECT(gBattleWeather & B_WEATHER_RAIN);
    }
}

SINGLE_BATTLE_TEST("Baseline rules: Permanent weather can still be replaced")
{
    GIVEN {
        WITH_CONFIG(B_PERMANENT_WEATHER, TRUE);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_RAIN_DANCE); }
        TURN { MOVE(opponent, MOVE_SUNNY_DAY); }
    } THEN {
        EXPECT(gBattleWeather & B_WEATHER_SUN);
        EXPECT(!(gBattleWeather & B_WEATHER_RAIN));
    }
}

SINGLE_BATTLE_TEST("Baseline rules: The Mauville thunderstorm keeps rain and Electric Terrain for the whole battle")
{
    gWeatherPtr->currWeather = WEATHER_RAIN_THUNDERSTORM;
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SUNNY_DAY); }
        TURN {}
        TURN {}
        TURN {}
        TURN {}
        TURN {}
        TURN {}
        TURN {}
        TURN {}
    } THEN {
        gWeatherPtr->currWeather = WEATHER_NONE;
        EXPECT(gBattleWeather & B_WEATHER_RAIN);
        EXPECT(gFieldTimers.terrain == B_TERRAIN_ELECTRIC);
    }
}

SINGLE_BATTLE_TEST("Baseline rules: The sandstorm in Roxanne's gym lasts for the whole battle")
{
    gWeatherPtr->currWeather = WEATHER_SANDSTORM;
    GIVEN {
        PLAYER(SPECIES_NOSEPASS);
        OPPONENT(SPECIES_NOSEPASS);
    } WHEN {
        TURN { MOVE(player, MOVE_RAIN_DANCE); }
        TURN {}
        TURN {}
        TURN {}
        TURN {}
        TURN {}
        TURN {}
        TURN {}
        TURN {}
    } THEN {
        gWeatherPtr->currWeather = WEATHER_NONE;
        EXPECT(gBattleWeather & B_WEATHER_SANDSTORM);
    }
}
