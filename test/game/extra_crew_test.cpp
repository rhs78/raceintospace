/**
 * Tests of the crewed programs of stage 4e: the additional capsule of the
 * scenario test_extra (list position 7, behind the landers) gets crew
 * tables, astronaut assignments and a place in the capsule selection;
 * purchase, intelligence and prestige tables work with the longer lists
 * and the state can be saved and loaded.
 */
#include <boost/test/unit_test.hpp>

#include <memory>
#include <string>
#include <vector>

#include "game/astros.h"
#include "game/data.h"
#include "game/game_main.h"
#include "game/hardware.h"
#include "game/hardware_catalog.h"
#include "game/mission_util.h"
#include "game/program_pager.h"
#include "game/scenario.h"
#include "game/state_utils.h"


namespace
{

/** Temporarily replaces the global Data by a start state of a scenario. */
struct ScenarioScope {
    Players* saved;
    std::unique_ptr<Players> players;

    explicit ScenarioScope(const char* scenario)
        : saved(Data), players(new Players())
    {
        BuildStartState(*players, scenario, StartModel::Basic);
        Data = players.get();
    }

    ~ScenarioScope() { Data = saved; }
};

/** Program number of the test capsule (0 if there is none). */
int TestProgram(int plr)
{
    const std::vector<Equipment>& list = Data->P[plr].Manned;

    for (size_t i = 0; i < list.size(); i++) {
        const HardwareEntry* e = HardwareInfo(list[i]);

        if (e != nullptr && e->testOnly) {
            return int(i) + 1;
        }
    }

    return 0;
}

/** Fill an astronaut so that it counts as active. */
void MakeAstronaut(BuzzData& p, int index, int program)
{
    p.Pool[index] = Astros{};
    p.Pool[index].Status = AST_ST_ACTIVE;
    p.Pool[index].Assign = program;
    p.Pool[index].Mood = 100;
    p.Pool[index].Compat = 5;
    p.Pool[index].CL = 3;
    p.Pool[index].CR = 3;

    if (index >= p.AstroCount) {
        p.AstroCount = index + 1;
    }
}

} // namespace


BOOST_AUTO_TEST_SUITE(extra_crew_suite)

BOOST_AUTO_TEST_CASE(crewed_programs_of_the_scenarios)
{
    ScenarioScope classic("CLASSIC");

    for (int plr = 0; plr < NUM_PLAYERS; plr++) {
        const std::vector<int> crewed = CrewedPrograms(plr);
        BOOST_CHECK(crewed == (std::vector<int> {0, 1, 2, 3, 4}));
        BOOST_CHECK_EQUAL(CrewRowCount(Data->P[plr]), 6);
        BOOST_CHECK(IsProgramNumber(plr, 5));
        BOOST_CHECK(!IsProgramNumber(plr, 6));  // the landers
        BOOST_CHECK(!IsProgramNumber(plr, 0));
    }

    ScenarioScope extra("TEST_EXTRA");

    for (int plr = 0; plr < NUM_PLAYERS; plr++) {
        const std::vector<int> crewed = CrewedPrograms(plr);
        BOOST_CHECK(crewed == (std::vector<int> {0, 1, 2, 3, 4, 7}));
        BOOST_CHECK_EQUAL(ProgramCount(plr), 6);
        BOOST_CHECK_EQUAL(TestProgram(plr), 8);
        BOOST_CHECK(IsProgramNumber(plr, 8));
        BOOST_CHECK(!IsProgramNumber(plr, 9));

        // rows by program number, up to the program 8
        BOOST_CHECK_EQUAL(Data->P[plr].Crew.size(), 9u);
        BOOST_CHECK_EQUAL(Data->P[plr].CrewCount.size(), 9u);
        BOOST_CHECK_NO_THROW(ValidateHardwareState(*Data));

        // the test capsule is a one-man capsule like Mercury / Vostok
        BOOST_CHECK_EQUAL(CrewSize(Data->P[plr].Manned[7]), 1);
        BOOST_CHECK_EQUAL(ProgramTemplate(plr, 8), 1);
        BOOST_CHECK_EQUAL(ProgramTemplate(plr, 3), 3);
        BOOST_CHECK_EQUAL(ProgramTemplate(plr, 5), 5);
    }
}

