#include "gt2_config.h"
#include "gt2_race_config.h"
#include "arcade/arcade_hooks.h"
#include "arcade/arcade_course_spec.h"
#include "race/race_game_state.h"
#include "../arcade_internal.h"

/* The game changes the first byte of two of the display names at startup. */
static unsigned char sArcadeCourseIdSpeed[] = "speed";
static unsigned char sArcadeCourseNameSSpeed[] = "s_speed";
static unsigned char sArcadeCourseNameMini[] = "mini";
static unsigned char sArcadeCourseNameTestline[] = "testline";
static unsigned char sArcadeCourseNameSprint2[] = "sprint2";
static unsigned char sArcadeCourseNameTahitiT[] = "tahiti_t";
static unsigned char sArcadeCourseNameParma[] = "parma";
static unsigned char sArcadeCourseNameShortway[] = "shortway";
static unsigned char sArcadeCourseNameGrindel[] = "grindel";
static unsigned char sArcadeCourseNameShort[] = "short";
static unsigned char sArcadeCourseNameRomaShort[] = "roma_short";
static unsigned char sArcadeCourseNameMountain[] = "mountain";
static unsigned char sArcadeCourseNameTestIn2[] = "test_in2";
static unsigned char sArcadeCourseNameNewParmaS[] = "new_parmaS";
static unsigned char sArcadeCourseNameAutumn[] = "autumn";
static unsigned char sArcadeCourseNameCart[] = "cart";
static unsigned char sArcadeCourseIdCircuit[] = "circuit";
static unsigned char sArcadeCourseIdLaguna[] = "laguna";
static unsigned char sArcadeCourseIdSeattleShort[] = "seatt_s";
static unsigned char sArcadeCourseIdHighway[] = "highway";
static unsigned char sArcadeCourseIdRoma[] = "roma";
static unsigned char sArcadeCourseIdRomaNight[] = "roma_night";
static unsigned char sArcadeCourseIdSeattle[] = "seattle";
static unsigned char sArcadeCourseIdMiniReverse[] = "rev_mini";
static unsigned char sArcadeCourseIdTestlineReverse[] = "rev_testline";
static unsigned char sArcadeCourseIdSprint2Reverse[] = "rev_sprint2";
static unsigned char sArcadeCourseIdTahitiTReverse[] = "tahiti_t_rev";
static unsigned char sArcadeCourseIdParmaReverse[] = "parma_rev";
static unsigned char sArcadeCourseIdShortwayReverse[] = "Rshortway";
static unsigned char sArcadeCourseIdReverse[] = "reverse";
static unsigned char sArcadeCourseIdShortReverse[] = "rev_short";
static unsigned char sArcadeCourseIdRomaShortReverse[] = "rev_roma_short";
static unsigned char sArcadeCourseIdMountainReverse[] = "rev_mountain";
static unsigned char sArcadeCourseIdTestIn2Reverse[] = "rev_test_in2";
static unsigned char sArcadeCourseIdNewParmaSReverse[] = "new_parmaS_rev";
static unsigned char sArcadeCourseIdAutumnReverse[] = "rev_autumn";
static unsigned char sArcadeCourseIdCircuitReverse[] = "rev_circuit";
static unsigned char sArcadeCourseIdSeattleShortReverse[] = "seatt_s_r";
static unsigned char sArcadeCourseIdHighwayReverse[] = "Rhighway";
static unsigned char sArcadeCourseIdRomaReverse[] = "rev_roma";
static unsigned char sArcadeCourseIdRomaNightReverse[] = "rev_roma_night";
static unsigned char sArcadeCourseIdSeattleReverse[] = "seattle_r";
static unsigned char sArcadeCourseIdTahitiDNew[] = "tahiti_d_new";
static unsigned char sArcadeCourseIdNoNameDirt[] = "no_name_dirt";
static unsigned char sArcadeCourseIdNnDirt2[] = "nn_dirt_2";
static unsigned char sArcadeCourseIdNnDirt3[] = "nn_dirt_3";
static unsigned char sArcadeCourseIdPikes[] = "pikes";
static unsigned char sArcadeCourseIdTahitiTest7[] = "tahiti_test7";
static unsigned char sArcadeCourseIdTahitiDNewReverse[] = "tahiti_d_new_rev";
static unsigned char sArcadeCourseIdNoNameDirtReverse[] = "no_name_dirt_rev";
static unsigned char sArcadeCourseIdPikesReverse[] = "pikes_rev";
static unsigned char sArcadeCourseIdSpeed2P[] = "speed2p";
static unsigned char sArcadeCourseIdTestline2P[] = "2p_testline";
static unsigned char sArcadeCourseIdMini2P[] = "2p_mini";
static unsigned char sArcadeCourse2pSprint2[] = "2p_sprint2";
static unsigned char sArcadeCourse2pTahitiT[] = "tahiti_t_2p";
static unsigned char sArcadeCourse2pParma[] = "parma_2p";
static unsigned char sArcadeCourse2pShortway[] = "2p_shortway";
static unsigned char sArcadeCourse2pGtest[] = "Gtest";
static unsigned char sArcadeCourse2pShort[] = "2p_short";
static unsigned char sArcadeCourse2pRomaShort[] = "2p_roma_short";
static unsigned char sArcadeCourse2pMountain[] = "2p_mountain";
static unsigned char sArcadeCourse2pTestIn2[] = "2p_test_in2";
static unsigned char sArcadeCourse2pNewParmaS[] = "new_parmaS_2p";
static unsigned char sArcadeCourse2pAutumn[] = "2p_autumn";
static unsigned char sArcadeCourse2pCircuit[] = "2p_circuit";
static unsigned char sArcadeCourse2pLaguna[] = "laguna2p";
static unsigned char sArcadeCourse2pSeattS[] = "2p_seatt_s";
static unsigned char sArcadeCourse2pHighway[] = "2p_highway";
static unsigned char sArcadeCourse2pRoma[] = "2p_roma";
static unsigned char sArcadeCourse2pRomaNight[] = "2p_roma_night";
static unsigned char sArcadeCourse2pSeattle[] = "2p_seattle";
static unsigned char sArcadeCourse2pTahitiDNew[] = "tahiti_d_new_2p";
static unsigned char sArcadeCourseIdNoNameDirt2P[] = "no_name_dirt_2p";
static unsigned char sArcadeCourseIdNnDirt2_2P[] = "nn_dirt_2_2p";
static unsigned char sArcadeCourseIdNnDirt3_2P[] = "nn_dirt_3_2p";
static unsigned char sArcadeCourseIdPikes2P[] = "pikes_2p";
static unsigned char sArcadeCourseIdPikes2PReverse[] = "pikes_2p_rev";
static char sArcadeCourseNameTestCourse[] = "Test Course";
static char sArcadeCourseNameSuperSpeedway[] = "Super Speedway";
static char sArcadeCourseNameAutumnRingMini[] = "Autumn Ring Mini";
static char sArcadeCourseNameHighSpeedRing[] = "High Speed Ring";
static char sArcadeCourseNameRedRockValleySpeedway[] = "Red Rock Valley Speedway";
static char sArcadeCourseNameTahitiRoad[] = "Tahiti Road";
static char sArcadeCourseNameMidfieldRaceway[] = "Midfield Raceway";
static char sArcadeCourseNameClubmanStageRoute5[] = "Clubman Stage Route 5";
static char sArcadeCourseNameGrindelwald[] = "Grindelwald";
static char sArcadeCourseNameGrandValleyEastSection[] = "Grand Valley East Section";
static char sArcadeCourseNameRomeShortCourse[] = "Rome Short Course";
static char sArcadeCourseNameTrialMountainCircuit[] = "Trial Mountain Circuit";
static char sArcadeCourseNameDeepForestRaceway[] = "Deep Forest Raceway";
static char sArcadeCourseNameApricotHillSpeedway[] = "Apricot Hill Speedway";
static char course_name_autumn_ring[] = "Autumn Ring";
static char course_name_grand_valley_speedway[] = "Grand Valley Speedway";
static char course_name_laguna_seca_raceway[] = "Laguna Seca Raceway";
static char course_name_seattle_short_course[] = "Seattle Short Course";
static char course_name_special_stage_route_5[] = "Special Stage Route 5";
static char course_name_rome_circuit[] = "Rome Circuit";
static char course_name_rome_night[] = "Rome-Night";
static char course_name_seattle_circuit[] = "Seattle Circuit";
static char course_name_motor_sports_land[] = "Motor Sports Land";
static char course_name_tahiti_dirt_route_3[] = "Tahiti Dirt Route 3";
static char course_name_tahiti_dirt_route_3_marked[] = " Tahiti Dirt Route 3";
static char course_name_tahiti_maze[] = "Tahiti Maze";
static char course_name_smokey_mountain_north[] = "Smokey Mountain North";
static char course_name_smokey_mountain_north_marked[] = " Smokey Mountain North";
static char course_name_smokey_mountain_south[] = "Smokey Mountain South";
static char course_name_green_forest_roadway[] = "Green Forest Roadway";
static char course_name_pikes_peak_hill_climb[] = "Pikes Peak Hill Climb";
static char course_name_pikes_peak_downhill[] = "Pikes Peak Downhill";

