/**
 * Tests of the historical US scenario (stage B1): availability of hardware
 * by date (available_from, requires, obsolete_from), the reach of rockets,
 * the targets of probes, the start budget per start year, the one-off
 * event "NASA founded" and the loading of the scenario.
 */
#include <boost/test/unit_test.hpp>

#include <cstdlib>
#include <memory>
#include <string>

#include "game/data.h"
#include "game/game_main.h"
#include "game/hardware.h"
#include "game/hardware_catalog.h"
#include "game/mission_util.h"
#include "game/news_sup.h"
#include "game/news_suq.h"
#include "game/proto.h"
#include "game/scenario.h"
#include "game/vehicle.h"

char ResolveEvent(char plr);   // news.cpp


namespace
{

struct DataScope {
    Players* saved;
    std::unique_ptr<Players> players;

    explicit DataScope(const std::string& scenario)
        : saved(Data), players(new Players())
    {
        BuildStartState(*players, scenario, StartModel::Basic);
        Data = players.get();
    }

    ~DataScope() { Data = saved; }
};

const HardwareEntry& Entry(const std::string& id)
{
    const HardwareEntry* e = GetHardwareCatalog().FindById(id);
    BOOST_REQUIRE_MESSAGE(e != nullptr, "no catalog entry " << id);
    return *e;
}

/** The program of a catalog id in the player's lists. */
Equipment& Program(int plr, const std::string& id)
{
    const int catalogIndex = GetHardwareCatalog().IndexOf(id);

    for (int c = PROBE_HARDWARE; c <= MISC_HARDWARE; c++) {
        for (Equipment& e : HardwareList(Data->P[plr], c)) {
            if (e.CatalogIndex == catalogIndex) {
                return e;
            }
        }
    }

    BOOST_FAIL("program not in the lists: " << id);
    return Data->P[plr].Probe.front();
}

}   // namespace


BOOST_AUTO_TEST_SUITE(historical_us_suite)

BOOST_AUTO_TEST_CASE(scenario_loads_and_validates)
{
    const Scenario& s = GetScenario("HISTORICAL_US");
    BOOST_CHECK_EQUAL(s.name(), "HISTORICAL");
    BOOST_CHECK(!s.hidden());
    BOOST_CHECK(s.usHumanOnly());
    BOOST_CHECK_EQUAL(s.startYear(), 55);
    BOOST_CHECK_EQUAL(s.endYear(), 63);

    // selectable, after the classic scenario
    const std::vector<std::string> shown = ListScenarios(false);
    BOOST_REQUIRE_EQUAL(shown.size(), 2u);
    BOOST_CHECK_EQUAL(shown[0], "CLASSIC");
    BOOST_CHECK_EQUAL(shown[1], "HISTORICAL_US");

    // US: 5 probes, 7 rockets (with Thor-Able and Juno II), 1 capsule, 1 misc;
    // USSR: classic
    BOOST_CHECK_EQUAL(s.list(0, 0).size(), 5u);
    BOOST_CHECK_EQUAL(s.list(0, 1).size(), 7u);
    BOOST_CHECK_EQUAL(s.list(0, 2).size(), 1u);
    BOOST_CHECK_EQUAL(s.list(0, 3).size(), 1u);
    BOOST_CHECK(s.list(1, 0) == GetScenario("CLASSIC").list(1, 0));
    BOOST_CHECK(s.list(1, 1) == GetScenario("CLASSIC").list(1, 1));
    BOOST_CHECK(s.list(1, 2) == GetScenario("CLASSIC").list(1, 2));
    BOOST_CHECK(s.list(1, 3) == GetScenario("CLASSIC").list(1, 3));

    // dropped classic US programs are not in the lists
    const HardwareCatalog& cat = GetHardwareCatalog();

    for (const char* id : {"US.SURVEYOR", "US.TITAN", "US.GEMINI",
                           "US.APOLLO", "US.KICKER_A", "US.DOCKING"}) {
        for (int c = 0; c < 4; c++) {
            for (int idx : s.list(0, c)) {
                BOOST_CHECK(idx != cat.IndexOf(id));
            }
        }
    }

    // the classic scenario stays as it was
    const Scenario& classic = GetScenario("CLASSIC");
    BOOST_CHECK(!classic.usHumanOnly());
    BOOST_CHECK_EQUAL(classic.startBudget(55), -1);
    BOOST_CHECK(classic.events().empty());

    // the game state builds and is consistent
    DataScope scope("HISTORICAL_US");
    BOOST_CHECK_EQUAL(Data->Scenario, "HISTORICAL_US");
    BOOST_CHECK_EQUAL(int(Data->P[0].Rocket.size()), 7);
    BOOST_CHECK_NO_THROW(ValidateHardwareState(*Data));
}

