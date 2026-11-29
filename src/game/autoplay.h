#ifndef AUTOPLAY_H
#define AUTOPLAY_H

/**
 * \file autoplay.h
 *
 * Headless autoplay mode (doc/fork/autoplay.md): two AI players play a
 * whole game without human input.  The mode is switched on with
 * `--autoplay` (options.autoplay); every blocking UI wait in sdlhelper.cpp /
 * pace.cpp then returns at once (see av_block()).
 */

#include <string>

/** Settings of an autoplay run (command line, see setup_options()). */
struct AutoplayConfig {
    unsigned seed = 1;        ///< --seed N: seed of the random number generator
    int startYear = 0;        ///< --start-year 55|56|57 (0: scenario default)
    int model = 0;            ///< --model: 0 basic, 1 historical, 2 random
    bool sandbox = false;     ///< --sandbox
    std::string scenario;     ///< --scenario id ("" = default scenario)
    int years = 0;            ///< --years N: play only N game years (0: to the end)
};

extern AutoplayConfig autoplayConfig;

/** printf-like log line "[autoplay] ..." on stdout, flushed at once. */
void AutoplayLog(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

/** Name of a start model number of AutoplayConfig::model; nullptr if invalid. */
const char* AutoplayModelName(int model);

/**
 * Set up and run a complete AI vs. AI game (used instead of the main menu).
 * Returns when the game has ended.
 */
void AutoplayNewGame();

/** Log the state at the start of a turn (year, season, cash, prestige). */
void AutoplayLogTurn();

/**
 * Test hook: in a scenario with test_only hardware (test_extra) the AI is
 * given that hardware in stock and with good safety, so that its vehicle and
 * payload choice uses it (and the missions it flies exercise the
 * additional rocket and probe).  Does nothing for other scenarios and
 * outside autoplay.
 */
void AutoplayEquipExtras(int plr);

/**
 * Test hook: in autoplay of a scenario with a test_only capsule, the AI
 * flies that capsule in place of a classic one of the same crew size on
 * alternate turns (if it is suitable for the mission), so that the crews
 * and missions of an additional crewed program are exercised.
 *
 * \param program  the program number (Manned index + 1) the AI chose, 0 for none.
 * \return  the program number to use.
 */
int AutoplayTestProgram(int plr, int program, int missionCode, int duration);

/**
 * Test hook (stages B2/B3): in autoplay of a scenario with mission
 * templates the AI plans, on a free pad for the next turn, alternately a
 * high-altitude flight of the X-15 (the airframe program is stocked if
 * the scenario offers it) and a Mercury mission from a template.  So the
 * human paths of both features (planning data, air launch assembly,
 * airframe wear, template names and bonus) run headless.  Does nothing
 * outside autoplay and for scenarios without templates.
 */
void AutoplayHistoricalFlights(int plr);

/**
 * "rocket=.. payload=.." description of the hardware of a mission, for the
 * log.
 */
std::string AutoplayHardwareSummary(int plr, const struct MissionType& mission);

/** Log the end state (winner by prestige / lunar landing). */
void AutoplayLogEnd();

#endif // AUTOPLAY_H