static struct CourseSpec course_specs[] = {
    { { 5242, 0, 1422, 27 } },
    { { 2406, 0, 600, 6 } },
    { { 1255, 171, 250, 25 } },
    { { 3100, 0, 752, 17 } },
    { { 4100, 268, 991, 10 } },
    { { 3347, 220, 423, 11 } },
    { { 3550, 559, 927, 8 } },
    { { 2466, 102, 684, 24 } },
    { { 3462, 749, 479, 26 } },
    { { 3025, 174, 820, 22 } },
    { { 2443, 100, 508, 1 } },
    { { 3979, 496, 401, 19 } },
    { { 3580, 450, 779, 20 } },
    { { 3864, 247, 786, 9 } },
    { { 2950, 269, 425, 18 } },
    { { 4960, 215, 820, 21 } },
    { { 3602, 632, 265, 7 } },
    { { 2179, 209, 685, 4 } },
    { { 3776, 199, 1001, 23 } },
    { { 4000, 182, 508, 0 } },
    { { 4271, 181, 516, 2 } },
    { { 3779, 459, 685, 3 } },
    { { 888, 135, 135, 28 } },
    { { 3682, 630, 263, 12 } },
    { { 3600, 534, 252, 16 } },
    { { 3580, 603, 289, 13 } },
    { { 3260, 647, 223, 14 } },
    { { 3698, 586, 223, 15 } },
    { { 4181, 3932, 260, 5 } },
};

struct ArcadeEntry gArcadeEntryTable0[] = {
    { sArcadeCourseNameTahitiT, sArcadeCourseNameTahitiRoad, &course_specs[5], 0, 0, -1, 10, 0 },
    { sArcadeCourseNameParma, sArcadeCourseNameMidfieldRaceway, &course_specs[6], 0, 0, -1, 7, 0 },
    { sArcadeCourseNameTestline, sArcadeCourseNameHighSpeedRing, &course_specs[3], 0, 0, -1, 11, 0 },
    { sArcadeCourseNameSSpeed, sArcadeCourseNameSuperSpeedway, &course_specs[1], 0, 0, 5, 5, 0 },
    { sArcadeCourseIdSeattleShort, course_name_seattle_short_course, &course_specs[17], 0, 0, 5, 4, 0 },
    { sArcadeCourseNameRomaShort, sArcadeCourseNameRomeShortCourse, &course_specs[10], 0, 0, 5, 1, 0 },
    { sArcadeCourseNameSprint2, sArcadeCourseNameRedRockValleySpeedway, &course_specs[4], 0, 0, 4, 9, 0 },
    { sArcadeCourseIdSeattle, course_name_seattle_circuit, &course_specs[21], 0, 0, 4, 3, 0 },
    { sArcadeCourseIdRoma, course_name_rome_circuit, &course_specs[19], 0, 0, 4, 0, 0 },
    { sArcadeCourseNameGrindel, sArcadeCourseNameGrindelwald, &course_specs[8], 0, 0, 3, 19, 0 },
    { sArcadeCourseIdLaguna, course_name_laguna_seca_raceway, &course_specs[16], 0, 0, 3, 6, 0 },
    { sArcadeCourseNameNewParmaS, sArcadeCourseNameApricotHillSpeedway, &course_specs[13], 0, 0, 3, 8, 0 },
    { sArcadeCourseNameMountain, sArcadeCourseNameTrialMountainCircuit, &course_specs[11], 0, 0, 2, 13, 0 },
    { sArcadeCourseNameShortway, sArcadeCourseNameClubmanStageRoute5, &course_specs[7], 0, 0, 2, 18, 0 },
    { sArcadeCourseNameShort, sArcadeCourseNameGrandValleyEastSection, &course_specs[9], 0, 0, 2, 16, 0 },
    { sArcadeCourseIdCircuit, course_name_grand_valley_speedway, &course_specs[15], 0, 0, 1, 15, 0 },
    { sArcadeCourseIdHighway, course_name_special_stage_route_5, &course_specs[18], 0, 0, 1, 17, 0 },
    { sArcadeCourseNameAutumn, course_name_autumn_ring, &course_specs[14], 0, 0, 1, 12, 0 },
    { sArcadeCourseIdSpeed, sArcadeCourseNameTestCourse, &course_specs[0], 0, 0, 0, 20, 0 },
    { sArcadeCourseNameTestIn2, sArcadeCourseNameDeepForestRaceway, &course_specs[12], 0, 0, 0, 14, 0 },
    { sArcadeCourseIdRomaNight, course_name_rome_night, &course_specs[20], 0, 0, 0, 2, 0 },
    { 0 }
};