BOOST_AUTO_TEST_CASE(catalog_parses_dates_and_requirements)
{
    const HardwareEntry& juno = Entry("US.JUNO_I");
    BOOST_CHECK_EQUAL(juno.availableFrom.year, 57);
    BOOST_CHECK_EQUAL(juno.availableFrom.season, 1);
    BOOST_CHECK_EQUAL(juno.obsoleteFrom.year, 60);
    BOOST_CHECK_EQUAL(juno.obsoleteFrom.season, 0);
    BOOST_REQUIRE_EQUAL(juno.requiredPrograms.size(), 1u);
    BOOST_CHECK_EQUAL(juno.requiredPrograms[0], "US.REDSTONE");

    // classic entries have no limits
    BOOST_CHECK(!Entry("US.ATLAS").availableFrom.isSet());
    BOOST_CHECK(!Entry("US.ATLAS").obsoleteFrom.isSet());
    BOOST_CHECK(Entry("US.ATLAS").requiredPrograms.empty());
}

BOOST_AUTO_TEST_CASE(availability_by_date)
{
    using A = HardwareAvailability;
    const HardwareEntry& vanguard = Entry("US.VANGUARD");   // 55/1 .. 60/0

    BOOST_CHECK(AvailabilityAt(vanguard, 55, 0) == A::NotYet);
    BOOST_CHECK(AvailabilityAt(vanguard, 55, 1) == A::Available);
    BOOST_CHECK(AvailabilityAt(vanguard, 59, 1) == A::Available);
    BOOST_CHECK(AvailabilityAt(vanguard, 60, 0) == A::Obsolete);
    BOOST_CHECK(AvailabilityAt(vanguard, 63, 1) == A::Obsolete);

    const HardwareEntry& redstone = Entry("US.REDSTONE");   // 55/0 on
    BOOST_CHECK(AvailabilityAt(redstone, 55, 0) == A::Available);
    BOOST_CHECK(AvailabilityAt(redstone, 63, 1) == A::Available);

    // an entry without dates is always available
    BOOST_CHECK(AvailabilityAt(Entry("US.ATLAS"), 0, 0) == A::Available);
    BOOST_CHECK(AvailabilityAt(Entry("US.ATLAS"), 99, 1) == A::Available);

    // in the lists of the screens
    DataScope scope("HISTORICAL_US");
    BuzzData& us = Data->P[0];
    Data->Year = 55;
    Data->Season = 0;
    Equipment& vg = Program(0, "US.VANGUARD");
    Equipment& rs = Program(0, "US.REDSTONE");
    BOOST_CHECK(IsOffered(us, rs));
    BOOST_CHECK(!IsOffered(us, vg));
    BOOST_CHECK(HasOfferedUnit(us, ROCKET_HARDWARE));
    BOOST_CHECK(!HasOfferedUnit(us, PROBE_HARDWARE));   // nothing yet
    BOOST_CHECK(!HasOfferedUnit(us, MANNED_HARDWARE));

    int category = PROBE_HARDWARE;
    int unit = 0;
    FirstOfferedUnit(us, category, unit);
    BOOST_CHECK_EQUAL(category, ROCKET_HARDWARE);
    BOOST_CHECK_EQUAL(unit, 0);   // Redstone

    Data->Season = 1;
    BOOST_CHECK(IsOffered(us, vg));
    BOOST_CHECK(HasOfferedUnit(us, PROBE_HARDWARE));      // Vanguard satellite

    // the USSR (classic) is not affected
    for (int c = PROBE_HARDWARE; c <= MISC_HARDWARE; c++) {
        BOOST_CHECK(HasOfferedUnit(Data->P[1], c));
    }
}

BOOST_AUTO_TEST_CASE(requirements_need_started_programs)
{
    DataScope scope("HISTORICAL_US");
    BuzzData& us = Data->P[0];
    Data->Year = 58;
    Data->Season = 0;

    Equipment& redstone = Program(0, "US.REDSTONE");
    Equipment& juno = Program(0, "US.JUNO_I");
    redstone.Num = PROGRAM_NOT_STARTED;

    BOOST_CHECK(!RequirementsMet(us, Entry("US.JUNO_I")));
    BOOST_CHECK(!IsOffered(us, juno));
    BOOST_CHECK(IsOffered(us, redstone));

    redstone.Num = 0;   // program started
    BOOST_CHECK(RequirementsMet(us, Entry("US.JUNO_I")));
    BOOST_CHECK(IsOffered(us, juno));

    // chain: Atlas-Agena needs Atlas D, Mariner needs Ranger
    Data->Year = 61;
    BOOST_CHECK(!IsOffered(us, Program(0, "US.ATLAS_AGENA")));
    Program(0, "US.ATLAS_D").Num = 1;
    BOOST_CHECK(IsOffered(us, Program(0, "US.ATLAS_AGENA")));
    BOOST_CHECK(!IsOffered(us, Program(0, "US.MARINER")));
    Program(0, "US.RANGER_HIST").Num = 0;
    BOOST_CHECK(IsOffered(us, Program(0, "US.MARINER")));
}