BOOST_AUTO_TEST_CASE(crews_of_the_extra_capsule)
{
    ScenarioScope scope("TEST_EXTRA");
    BuzzData& p = Data->P[0];
    const int program = TestProgram(0);
    BOOST_REQUIRE_EQUAL(program, 8);

    // two one-man crews with the test capsule
    MakeAstronaut(p, 0, program);
    MakeAstronaut(p, 1, program);
    p.Crew[program][0][0] = 1;
    p.CrewCount[program][0] = 1;
    p.Crew[program][1][0] = 2;
    p.CrewCount[program][1] = 1;

    // crews that did not move since their training can be assigned
    BOOST_CHECK_EQUAL(AvailableCrewsCount(0, program), 2);
    p.Pool[0].Prime = 3;  // already on a mission
    BOOST_CHECK_EQUAL(AvailableCrewsCount(0, program), 1);
    p.Pool[0].Prime = 0;

    // an astronaut that is lost breaks the crew of the test capsule
    p.Pool[0].Status = AST_ST_DEAD;
    CheckFlightCrews(0);
    BOOST_CHECK_EQUAL(p.CrewCount[program][0], 0);
    BOOST_CHECK_EQUAL(p.Crew[program][0][0], 0);
    BOOST_CHECK_EQUAL(p.CrewCount[program][1], 1);
    BOOST_CHECK_EQUAL(p.Pool[0].Assign, 0);

    // the other crews and rows are untouched, and a program number out of
    // the table is not counted
    BOOST_CHECK_EQUAL(AvailableCrewsCount(0, 1), 0);
    BOOST_CHECK_EQUAL(AvailableCrewsCount(0, 42), 0);
}

BOOST_AUTO_TEST_CASE(capsule_eligibility_covers_the_list)
{
    ScenarioScope scope("TEST_EXTRA");

    for (int plr = 0; plr < NUM_PLAYERS; plr++) {
        for (const mStr& m : GetMissionData()) {
            for (int dur = 0; dur <= 6; dur++) {
                const std::vector<bool> ok =
                    CapsuleEligibility(plr, m.Index, dur);
                BOOST_REQUIRE_EQUAL(ok.size(), 8u);

                // landers are never selectable
                BOOST_CHECK(!ok[5]);
                BOOST_CHECK(!ok[6]);

                // the test capsule has the limits of its pattern (Mercury /
                // Vostok), except for the Soyuz landing that only the Soyuz
                // may fly
                if (m.Index != Mission_Soyuz_LL) {
                    BOOST_CHECK_MESSAGE(ok[7] == ok[0],
                                        "m" << int(m.Index) << " dur" << dur);
                }
            }
        }
    }

    // the classic scenario offers the classic five
    ScenarioScope classic("CLASSIC");
    const std::vector<bool> ok =
        CapsuleEligibility(0, Mission_Orbital_Satellite, 0);
    BOOST_CHECK_EQUAL(ok.size(), 7u);
}

BOOST_AUTO_TEST_CASE(program_pager_only_pages_long_lists)
{
    ProgramPager small({0, 1, 2, 3, 4}, 5);
    BOOST_CHECK(!small.Needed());
    BOOST_CHECK_EQUAL(small.PageCount(), 1);
    BOOST_CHECK_EQUAL(small.At(4), 4);
    small.Turn(+1);
    BOOST_CHECK_EQUAL(small.Page(), 0);

    ProgramPager big({0, 1, 2, 3, 4, 7}, 5);
    BOOST_CHECK(big.Needed());
    BOOST_CHECK_EQUAL(big.PageCount(), 2);
    BOOST_CHECK_EQUAL(big.At(0), 0);
    BOOST_CHECK_EQUAL(big.At(5), -1);
    big.Turn(+1);
    BOOST_CHECK_EQUAL(big.At(0), 7);
    BOOST_CHECK_EQUAL(big.At(1), -1);
    big.Turn(+1);
    BOOST_CHECK_EQUAL(big.Page(), 0);
    big.Turn(-1);
    BOOST_CHECK_EQUAL(big.Page(), 1);
    big.ShowEntry(2);
    BOOST_CHECK_EQUAL(big.Page(), 0);
}