struct ArcadeEntry gArcadeEntryTable1[] = {
    { sArcadeCourseIdTahitiTReverse, sArcadeCourseNameTahitiRoad, &course_specs[5], 16, 0, -1, 10, 0 },
    { sArcadeCourseIdParmaReverse, sArcadeCourseNameMidfieldRaceway, &course_specs[6], 16, 0, -1, 7, 0 },
    { sArcadeCourseIdTestlineReverse, sArcadeCourseNameHighSpeedRing, &course_specs[3], 16, 0, -1, 11, 0 },
    { sArcadeCourseNameSSpeed, sArcadeCourseNameSuperSpeedway, &course_specs[1], 0, 0, 5, 5, 0 },
    { sArcadeCourseIdSeattleShortReverse, course_name_seattle_short_course, &course_specs[17], 16, 0, 5, 4, 0 },
    { sArcadeCourseIdRomaShortReverse, sArcadeCourseNameRomeShortCourse, &course_specs[10], 16, 0, 5, 1, 0 },
    { sArcadeCourseIdSprint2Reverse, sArcadeCourseNameRedRockValleySpeedway, &course_specs[4], 16, 0, 4, 9, 0 },
    { sArcadeCourseIdSeattleReverse, course_name_seattle_circuit, &course_specs[21], 16, 0, 4, 3, 0 },
    { sArcadeCourseIdRomaReverse, course_name_rome_circuit, &course_specs[19], 16, 0, 4, 0, 0 },
    { sArcadeCourseIdReverse, sArcadeCourseNameGrindelwald, &course_specs[8], 16, 0, 3, 19, 0 },
    { sArcadeCourseIdLaguna, course_name_laguna_seca_raceway, &course_specs[16], 0, 0, 3, 6, 0 },
    { sArcadeCourseIdNewParmaSReverse, sArcadeCourseNameApricotHillSpeedway, &course_specs[13], 16, 0, 3, 8, 0 },
    { sArcadeCourseIdMountainReverse, sArcadeCourseNameTrialMountainCircuit, &course_specs[11], 16, 0, 2, 13, 0 },
    { sArcadeCourseIdShortwayReverse, sArcadeCourseNameClubmanStageRoute5, &course_specs[7], 16, 0, 2, 18, 0 },
    { sArcadeCourseIdShortReverse, sArcadeCourseNameGrandValleyEastSection, &course_specs[9], 16, 0, 2, 16, 0 },
    { sArcadeCourseIdCircuitReverse, course_name_grand_valley_speedway, &course_specs[15], 16, 0, 1, 15, 0 },
    { sArcadeCourseIdHighwayReverse, course_name_special_stage_route_5, &course_specs[18], 16, 0, 1, 17, 0 },
    { sArcadeCourseIdAutumnReverse, course_name_autumn_ring, &course_specs[14], 16, 0, 1, 12, 0 },
    { sArcadeCourseIdSpeed, sArcadeCourseNameTestCourse, &course_specs[0], 0, 0, 0, 20, 0 },
    { sArcadeCourseIdTestIn2Reverse, sArcadeCourseNameDeepForestRaceway, &course_specs[12], 16, 0, 0, 14, 0 },
    { sArcadeCourseIdRomaNightReverse, course_name_rome_night, &course_specs[20], 16, 0, 0, 2, 0 },
    { 0 }
};

struct ArcadeEntry gArcadeEntryTable2[] = {
    { sArcadeCourseNameTahitiT, sArcadeCourseNameTahitiRoad, &course_specs[5], 0, 0, -1, 10, 0 },
    { sArcadeCourseNameParma, sArcadeCourseNameMidfieldRaceway, &course_specs[6], 0, 0, -1, 7, 0 },
    { sArcadeCourseNameTestline, sArcadeCourseNameHighSpeedRing, &course_specs[3], 0, 0, -1, 11, 0 },
    { sArcadeCourseNameSSpeed, sArcadeCourseNameSuperSpeedway, &course_specs[1], 0, 0, 5, 5, 0 },
    { sArcadeCourseIdSeattleShort, course_name_seattle_short_course, &course_specs[17], 0, 0, 5, 4, 0 },
    { sArcadeCourseNameRomaShort, sArcadeCourseNameRomeShortCourse, &course_specs[10], 0, 0, 5, 1, 0 },
    { sArcadeCourseNameSprint2, sArcadeCourseNameRedRockValleySpeedway, &course_specs[4], 0, 0, 4, 9, 0 },
    { sArcadeCourseIdSeattle, course_name_seattle_circuit, &course_specs[21], 0, 0, 4, 3, 0 },
    { sArcadeCourseIdRoma, course_name_rome_circuit, &course_specs[19], 0, 0, 4, 0, 0 },
    { sArcadeCourseNameGrindel, sArcadeCourseNameGrindelwald, &course_specs[8], 0, 0, 3, 19, 0 },
    { sArcadeCourseIdLaguna, course_name_laguna_seca_raceway, &course_specs[16], 0, 0, 3, 6, 0 },
    { sArcadeCourseNameNewParmaS, sArcadeCourseNameApricotHillSpeedway, &course_specs[13], 0, 0, 3, 8, 0 },
    { sArcadeCourseNameCart, course_name_motor_sports_land, &course_specs[22], 0, 0, 3, -1, 0 },
    { sArcadeCourseNameMountain, sArcadeCourseNameTrialMountainCircuit, &course_specs[11], 0, 0, 2, 13, 0 },
    { sArcadeCourseNameShortway, sArcadeCourseNameClubmanStageRoute5, &course_specs[7], 0, 0, 2, 18, 0 },
    { sArcadeCourseNameShort, sArcadeCourseNameGrandValleyEastSection, &course_specs[9], 0, 0, 2, 16, 0 },
    { sArcadeCourseIdCircuit, course_name_grand_valley_speedway, &course_specs[15], 0, 0, 1, 15, 0 },
    { sArcadeCourseIdHighway, course_name_special_stage_route_5, &course_specs[18], 0, 0, 1, 17, 0 },
    { sArcadeCourseNameAutumn, course_name_autumn_ring, &course_specs[14], 0, 0, 1, 12, 0 },
    { sArcadeCourseIdSpeed, sArcadeCourseNameTestCourse, &course_specs[0], 0, 0, 0, 20, 0 },
    { sArcadeCourseNameTestIn2, sArcadeCourseNameDeepForestRaceway, &course_specs[12], 0, 0, 0, 14, 0 },
    { sArcadeCourseIdRomaNight, course_name_rome_night, &course_specs[20], 0, 0, 0, 2, 0 },
    { sArcadeCourseNameMini, sArcadeCourseNameAutumnRingMini, &course_specs[2], 0, 0, 0, -1, 0 },
    { 0 }
};