BOOST_AUTO_TEST_CASE(obsolete_hardware_is_not_offered_but_stays_usable)
{
    DataScope scope("HISTORICAL_US");
    BuzzData& us = Data->P[0];
    Equipment& juno = Program(0, "US.JUNO_I");
    Program(0, "US.REDSTONE").Num = 1;
    juno.Num = 2;   // two units in stock
    Data->Year = 59;
    Data->Season = 1;
    BOOST_CHECK(IsOffered(us, juno));

    Data->Year = 60;
    Data->Season = 0;
    BOOST_CHECK(!IsOffered(us, juno));        // no purchase or research
    BOOST_CHECK(!IsAvailableNow(us, juno));
    BOOST_CHECK_EQUAL(juno.Num, 2);           // the units remain

    // the vehicle selection of the VAB still lists the rocket
    bool found = false;

    for (const VehicleOption& v : LaunchVehicleOptions(0)) {
        found = found || &us.Rocket[v.rocket] == &juno;
    }

    BOOST_CHECK(found);

    // cycling skips it: Redstone (0), Juno I (1), Vanguard (2), Atlas D (3),
    // Atlas-Agena (4), Thor-Able (5), Juno II (6)
    Program(0, "US.ATLAS_D").Num = 0;
    BOOST_CHECK(IsOffered(us, Program(0, "US.ATLAS_D")));
    const int next = CycleResearchableUnit(us, ROCKET_HARDWARE, 0, +1);
    BOOST_CHECK(&us.Rocket[next] != &juno);
    BOOST_CHECK(&us.Rocket[next] != &Program(0, "US.VANGUARD"));
}

BOOST_AUTO_TEST_CASE(rocket_reach_filters_missions)
{
    const HardwareEntry& redstone = Entry("US.REDSTONE");     // suborbital
    const HardwareEntry& atlasD = Entry("US.ATLAS_D");        // orbital
    const HardwareEntry& agena = Entry("US.ATLAS_AGENA");     // translunar
    const HardwareEntry& thor = Entry("US.THOR_ABLE");        // translunar

    BOOST_CHECK(RocketReachAllows(redstone, Mission_SubOrbital));
    BOOST_CHECK(RocketReachAllows(redstone, Mission_U_SubOrbital));
    BOOST_CHECK(!RocketReachAllows(redstone, Mission_Orbital_Satellite));
    BOOST_CHECK(!RocketReachAllows(redstone, Mission_Earth_Orbital));
    BOOST_CHECK(!RocketReachAllows(redstone, Mission_LunarFlyby));

    BOOST_CHECK(RocketReachAllows(atlasD, Mission_Earth_Orbital));
    BOOST_CHECK(RocketReachAllows(atlasD, Mission_SubOrbital));
    BOOST_CHECK(!RocketReachAllows(atlasD, Mission_LunarFlyby));
    BOOST_CHECK(!RocketReachAllows(atlasD, Mission_VenusFlyby));
    BOOST_CHECK(RocketReachAllows(atlasD, Mission_LunarFlyby, true));  // cheat

    BOOST_CHECK(RocketReachAllows(agena, Mission_LunarFlyby));
    BOOST_CHECK(RocketReachAllows(agena, Mission_VenusFlyby));
    BOOST_CHECK(RocketReachAllows(agena, Mission_Orbital_Satellite));
    BOOST_CHECK(RocketReachAllows(thor, Mission_Lunar_Probe));

    // classic: the same rule that the VAB always had
    BOOST_CHECK(RocketReachAllows(Entry("US.ATLAS"), Mission_Earth_Orbital));
    BOOST_CHECK(!RocketReachAllows(Entry("US.ATLAS"), Mission_LunarFlyby));
    BOOST_CHECK(RocketReachAllows(Entry("US.TITAN"), Mission_LunarFlyby));
    BOOST_CHECK(RocketReachAllows(Entry("SV.R7"), Mission_Orbital_Satellite));
    BOOST_CHECK(!RocketReachAllows(Entry("SV.R7"), Mission_MarsFlyby));

    // without reach: no limit
    BOOST_CHECK(RocketReachAllows(Entry("US.BOOSTERS"), Mission_LunarFlyby));
}