BOOST_AUTO_TEST_CASE(purchase_cycles_over_the_long_lists)
{
    ScenarioScope scope("TEST_EXTRA");
    BuzzData& p = Data->P[1];

    for (int c = 0; c < 4; c++) {
        const int n = HardwareCount(1, c);
        BOOST_CHECK_EQUAL(int(p.Buy[c].size()), n);
        BOOST_CHECK_GE(int(p.IntelHardwareTable[c].size()), n);

        // the arrow keys visit every offered program once and come back
        int unit = FirstResearchableUnit(p, c);
        int visited = 1;

        for (int step = 0; step < 2 * n; step++) {
            unit = CycleResearchableUnit(p, c, unit, +1);

            if (unit == FirstResearchableUnit(p, c)) {
                break;
            }

            visited++;
        }

        int offered = 0;

        for (const Equipment& e : HardwareList(p, c)) {
            offered += IsResearchable(e) ? 1 : 0;
        }

        BOOST_CHECK_EQUAL(visited, offered);
    }

    // the test capsule is bought and gets its technology (none) like any
    // other program
    Equipment& capsule = HardwareProgram(1, MANNED_HARDWARE, 7);
    BOOST_CHECK_EQUAL(capsule.Num, -1);
    capsule.Num = 1;
    BOOST_CHECK_NO_THROW(
        ApplyTechTransfer(1, MANNED_HARDWARE, 7, TechTransferMode::Gradual));
    BOOST_CHECK_NO_THROW(
        ApplyTechTransfer(1, MANNED_HARDWARE, 7, TechTransferMode::Threshold));
}

BOOST_AUTO_TEST_CASE(roles_are_found_in_longer_lists)
{
    ScenarioScope scope("TEST_EXTRA");

    for (int plr = 0; plr < NUM_PLAYERS; plr++) {
        BOOST_CHECK_EQUAL(HardwareIndexByRole(plr, HardwareRole::DockingModule),
                          MISC_HW_DOCKING_MODULE);
        BOOST_CHECK_EQUAL(HardwareIndexByRole(plr, HardwareRole::Eva),
                          MISC_HW_EVA_SUITS);
        BOOST_CHECK_EQUAL(&ProgramByRole(plr, HardwareRole::PhotoRecon),
                          &Data->P[plr].Misc[MISC_HW_PHOTO_RECON]);
        // the first probe with the role: the classic one, not the test probe
        BOOST_CHECK_EQUAL(&ProgramByRole(plr, HardwareRole::OrbitalProbe),
                          &Data->P[plr].Probe[PROBE_HW_ORBITAL]);
        BOOST_CHECK_EQUAL(HardwareIndicesByRole(plr, HardwareRole::Capsule)
                          .size(), 5u);
    }

    // A player without a docking module gets a "not started" placeholder.
    Data->P[0].Misc.erase(Data->P[0].Misc.begin() + MISC_HW_DOCKING_MODULE);
    BOOST_CHECK_EQUAL(ProgramByRole(0, HardwareRole::DockingModule).Num, -1);
}

BOOST_AUTO_TEST_CASE(save_round_trip_with_crew_of_the_extra_capsule)
{
    ScenarioScope scope("TEST_EXTRA");
    BuzzData& p = Data->P[0];
    MakeAstronaut(p, 0, 8);
    p.Crew[8][2][0] = 1;
    p.CrewCount[8][2] = 1;
    p.Manned[7].Num = 3;
    p.Buy[MANNED_HARDWARE][7] = 0x11;
    p.IntelHardwareTable[MANNED_HARDWARE][7] = 44;

    const std::string saved = SerializeGameState(*Data);
    std::unique_ptr<Players> copy(new Players());
    DeserializeGameState(*copy, saved);

    BOOST_CHECK(SerializeGameState(*copy) == saved);
    BOOST_CHECK_EQUAL(copy->P[0].Crew.size(), 9u);
    BOOST_CHECK_EQUAL(copy->P[0].Crew[8][2][0], 1);
    BOOST_CHECK_EQUAL(copy->P[0].CrewCount[8][2], 1);
    BOOST_CHECK_EQUAL(copy->P[0].Manned[7].Num, 3);
    BOOST_CHECK_EQUAL(copy->P[0].Buy[MANNED_HARDWARE][7], 0x11);
    BOOST_CHECK_EQUAL(copy->P[0].IntelHardwareTable[MANNED_HARDWARE][7], 44);
    BOOST_CHECK_NO_THROW(ValidateHardwareState(*copy));
}

BOOST_AUTO_TEST_SUITE_END()