struct ArcadeEntry gArcadeEntryTable3[] = {
    { sArcadeCourseIdTahitiTReverse, sArcadeCourseNameTahitiRoad, &course_specs[5], 16, 0, -1, 10, 0 },
    { sArcadeCourseIdParmaReverse, sArcadeCourseNameMidfieldRaceway, &course_specs[6], 16, 0, -1, 7, 0 },
    { sArcadeCourseIdTestlineReverse, sArcadeCourseNameHighSpeedRing, &course_specs[3], 16, 0, -1, 11, 0 },
    { sArcadeCourseNameSSpeed, sArcadeCourseNameSuperSpeedway, &course_specs[1], 0, 0, 5, 5, 0 },
    { sArcadeCourseIdSeattleShortReverse, course_name_seattle_short_course, &course_specs[17], 16, 0, 5, 4, 0 },
    { sArcadeCourseIdRomaShortReverse, sArcadeCourseNameRomeShortCourse, &course_specs[10], 16, 0, 5, 1, 0 },
    { sArcadeCourseIdSprint2Reverse, sArcadeCourseNameRedRockValleySpeedway, &course_specs[4], 16, 0, 4, 9, 0 },
    { sArcadeCourseIdSeattleReverse, course_name_seattle_circuit, &course_specs[21], 16, 0, 4, 3, 0 },
    { sArcadeCourseIdRomaReverse, course_name_rome_circuit, &course_specs[19], 16, 0, 4, 0, 0 },
    { sArcadeCourseIdReverse, sArcadeCourseNameGrindelwald, &course_specs[8], 16, 0, 3, 19, 0 },
    { sArcadeCourseIdLaguna, course_name_laguna_seca_raceway, &course_specs[16], 0, 0, 3, 6, 0 },
    { sArcadeCourseIdNewParmaSReverse, sArcadeCourseNameApricotHillSpeedway, &course_specs[13], 16, 0, 3, 8, 0 },
    { sArcadeCourseNameCart, course_name_motor_sports_land, &course_specs[22], 0, 0, 3, -1, 0 },
    { sArcadeCourseIdMountainReverse, sArcadeCourseNameTrialMountainCircuit, &course_specs[11], 16, 0, 2, 13, 0 },
    { sArcadeCourseIdShortwayReverse, sArcadeCourseNameClubmanStageRoute5, &course_specs[7], 16, 0, 2, 18, 0 },
    { sArcadeCourseIdShortReverse, sArcadeCourseNameGrandValleyEastSection, &course_specs[9], 16, 0, 2, 16, 0 },
    { sArcadeCourseIdCircuitReverse, course_name_grand_valley_speedway, &course_specs[15], 16, 0, 1, 15, 0 },
    { sArcadeCourseIdHighwayReverse, course_name_special_stage_route_5, &course_specs[18], 16, 0, 1, 17, 0 },
    { sArcadeCourseIdAutumnReverse, course_name_autumn_ring, &course_specs[14], 16, 0, 1, 12, 0 },
    { sArcadeCourseIdSpeed, sArcadeCourseNameTestCourse, &course_specs[0], 0, 0, 0, 20, 0 },
    { sArcadeCourseIdTestIn2Reverse, sArcadeCourseNameDeepForestRaceway, &course_specs[12], 16, 0, 0, 14, 0 },
    { sArcadeCourseIdRomaNightReverse, course_name_rome_night, &course_specs[20], 16, 0, 0, 2, 0 },
    { sArcadeCourseIdMiniReverse, sArcadeCourseNameAutumnRingMini, &course_specs[2], 16, 0, 0, -1, 0 },
    { 0 }
};

struct ArcadeEntry gArcadeEntryTable4[] = {
    { sArcadeCourseIdTahitiDNew, course_name_tahiti_dirt_route_3, &course_specs[23], 0, 0, -1, -1, 0 },
    { sArcadeCourseIdNnDirt2, course_name_smokey_mountain_south, &course_specs[26], 0, 0, 5, -1, 0 },
    { sArcadeCourseIdNnDirt3, course_name_green_forest_roadway, &course_specs[27], 0, 0, 4, -1, 0 },
    { sArcadeCourseIdNoNameDirt, course_name_smokey_mountain_north, &course_specs[25], 0, 0, 3, -1, 0 },
    { sArcadeCourseIdTahitiTest7, course_name_tahiti_maze, &course_specs[24], 0, 0, 2, -1, 0 },
    { sArcadeCourseIdPikes, course_name_pikes_peak_hill_climb, &course_specs[28], 0, 0, 1, -1, 0 },
    { sArcadeCourseIdTahitiDNewReverse, course_name_tahiti_dirt_route_3_marked, &course_specs[23], 0, 0, 0, -1, 0 },
    { sArcadeCourseIdNoNameDirtReverse, course_name_smokey_mountain_north_marked, &course_specs[25], 0, 0, 0, -1, 0 },
    { sArcadeCourseIdPikesReverse, course_name_pikes_peak_downhill, &course_specs[28], 0, 0, 0, -1, 0 },
    { 0 }
};