BOOST_AUTO_TEST_CASE(probe_targets_filter_missions)
{
    const HardwareEntry& pioneer = Entry("US.PIONEER");       // moon
    const HardwareEntry& ranger = Entry("US.RANGER_HIST");    // moon
    const HardwareEntry& mariner = Entry("US.MARINER");       // venus
    const HardwareEntry& explorer = Entry("US.EXPLORER_HIST");  // earth

    BOOST_CHECK(ProbeMatchesMission(pioneer, Mission_LunarFlyby));
    BOOST_CHECK(!ProbeMatchesMission(pioneer, Mission_VenusFlyby));
    BOOST_CHECK(ProbeMatchesMission(ranger, Mission_Lunar_Probe));
    BOOST_CHECK(!ProbeMatchesMission(ranger, Mission_MarsFlyby));
    BOOST_CHECK(ProbeMatchesMission(mariner, Mission_VenusFlyby));
    BOOST_CHECK(!ProbeMatchesMission(mariner, Mission_LunarFlyby));
    BOOST_CHECK(ProbeMatchesMission(explorer, Mission_Orbital_Satellite));
    BOOST_CHECK(!ProbeMatchesMission(explorer, Mission_LunarFlyby));

    // classic probes have no targets: no limit
    BOOST_CHECK(ProbeMatchesMission(Entry("US.RANGER"), Mission_MarsFlyby));
    BOOST_CHECK(ProbeMatchesMission(Entry("US.EXPLORER"), Mission_LunarFlyby));

    BOOST_CHECK_EQUAL(MissionTarget(Mission_VenusFlyby), "venus");
    BOOST_CHECK_EQUAL(MissionTarget(Mission_Earth_Orbital), "");

    // missions offered: the historical USA has no probe for Mars,
    // Mercury, Jupiter or Saturn; the classic game offers all
    {
        DataScope scope("HISTORICAL_US");
        BOOST_CHECK(MissionOffered(0, Mission_Orbital_Satellite));
        BOOST_CHECK(MissionOffered(0, Mission_LunarFlyby));
        BOOST_CHECK(MissionOffered(0, Mission_Lunar_Probe));
        BOOST_CHECK(MissionOffered(0, Mission_VenusFlyby));
        BOOST_CHECK(!MissionOffered(0, Mission_MarsFlyby));
        BOOST_CHECK(!MissionOffered(0, Mission_MercuryFlyby));
        BOOST_CHECK(!MissionOffered(0, Mission_JupiterFlyby));
        BOOST_CHECK(!MissionOffered(0, Mission_SaturnFlyby));
        BOOST_CHECK(MissionOffered(0, Mission_Earth_Orbital));   // not a probe
        BOOST_CHECK(MissionOffered(1, Mission_MarsFlyby));       // USSR: classic
    }

    {
        DataScope scope("CLASSIC");

        for (int plr = 0; plr < NUM_PLAYERS; plr++) {
            for (int m = Mission_Orbital_Satellite; m <= Mission_SaturnFlyby; m++) {
                BOOST_CHECK(MissionOffered(plr, m));
            }
        }
    }
}

BOOST_AUTO_TEST_CASE(start_budget_per_start_year)
{
    const Scenario& s = GetScenario("HISTORICAL_US");
    BOOST_CHECK_EQUAL(s.startBudget(55), 35);
    BOOST_CHECK_EQUAL(s.startBudget(56), 45);
    BOOST_CHECK_EQUAL(s.startBudget(57), 60);

    DataScope scope("HISTORICAL_US");

    for (int year : {55, 56, 57}) {
        Data->StartYear = year;
        Data->P[0].Budget = Data->P[1].Budget = 99;
        ApplyScenarioStartBudget(*Data);
        const int expected = year == 55 ? 35 : (year == 56 ? 45 : 60);
        BOOST_CHECK_EQUAL(int(Data->P[0].Budget), expected);
        BOOST_CHECK_EQUAL(int(Data->P[1].Budget), expected);
    }

    // the classic scenario keeps the budget of the start state
    DataScope classic("CLASSIC");
    const int before = Data->P[0].Budget;
    Data->StartYear = 55;
    ApplyScenarioStartBudget(*Data);
    BOOST_CHECK_EQUAL(int(Data->P[0].Budget), before);
}