struct ArcadeEntry gArcadeEntryTable5[] = {
    { sArcadeCourse2pTahitiT, sArcadeCourseNameTahitiRoad, &course_specs[5], 8, 0, -1, -1, 0 },
    { sArcadeCourse2pParma, sArcadeCourseNameMidfieldRaceway, &course_specs[6], 8, 0, -1, -1, 0 },
    { sArcadeCourseIdTestline2P, sArcadeCourseNameHighSpeedRing, &course_specs[3], 8, 0, -1, -1, 0 },
    { sArcadeCourseIdSpeed2P, sArcadeCourseNameSuperSpeedway, &course_specs[1], 8, 0, 5, -1, 0 },
    { sArcadeCourse2pSeattS, course_name_seattle_short_course, &course_specs[17], 8, 0, 5, -1, 0 },
    { sArcadeCourse2pRomaShort, sArcadeCourseNameRomeShortCourse, &course_specs[10], 8, 0, 5, -1, 0 },
    { sArcadeCourse2pSprint2, sArcadeCourseNameRedRockValleySpeedway, &course_specs[4], 8, 0, 4, -1, 0 },
    { sArcadeCourse2pSeattle, course_name_seattle_circuit, &course_specs[21], 8, 0, 4, -1, 0 },
    { sArcadeCourse2pRoma, course_name_rome_circuit, &course_specs[19], 8, 0, 4, -1, 0 },
    { sArcadeCourse2pGtest, sArcadeCourseNameGrindelwald, &course_specs[8], 8, 0, 3, -1, 0 },
    { sArcadeCourse2pLaguna, course_name_laguna_seca_raceway, &course_specs[16], 8, 0, 3, -1, 0 },
    { sArcadeCourse2pNewParmaS, sArcadeCourseNameApricotHillSpeedway, &course_specs[13], 8, 0, 3, -1, 0 },
    { sArcadeCourse2pMountain, sArcadeCourseNameTrialMountainCircuit, &course_specs[11], 8, 0, 2, -1, 0 },
    { sArcadeCourse2pShortway, sArcadeCourseNameClubmanStageRoute5, &course_specs[7], 8, 0, 2, -1, 0 },
    { sArcadeCourse2pShort, sArcadeCourseNameGrandValleyEastSection, &course_specs[9], 8, 0, 2, -1, 0 },
    { sArcadeCourse2pCircuit, course_name_grand_valley_speedway, &course_specs[15], 8, 0, 1, -1, 0 },
    { sArcadeCourse2pHighway, course_name_special_stage_route_5, &course_specs[18], 8, 0, 1, -1, 0 },
    { sArcadeCourse2pAutumn, course_name_autumn_ring, &course_specs[14], 8, 0, 1, -1, 0 },
    { sArcadeCourse2pTestIn2, sArcadeCourseNameDeepForestRaceway, &course_specs[12], 8, 0, 0, -1, 0 },
    { sArcadeCourse2pRomaNight, course_name_rome_night, &course_specs[20], 8, 0, 0, -1, 0 },
    { sArcadeCourseIdMini2P, sArcadeCourseNameAutumnRingMini, &course_specs[2], 8, 0, 0, -1, 0 },
    { 0 }
};

struct ArcadeEntry gArcadeEntryTable6[] = {
    { sArcadeCourse2pTahitiDNew, course_name_tahiti_dirt_route_3, &course_specs[23], 8, 0, -1, -1, 0 },
    { sArcadeCourseIdNnDirt2_2P, course_name_smokey_mountain_south, &course_specs[26], 8, 0, 5, -1, 0 },
    { sArcadeCourseIdNnDirt3_2P, course_name_green_forest_roadway, &course_specs[27], 8, 0, 4, -1, 0 },
    { sArcadeCourseIdNoNameDirt2P, course_name_smokey_mountain_north, &course_specs[25], 8, 0, 3, -1, 0 },
    { sArcadeCourseIdPikes2P, course_name_pikes_peak_hill_climb, &course_specs[28], 8, 0, 1, -1, 0 },
    { sArcadeCourseIdPikes2PReverse, course_name_pikes_peak_downhill, &course_specs[28], 8, 0, 0, -1, 0 },
    { 0 }
};

struct ArcadeCourseRecord gArcadeCourseRecords[] = {
    { sArcadeCourseNameTahitiRoad, 1, 1, -1, 10 },
    { sArcadeCourseNameMidfieldRaceway, 1, 1, -1, 7 },
    { sArcadeCourseNameHighSpeedRing, 1, 1, -1, 11 },
    { course_name_tahiti_dirt_route_3, 256, 0, -1, -1 },
    { sArcadeCourseNameSuperSpeedway, 0, 1, 5, 5 },
    { course_name_seattle_short_course, 1, 1, 5, 4 },
    { sArcadeCourseNameRomeShortCourse, 1, 1, 5, 1 },
    { course_name_smokey_mountain_south, 256, 0, 5, -1 },
    { sArcadeCourseNameRedRockValleySpeedway, 1, 1, 4, 9 },
    { course_name_seattle_circuit, 1, 1, 4, 3 },
    { course_name_rome_circuit, 1, 1, 4, 0 },
    { course_name_green_forest_roadway, 256, 0, 4, -1 },
    { sArcadeCourseNameGrindelwald, 1, 1, 3, 19 },
    { course_name_laguna_seca_raceway, 0, 1, 3, 6 },
    { sArcadeCourseNameApricotHillSpeedway, 1, 1, 3, 8 },
    { course_name_motor_sports_land, 0, 0, 3, -1 },
    { course_name_smokey_mountain_north, 256, 0, 3, -1 },
    { sArcadeCourseNameTrialMountainCircuit, 1, 1, 2, 13 },
    { sArcadeCourseNameClubmanStageRoute5, 1, 1, 2, 18 },
    { sArcadeCourseNameGrandValleyEastSection, 1, 1, 2, 16 },
    { course_name_tahiti_maze, 256, 0, 2, -1 },
    { course_name_grand_valley_speedway, 1, 1, 1, 15 },
    { course_name_special_stage_route_5, 1, 1, 1, 17 },
    { course_name_autumn_ring, 1, 1, 1, 12 },
    { course_name_pikes_peak_hill_climb, 256, 0, 1, -1 },
    { sArcadeCourseNameTestCourse, 0, 1, 0, 20 },
    { sArcadeCourseNameDeepForestRaceway, 1, 1, 0, 14 },
    { course_name_rome_night, 1, 1, 0, 2 },
    { sArcadeCourseNameAutumnRingMini, 1, 0, 0, -1 },
    { course_name_tahiti_dirt_route_3_marked, 256, 0, 0, -1 },
    { course_name_smokey_mountain_north_marked, 256, 0, 0, -1 },
    { course_name_pikes_peak_downhill, 256, 0, 0, -1 },
    { 0 }
};

const char arcade_dirt_class[] = "dirt";
static const char arcade_car_code_ldvan[] = "ldvan";
static const char arcade_car_code_dvpgn[] = "dvpgn";
static const char arcade_car_code_bjkrn[] = "bjkrn";
static const char arcade_car_code_bistn[] = "bistn";
static const char arcade_car_code_frcsn[] = "frcsn";
static const char arcade_car_code_buc9n[] = "buc9n";
static const char arcade_car_code_usccr[] = "usccr";
static const char arcade_car_code_vst6n[] = "vst6n";
static const char arcade_car_code_uv12n[] = "uv12n";
static const char arcade_car_code_fv4gn[] = "fv4gn";
static const char arcade_car_code_ccrcn[] = "ccrcn";
static const char arcade_car_code_ufc9n[] = "ufc9n";
static const char arcade_car_code_io19n[] = "io19n";
static const char arcade_car_code_a28sn[] = "a28sn";
static const char arcade_car_code_m2g6n[] = "m2g6n";
static const char arcade_car_code_n24vn[] = "n24vn";
static const char arcade_car_code_s2lgn[] = "s2lgn";
static const char arcade_car_code_k2zzn[] = "k2zzn";
static const char arcade_car_code_ia54n[] = "ia54n";
static const char gArcadeCarCode_gattn[] = "gattn";
static const char gArcadeCarCode_gb28n[] = "gb28n";
static const char gArcadeCarCode_iictn[] = "iictn";
static const char gArcadeCarCode_h2s2n[] = "h2s2n";
static const char gArcadeCarCode_ilden[] = "ilden";
static const char gArcadeCarCode_gm32n[] = "gm32n";
static const char gArcadeCarCode_ulpsn[] = "ulpsn";
static const char gArcadeCarCode_t291n[] = "t291n";
static const char gArcadeCarCode_fcx8n[] = "fcx8n";
static const char gArcadeCarCode_q2mcn[] = "q2mcn";
static const char gArcadeCarCode_umcon[] = "umcon";
const char gArcadeCarCode_bmmgn[] = "bmmgn";
static const char gArcadeCarCode_gotin[] = "gotin";
static const char gArcadeCarCode_fp26n[] = "fp26n";
const char gArcadeCarCode_brmcn[] = "brmcn";
static const char gArcadeCarCode_x2a8n[] = "x2a8n";
static const char gArcadeCarCode_gv4gn[] = "gv4gn";
static const char gArcadeCarCode_t2cxr[] = "t2cxr";
static const char gArcadeCarCode_m2a5r[] = "m2a5r";
static const char gArcadeCarCodeS2irr[] = "s2irr";
static const char gArcadeCarCodeEffwr[] = "effwr";
static const char gArcadeCarCodeFp2Regional[] = GT2_ARCADE_FP2_CODE;
static const char gArcadeCarCodeT2rrr[] = "t2rrr";
static const char gArcadeCarCodeNplrr[] = "nplrr";
static const char gArcadeCarCodeA2brr[] = "a2brr";
static const char gArcadeCarCodeSirbr[] = "sirbr";
static const char gArcadeCarCodeFcsrr[] = "fcsrr";
static const char gArcadeCarCodeIldrr[] = "ildrr";
static const char gArcadeCarCodeGoiir[] = "goiir";
static const char gArcadeCarCodeFrmrr[] = "frmrr";
static const char gArcadeCarCodeT28rr[] = "t28rr";
static const char gArcadeCarCodeTcerr[] = "tcerr";
static const char gArcadeCarCodeMlror[] = "mlror";
static const char gArcadeCarCodeMlrnr[] = "mlrnr";
static const char gArcadeCarCodeM2w6r[] = "m2w6r";
static const char gArcadeCarCodeQ2xrr[] = "q2xrr";
static const char gArcadeCarCodeEfesr[] = "efesr";
static const char gArcadeCarCodeIlstr[] = "ilstr";
static const char gArcadeCarCodeFp3rr[] = "fp3rr";
static const char gArcadeCarCodeBrm1r[] = "brm1r";
static const char gArcadeCarCodeGv4rr[] = "gv4rr";

short gArcadeCarCountsByMode[8] = { 10, 8, 9, 9, 4, 4, 24, 0 };

const char *gArcadeCarCodes0[10] = {
    arcade_car_code_ldvan, arcade_car_code_dvpgn, arcade_car_code_bjkrn, arcade_car_code_bistn,
    arcade_car_code_frcsn, arcade_car_code_buc9n, arcade_car_code_usccr, arcade_car_code_vst6n,
    arcade_car_code_uv12n, arcade_car_code_fv4gn,
};
char gArcadeCarAvailability0[12] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };
char gArcadeCarAvailabilityIndices0[12] = { 4, 3, 8, 14, 11, 0, 20, 12, 18, 1 };
static short sArcadeCarIndices0[10] = { 26, 27, 28, 29, 30, 31, 32, 33, 34, 35 };
static short sArcadeCarAlternateIndices0[10] = { 1, 7, 11, 13, 24, 26, 27, 32, 34, 35 };
static char sArcadeCarRatings0[10][3] = {
    { 10, 8, 10 },
    { 10, 8, 10 },
    { 10, 8, 10 },
    { 10, 8, 10 },
    { 9, 10, 10 },
    { 10, 10, 10 },
    { 10, 8, 9 },
    { 10, 8, 10 },
    { 10, 8, 8 },
    { 10, 9, 9 },
};
static short sArcadeCarSpecs0[10][5] = {
    { 558, 6500, 760, 4000, 1990 },
    { 456, 5200, 677, 3700, 1531 },
    { 375, 6150, 536, 3600, 1640 },
    { 602, 6100, 802, 3450, 1438 },
    { 253, 7000, 306, 6000, 1250 },
    { 580, 0, 0, 0, 1380 },
    { 395, 6675, 471, 4000, 1043 },
    { 365, 7000, 442, 5250, 1060 },
    { 497, 6800, 588, 5200, 1636 },
    { 414, 6000, 531, 4500, 1150 },
};