BOOST_AUTO_TEST_CASE(nasa_event_fires_once_for_the_us_only)
{
    DataScope scope("HISTORICAL_US");
    const Scenario& s = GetScenario("HISTORICAL_US");
    BOOST_REQUIRE_EQUAL(s.events().size(), 1u);
    BOOST_CHECK_EQUAL(s.events()[0].id, "NASA_FOUNDED");
    BOOST_CHECK_EQUAL(s.events()[0].budget, 15);
    BOOST_CHECK(!s.events()[0].text.empty());

    // due in exactly one turn (Fall 1958) and only for the USA
    int dueUs = 0;
    int dueUssr = 0;

    for (int year = 55; year <= 63; year++) {
        for (int season = 0; season <= 1; season++) {
            Data->Year = year;
            Data->Season = season;

            if (ScenarioEventCardDue(*Data, 0) >= 0) {
                dueUs++;
                BOOST_CHECK_EQUAL(year, 58);
                BOOST_CHECK_EQUAL(season, 1);
                BOOST_CHECK_EQUAL(ScenarioEventCardDue(*Data, 0),
                                  SCENARIO_EVENT_CARD_BASE);
            }

            if (ScenarioEventCardDue(*Data, 1) >= 0) {
                dueUssr++;
            }
        }
    }

    BOOST_CHECK_EQUAL(dueUs, 1);
    BOOST_CHECK_EQUAL(dueUssr, 0);
    BOOST_CHECK(ScenarioEventOfCard(*Data, SCENARIO_EVENT_CARD_BASE) != nullptr);
    BOOST_CHECK(ScenarioEventOfCard(*Data, 9) == nullptr);

    // the event replaces the drawn card and adds 15 MB on top of the
    // random budget change of the turn (same random numbers in both runs)
    Data->Count = 0;
    Data->P[0].Budget = 70;
    Data->Year = 58;
    Data->Season = 0;
    Data->Events[0] = 0;
    srand(11);
    ResolveEvent(0);
    const int plain = Data->P[0].Budget;
    BOOST_CHECK_EQUAL(int(Data->Events[0]), 0);

    Data->P[0].Budget = 70;
    Data->Season = 1;
    Data->Events[0] = 0;
    srand(11);
    ResolveEvent(0);
    BOOST_CHECK_EQUAL(int(Data->Events[0]), SCENARIO_EVENT_CARD_BASE);
    BOOST_CHECK_EQUAL(int(Data->P[0].Budget), plain + 15);

    // the USSR in the same turn: no event
    Data->P[1].Budget = 70;
    Data->Events[0] = 0;
    srand(11);
    ResolveEvent(1);
    BOOST_CHECK_EQUAL(int(Data->Events[0]), 0);
    BOOST_CHECK_EQUAL(int(Data->P[1].Budget), plain);
}

BOOST_AUTO_TEST_CASE(start_budget_lowers_the_budget_floor)
{
    // REvent raises a budget below 40 MB to 40 MB; a scenario with a lower
    // start budget lowers that floor to the start budget
    DataScope scope("HISTORICAL_US");
    Data->StartYear = 55;
    Data->Year = 55;
    Data->Season = 0;
    Data->Count = 0;
    Data->Events[0] = 0;
    Data->P[0].Budget = 35;
    srand(3);
    REvent(0);
    BOOST_CHECK(Data->P[0].Budget >= 35);

    DataScope classic("CLASSIC");
    Data->Year = 57;
    Data->Count = 0;
    Data->Events[0] = 0;
    Data->P[0].Budget = 30;
    srand(3);
    REvent(0);
    BOOST_CHECK(Data->P[0].Budget >= 40);
}

BOOST_AUTO_TEST_CASE(news_event_functions_work_on_the_historical_lists)
{
    DataScope scope("HISTORICAL_US");

    for (int plr = 0; plr < NUM_PLAYERS; plr++) {
        for (auto* list : {&Data->P[plr].Probe, &Data->P[plr].Rocket,
                           &Data->P[plr].Manned, &Data->P[plr].Misc}) {
            for (Equipment& e : *list) {
                e.Num = 1;
                e.Safety = e.Base + 10;
            }
        }
    }

    for (int plr = 0; plr < NUM_PLAYERS; plr++) {
        for (int prog = 0; prog <= 4; prog++) {
            BOOST_CHECK_NO_THROW(Steal(plr, prog, 1));
            BOOST_CHECK_NO_THROW(NMod(plr, prog, -1, 5));
            BOOST_CHECK_NO_THROW(RDMods(plr, prog, 1, 1));
            BOOST_CHECK_NO_THROW(DamMod(plr, prog, 5, 3));
        }
    }
}

BOOST_AUTO_TEST_SUITE_END()