const char *gArcadeCarCodes1[8] = {
    arcade_car_code_ccrcn, arcade_car_code_ufc9n, arcade_car_code_io19n, arcade_car_code_a28sn,
    arcade_car_code_m2g6n, arcade_car_code_n24vn, arcade_car_code_s2lgn, arcade_car_code_k2zzn,
};
static char gArcadeCarAvailability1[8] = { 1, 1, 1, 1, 1, 1, 1, 1 };
unsigned char gArcadeCarIndices1[16] = { 0, 0, 1, 0, 2, 0, 3, 0, 4, 0, 5, 0, 6, 0, 7, 0 };
static short sArcadeCarAlternateIndices1[8] = { 4, 9, 14, 15, 19, 20, 28, 30 };
static char sArcadeCarRatings1[8][3] = {
    { 10, 8, 8 },
    { 10, 8, 8 },
    { 9, 10, 10 },
    { 10, 10, 10 },
    { 9, 10, 10 },
    { 10, 10, 10 },
    { 10, 8, 8 },
    { 7, 9, 9 },
};
static short sArcadeCarSpecs1[8][5] = {
    { 335, 5800, 470, 4500, 1496 },
    { 324, 6000, 435, 4750, 1556 },
    { 193, 7000, 193, 4900, 670 },
    { 280, 6500, 320, 5000, 1280 },
    { 280, 6500, 380, 3000, 1360 },
    { 280, 6800, 400, 4400, 1560 },
    { 280, 6500, 345, 5000, 1410 },
    { 195, 7300, 200, 6400, 670 },
};

const char *gArcadeCarCodes2[9] = {
    arcade_car_code_ia54n, gArcadeCarCode_gattn, gArcadeCarCode_gb28n, gArcadeCarCode_iictn,
    gArcadeCarCode_h2s2n, gArcadeCarCode_ilden, gArcadeCarCode_gm32n, gArcadeCarCode_ulpsn,
    gArcadeCarCode_t291n,
};
static char gArcadeCarAvailability2[12] = { 1, 1, 1, 1, 1, 1, 1, 1, 1 };
unsigned char gArcadeCarIndices2[20] = { 8, 0, 9, 0, 10, 0, 11, 0, 12, 0, 13, 0, 14, 0, 15, 0, 16, 0 };
static short sArcadeCarAlternateIndices2[9] = { 0, 2, 3, 8, 10, 12, 16, 23, 31 };
static char sArcadeCarRatings2[9][3] = {
    { 8, 8, 7 },
    { 8, 9, 10 },
    { 9, 9, 8 },
    { 8, 7, 7 },
    { 7, 10, 10 },
    { 8, 7, 10 },
    { 8, 8, 7 },
    { 7, 9, 8 },
    { 7, 8, 8 },
};
static short sArcadeCarSpecs2[9][5] = {
    { 193, 6300, 226, 5000, 1320 },
    { 225, 5900, 286, -5500, 1395 },
    { 196, 5500, 286, 3500, 1460 },
    { 223, 5750, 316, 2500, 1310 },
    { 250, 8300, 222, 7500, 1240 },
    { 185, 5300, 310, 3500, 1315 },
    { 221, 5700, 314, 3000, 1495 },
    { 228, 0, 0, 0, 1225 },
    { 210, 7600, 220, 6400, 1340 },
};

const char *gArcadeCarCodes3[9] = {
    gArcadeCarCode_fcx8n, gArcadeCarCode_q2mcn, gArcadeCarCode_umcon, gArcadeCarCode_bmmgn,
    gArcadeCarCode_gotin, gArcadeCarCode_fp26n, gArcadeCarCode_brmcn, gArcadeCarCode_x2a8n,
    gArcadeCarCode_gv4gn,
};
static char gArcadeCarAvailability3[12] = { 1, 1, 1, 1, 1, 1, 1, 1, 1 };
unsigned char gArcadeCarIndices3[20] = { 17, 0, 18, 0, 19, 0, 20, 0, 21, 0, 22, 0, 23, 0, 24, 0, 25, 0 };
static short sArcadeCarAlternateIndices3[9] = { 5, 6, 9, 18, 21, 22, 25, 29, 36 };
static char sArcadeCarRatings3[9][3] = {
    { 6, 9, 8 },
    { 5, 9, 7 },
    { 7, 7, 8 },
    { 5, 10, 7 },
    { 6, 8, 6 },
    { 6, 8, 8 },
    { 5, 8, 7 },
    { 5, 9, 10 },
    { 6, 8, 8 },
};
static short sArcadeCarSpecs3[9][5] = {
    { 114, 5500, 158, 4250, 1115 },
    { 64, 6400, 109, 3600, 890 },
    { 170, 6250, 224, 4250, 1391 },
    { 145, 7000, 177, 4500, 1110 },
    { 106, 6000, 151, 4000, 1032 },
    { 140, 5800, 187, 4000, 1080 },
    { 62, 5700, 96, 3900, 720 },
    { 64, 6500, 110, 3500, 720 },
    { 127, 5600, 173, 3800, 1270 },
};

const char *gArcadeCarCodes4[24] = {
    gArcadeCarCode_t2cxr, gArcadeCarCode_m2a5r, gArcadeCarCodeS2irr, gArcadeCarCodeEffwr,
    gArcadeCarCodeFp2Regional, gArcadeCarCodeT2rrr, gArcadeCarCodeNplrr, gArcadeCarCodeA2brr,
    gArcadeCarCodeSirbr, gArcadeCarCodeFcsrr, gArcadeCarCodeIldrr, gArcadeCarCodeGoiir,
    gArcadeCarCodeFrmrr, gArcadeCarCodeT28rr, gArcadeCarCodeTcerr, gArcadeCarCodeMlror,
    gArcadeCarCodeMlrnr, gArcadeCarCodeM2w6r, gArcadeCarCodeQ2xrr, gArcadeCarCodeEfesr,
    gArcadeCarCodeIlstr, gArcadeCarCodeFp3rr, gArcadeCarCodeBrm1r, gArcadeCarCodeGv4rr,
};
char gArcadeCarAvailability4[24] = { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
char gArcadeCarAvailabilityIndices4[24] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 6, 17, 13, 5, 2, 7, 15, 16, 10, 9, 19 };
static short sArcadeCarIndices4[24] = { 36, 37, 38, 39, GT2_ARCADE_GROUP4_CAR_4, 42, 43, GT2_ARCADE_GROUP4_CAR_7, 45, 46, 47, 48, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61 };
static short sArcadeCarAlternateIndices4[24] = { 31, 19, 28, 9, 22, 31, 20, 15, 28, 5, 12, 21, 24, 31, 31, 19, 19, 19, 6, 9, 12, 22, 18, 36 };
static char sArcadeCarRatings4[24][3] = {
    { 9, 10, 10 },
    { 9, 10, 10 },
    { 9, 10, 10 },
    { 10, 9, 10 },
    { 9, 10, 10 },
    { 9, 9, 9 },
    { 7, 8, 9 },
    { 7, 9, 8 },
    { 9, 9, 10 },
    { 7, 9, 8 },
    { 8, 8, 8 },
    { 10, 9, 10 },
    { 7, 8, 9 },
    { 8, 9, 9 },
    { 8, 9, 9 },
    { 9, 9, 9 },
    { 9, 10, 9 },
    { 10, 10, 10 },
    { 6, 10, 7 },
    { 10, 9, 10 },
    { 7, 10, 7 },
    { 7, 9, 8 },
    { 7, 8, 8 },
    { 7, 8, 7 },
};
static short sArcadeCarSpecs4[24][5] = {
    { 299, 5700, 510, 4000, 1200 },
    { 290, 6000, 520, 3500, 1030 },
    { 300, 5500, 480, 4000, 1230 },
    { 304, 6500, 530, 4000, 1230 },
    { 299, 5250, 510, 3500, 1230 },
    { 265, 6000, 399, 4000, 1400 },
    { 235, 6500, 339, 5000, 1220 },
    { 245, 6000, 343, 4500, 1210 },
    { 285, 6500, 409, 4000, 1250 },
    { 200, 6500, 262, 5000, 935 },
    { 270, 6000, 459, 3500, 1300 },
    { 424, 7000, 306, 3000, 950 },
    { 225, 6000, 309, 4500, 1170 },
    { 255, 6000, 387, 4000, 1350 },
    { 300, 6000, 379, 4000, 1380 },
    { 260, 6500, 350, 3000, 1260 },
    { 280, 6500, 415, 3000, 1350 },
    { 298, 6000, 520, 3500, 1030 },
    { 155, 7000, 189, 5000, 840 },
    { 304, 5500, 500, 4000, 1230 },
    { 240, 7500, 334, 4000, 980 },
    { 225, 6500, 286, 5500, 1160 },
    { 75, 5800, 111, 3000, 700 },
    { 225, 6000, 366, 2000, 1236 },
};

static int *sArcadeCarCodesByKind[7] = {
    (int *)gArcadeCarCodes0, (int *)gArcadeCarCodes1, (int *)gArcadeCarCodes2, (int *)gArcadeCarCodes3,
    (int *)gArcadeCarCodes4, (int *)gArcadeCarCodes4, (int *)gArcadeCarCodes4,
};

char *g_arcade_car_menu_items_by_kind[7] = {
    gArcadeCarAvailability0, gArcadeCarAvailability1, gArcadeCarAvailability2, gArcadeCarAvailability3,
    gArcadeCarAvailability4, gArcadeCarAvailability4, gArcadeCarAvailability4,
};

static short *sArcadeCarIndicesByKind[7] = {
    (short *)sArcadeCarIndices0, (short *)gArcadeCarIndices1, (short *)gArcadeCarIndices2, (short *)gArcadeCarIndices3,
    (short *)sArcadeCarIndices4, (short *)sArcadeCarIndices4, (short *)sArcadeCarIndices4,
};

static short *sArcadeCarAlternateIndicesByKind[7] = {
    (short *)sArcadeCarAlternateIndices0, (short *)sArcadeCarAlternateIndices1, (short *)sArcadeCarAlternateIndices2, (short *)sArcadeCarAlternateIndices3,
    (short *)sArcadeCarAlternateIndices4, (short *)sArcadeCarAlternateIndices4, (short *)sArcadeCarAlternateIndices4,
};

char *g_arcade_car_info_names_by_kind[7] = {
    (char *)sArcadeCarRatings0, (char *)sArcadeCarRatings1, (char *)sArcadeCarRatings2, (char *)sArcadeCarRatings3,
    (char *)sArcadeCarRatings4, (char *)sArcadeCarRatings4, (char *)sArcadeCarRatings4,
};

short *g_arcade_car_specs_by_kind[7] = {
    (short *)sArcadeCarSpecs0, (short *)sArcadeCarSpecs1, (short *)sArcadeCarSpecs2, (short *)sArcadeCarSpecs3,
    (short *)sArcadeCarSpecs4, (short *)sArcadeCarSpecs4, (short *)sArcadeCarSpecs4,
};

static inline struct RaceGameState *arcade_state(void)
{
    return &g_game_state;
}

static inline void set_arcade_entry_active(struct ArcadeEntry *entry, int mode, int active, unsigned char *flags)
{
    entry->active = active;
    if (entry->index != -1 && (mode & active))
        entry->active = (flags[entry->index] >> 2) & 1;
}

static int arcade_init_entry_table(struct ArcadeEntry *entry, int mode)
{
    int count = 0;
    unsigned char *flags = arcade_state()->career;
    for (;;) {
        if (!entry->present)
            return count;
        entry->hash = compute_name_key(entry->name);
        entry->active = 0;
        if (arcade_is_course_group_available(entry->kind)) {
            set_arcade_entry_active(entry, mode, 1, flags);
            if (entry->active)
                count++;
        }
        entry++;
    }
}

void arcade_init_entry_tables(void)
{
    course_name_smokey_mountain_north_marked[0] = 127;
    course_name_tahiti_dirt_route_3_marked[0] = 127;
    g_arcade_entry_table_0_count = arcade_init_entry_table(gArcadeEntryTable0, 0);
    g_arcade_entry_table_1_count = arcade_init_entry_table(gArcadeEntryTable1, 1);
    g_arcade_entry_table_2_count = arcade_init_entry_table(gArcadeEntryTable2, 0);
    g_arcade_entry_table_3_count = arcade_init_entry_table(gArcadeEntryTable3, 1);
    g_arcade_entry_table_4_count = arcade_init_entry_table(gArcadeEntryTable4, 0);
    g_arcade_entry_table_5_count = arcade_init_entry_table(gArcadeEntryTable5, 0);
    g_arcade_entry_table_6_count = arcade_init_entry_table(gArcadeEntryTable6, 0);
}

int arcade_get_car_image_index(int row, int column)
{
    return sArcadeCarIndicesByKind[row][column];
}

int arcade_get_car_code(int row, int column)
{
    return sArcadeCarCodesByKind[row][column];
}

int arcade_get_car_icon_index(int row, int column)
{
    return sArcadeCarAlternateIndicesByKind[row][column];
}

int arcade_get_initial_car_index(int mode)
{
    int result = 0;
    int i;
    switch (mode) {
    case 0:
        for (i = 0; i < gArcadeCarCountsByMode[0]; i++) {
            if (gArcadeCarAvailability0[i]) {
                result = i;
                break;
            }
        }
        break;
    case 6:
        for (i = 0; i < gArcadeCarCountsByMode[6]; i++) {
            if (gArcadeCarAvailability4[i]) {
                result = i;
                break;
            }
        }
        break;
    }
    return result;
}
