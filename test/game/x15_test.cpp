/**
 * Tests of the X-15 and the high-altitude flight (stage B3): catalog entry,
 * air launch without a rocket, reuse and lifetime, maintenance, the step
 * chain and failure charts, the abort by step, the prestige category above
 * 100 km (once), save/load.
 */
#include <boost/test/unit_test.hpp>

#include <cstring>
#include <map>
#include <memory>
#include <sstream>
#include <string>

#include <cereal/archives/json.hpp>

#include "game/data.h"
#include "game/game_main.h"
#include "game/hardware.h"
#include "game/hardware_catalog.h"
#include "game/mc.h"
#include "game/mc2.h"
#include "game/mis_d.h"
#include "game/mis_m.h"
#include "game/mission_template.h"
#include "game/mission_util.h"
#include "game/prest.h"
#include "game/scenario.h"
#include "game/serialize.h"
#include "game/fs.h"

void UpdateHardTurn(int plr);   // start.cpp

extern struct MisEval Mev[60];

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

/** Makes the failure charts (fails.json) available as Assets->fails. */
struct FailsScope {
    AssetData* saved;
    AssetData own;

    FailsScope() : saved(Assets)
    {
        DESERIALIZE_JSON_FILE(&own.fails, locate_file("fails.json", FT_DATA));
        Assets = &own;
    }

    ~FailsScope() { Assets = saved; }
};

int X15Index(int plr = 0)
{
    const int catalogIndex = GetHardwareCatalog().IndexOf("US.X15");

    for (size_t i = 0; i < Data->P[plr].Manned.size(); i++) {
        if (Data->P[plr].Manned[i].CatalogIndex == catalogIndex) {
            return int(i);
        }
    }

    return -1;
}

}  // namespace

BOOST_AUTO_TEST_SUITE(x15_suite)

BOOST_AUTO_TEST_CASE(catalog_entry)
{
    const HardwareEntry* e = GetHardwareCatalog().FindById("US.X15");
    BOOST_REQUIRE(e != nullptr);
    BOOST_CHECK(e->role == HardwareRole::Spaceplane);
    BOOST_CHECK_EQUAL(e->launchMode, "air_launch");
    BOOST_CHECK(!e->consumedOnFlight);
    BOOST_CHECK_EQUAL(e->lifetimeFlights, 10);
    BOOST_CHECK_EQUAL(e->abortSystem, "ejection_seats");
    BOOST_CHECK_EQUAL(e->crew, 1);
    BOOST_CHECK_EQUAL(e->reach, "suborbital");
    BOOST_CHECK_EQUAL(e->images.rd, "images/hw/us.x15/rd.png");
    BOOST_CHECK_EQUAL(e->animFallback, "C0");
    // not part of the classic scenario
    BOOST_CHECK(GetScenario("CLASSIC").list(0, 2).size() == 7u);
    for (int idx : GetScenario("CLASSIC").list(0, 2)) {
        BOOST_CHECK(GetHardwareCatalog().At(idx)->id != "US.X15");
    }
}

BOOST_AUTO_TEST_CASE(lifetime_needs_a_reusable_vehicle)
{
    // A consumed vehicle must not have a lifetime.
    std::string text;
    {
        std::ifstream in(std::string(TEST_DATADIR) + "/gamedata/hardware.json");
        std::stringstream ss;
        ss << in.rdbuf();
        text = ss.str();
    }
    const std::string needle = "\"consumed_on_flight\": false,\n      \"lifetime_flights\": 10";
    const size_t pos = text.find(needle);
    BOOST_REQUIRE(pos != std::string::npos);
    text.replace(pos, needle.size(), "\"consumed_on_flight\": true,\n      \"lifetime_flights\": 10");
    BOOST_CHECK_THROW(HardwareCatalog::FromJsonText(text), std::runtime_error);
}

BOOST_AUTO_TEST_CASE(offered_by_date_and_not_in_classic)
{
    {
        DataScope scope("CLASSIC");
        BOOST_CHECK_EQUAL(X15Index(), -1);
        BOOST_CHECK(!MissionOffered(0, Mission_HighAltitude));
    }

    DataScope scope("HISTORICAL_US");
    const int x = X15Index();
    BOOST_REQUIRE_GE(x, 0);
    Equipment& e = Data->P[0].Manned[x];

    Data->Year = 58;
    Data->Season = 1;
    BOOST_CHECK(!IsOffered(Data->P[0], e));

    Data->Year = 59;
    Data->Season = 0;
    BOOST_CHECK(IsOffered(Data->P[0], e));

    // the mission type is offered once the program is started
    BOOST_CHECK(!MissionOffered(0, Mission_HighAltitude));
    e.Num = 1;
    BOOST_CHECK(MissionOffered(0, Mission_HighAltitude));
    BOOST_CHECK(IsAirLaunch(e));
    BOOST_CHECK(!ConsumedOnFlight(e));
}

BOOST_AUTO_TEST_CASE(only_the_airframe_flies_the_mission)
{
    DataScope scope("HISTORICAL_US");
    Data->Year = 60;
    const int x = X15Index();
    Equipment& e = Data->P[0].Manned[x];
    e.Num = 1;

    const auto high = CapsuleEligibility(0, Mission_HighAltitude, 1);
    const auto sub = CapsuleEligibility(0, Mission_SubOrbital, 1);
    BOOST_REQUIRE_GT(high.size(), size_t(x));

    for (size_t i = 0; i < high.size(); i++) {
        BOOST_CHECK_EQUAL(bool(high[i]), int(i) == x);
        BOOST_CHECK_EQUAL(bool(sub[i]), int(i) != x);
    }

    // in maintenance: not eligible
    e.Maintenance = 1;
    BOOST_CHECK(!CapsuleEligibility(0, Mission_HighAltitude, 1)[x]);
}

BOOST_AUTO_TEST_CASE(air_launch_needs_no_rocket)
{
    DataScope scope("HISTORICAL_US");
    Data->Year = 60;
    const int x = X15Index();
    Equipment& e = Data->P[0].Manned[x];
    e.Num = 1;

    MissionType& m = Data->P[0].Mission[0];
    ClearMissionHardware(m);
    m.MissionCode = Mission_HighAltitude;
    m.Prog = x + 1;
    BOOST_CHECK(!HasLaunchVehicle(m));

    BOOST_CHECK(AssembleAirLaunch(0, 0));
    BOOST_CHECK(HasLaunchVehicle(m));
    BOOST_CHECK(m.AirLaunch);
    BOOST_CHECK_EQUAL(m.Hard[Mission_Rocket], -1);
    BOOST_CHECK_EQUAL(m.Hard[Mission_Capsule], x);
    BOOST_CHECK_EQUAL(e.Spok, 1);

    // the only airframe is taken: a second mission cannot be assembled
    MissionType& m2 = Data->P[0].Mission[1];
    ClearMissionHardware(m2);
    m2.MissionCode = Mission_HighAltitude;
    m2.Prog = x + 1;
    BOOST_CHECK(!AssembleAirLaunch(0, 1));
    BOOST_CHECK(!HasLaunchVehicle(m2));

    // a different mission type cannot use the air launch assembly
    m2.MissionCode = Mission_SubOrbital;
    BOOST_CHECK(!AssembleAirLaunch(0, 1));

    // releasing the hardware clears the air launch flag
    ClearMissionHardware(m);
    BOOST_CHECK(!HasLaunchVehicle(m));
}

BOOST_AUTO_TEST_CASE(reuse_lifetime_and_loss)
{
    DataScope scope("HISTORICAL_US");
    const int x = X15Index();
    Equipment& e = Data->P[0].Manned[x];
    e.Num = 2;
    BOOST_CHECK_EQUAL(FlightsLeft(e), 10);

    // nine good flights: not consumed, wear counted
    for (int i = 0; i < 9; i++) {
        AirframeFlown(e, false, false);
    }

    BOOST_CHECK_EQUAL(e.Num, 2);
    BOOST_CHECK_EQUAL(e.FlightsUsed, 9);
    BOOST_CHECK_EQUAL(FlightsLeft(e), 1);

    // the tenth flight retires one airframe
    AirframeFlown(e, false, false);
    BOOST_CHECK_EQUAL(e.Num, 1);
    BOOST_CHECK_EQUAL(e.FlightsUsed, 0);

    // lost with the pilot: consumed
    AirframeFlown(e, false, true);
    BOOST_CHECK_EQUAL(e.Num, 0);

    // a classic capsule is consumed by the flight mechanics, not here
    Equipment& mercury = Data->P[0].Manned[0];
    mercury.Num = 3;
    AirframeFlown(mercury, true, true);
    BOOST_CHECK_EQUAL(mercury.Num, 3);
    BOOST_CHECK_EQUAL(mercury.FlightsUsed, 0);
}

BOOST_AUTO_TEST_CASE(maintenance_lasts_one_turn)
{
    DataScope scope("HISTORICAL_US");
    const int x = X15Index();
    Equipment& e = Data->P[0].Manned[x];
    e.Num = 1;
    BOOST_CHECK(AirframeAvailable(e));

    AirframeFlown(e, true, false);   // partial failure
    BOOST_CHECK(!AirframeAvailable(e));
    BOOST_CHECK_EQUAL(e.FlightsUsed, 1);

    UpdateHardTurn(0);               // the turn after the flight
    BOOST_CHECK(!AirframeAvailable(e));
    UpdateHardTurn(0);               // free again
    BOOST_CHECK(AirframeAvailable(e));
}

BOOST_AUTO_TEST_CASE(mission_type_and_step_chain)
{
    DataScope scope("HISTORICAL_US");
    const mStr plan = GetMissionPlan(Mission_HighAltitude);
    BOOST_CHECK_EQUAL(plan.Name, "HIGH-ALTITUDE FLIGHT");
    BOOST_CHECK_EQUAL(plan.Code, "jAkDE!|");
    BOOST_CHECK_EQUAL(int(plan.Days), 1);
    BOOST_CHECK_EQUAL(int(plan.Dur), 0);
    BOOST_CHECK_EQUAL(int(plan.PCat[0]), Prestige_AboveHundredKm);
    BOOST_CHECK(IsManned(Mission_HighAltitude));

    // classic mission data are unchanged by the extra type
    BOOST_CHECK_EQUAL(GetMissionData().size(), 62u);
    BOOST_CHECK_EQUAL(AllMissionData().size(), 63u);

    FailsScope fails;
    const int x = X15Index();
    Equipment& e = Data->P[0].Manned[x];
    e.Num = 1;
    std::memset(MH, 0, sizeof(MH));
    std::memset(Mev, 0, sizeof(Mev));
    Data->P[0].Mission[0].MissionCode = Mission_HighAltitude;
    MH[0][Mission_Capsule] = &e;
    MANNED[0] = 0;
    MissionCodes(0, Mission_HighAltitude, 0);

    const char names[5] = {'j', 'A', 'k', 'D', 'E'};
    const int locs[5] = {35, 0, 36, 3, 4};
    const char* fnames[5] = {"F435", "F400", "F436", "F403", "F404"};

    for (int i = 0; i < 5; i++) {
        BOOST_CHECK_EQUAL(Mev[i].Name[0], names[i]);
        BOOST_CHECK_EQUAL(int(Mev[i].loc), locs[i]);
        BOOST_CHECK_EQUAL(std::string(Mev[i].FName), fnames[i]);
        BOOST_CHECK_EQUAL(int(Mev[i].Class), int(Mission_Capsule));
        BOOST_CHECK(Mev[i].Ep == &e);
        // the failure chart of every step exists
        int found = 0;
        for (const XFails& f : Assets->fails) {
            found += (f.MissionStep == fnames[i]);
        }
        BOOST_CHECK_MESSAGE(found >= 3, fnames[i]);
    }

    // The start step names the clips of a rocket (placeholder).
    BOOST_CHECK_EQUAL(std::string(Mev[1].Name).substr(0, 4), "AUR0");

    // A high-altitude flight is no "man in space"; the apex earns the
    // category only for a flight of a template with that goal.
    BOOST_CHECK_EQUAL(int(Mev[3].Prest), -100);
    BOOST_CHECK_EQUAL(int(Mev[2].Prest), -100);

    std::memset(MH, 0, sizeof(MH));
    std::memset(Mev, 0, sizeof(Mev));
    Data->P[0].Mission[0].Template = TemplateFieldOf("US.X15_100KM");
    MH[0][Mission_Capsule] = &e;
    MissionCodes(0, Mission_HighAltitude, 0);
    BOOST_CHECK_EQUAL(int(Mev[2].Prest), Prestige_AboveHundredKm);
    std::memset(MH, 0, sizeof(MH));
    std::memset(Mev, 0, sizeof(Mev));
    MANNED[0] = 0;
}

BOOST_AUTO_TEST_CASE(failure_charts_are_complete)
{
    FailsScope fails;
    std::map<std::string, int> last;
    std::map<std::string, int> count;

    for (const XFails& f : Assets->fails) {
        if (f.MissionStep.size() == 4 && f.MissionStep[1] == '4') {
            BOOST_CHECK_GT(f.percentage, last.count(f.MissionStep)
                           ? last[f.MissionStep] : -1);
            last[f.MissionStep] = f.percentage;
            count[f.MissionStep]++;
            BOOST_CHECK(f.text[0] != 0);
        }
    }

    for (const char* g : {"F400", "F403", "F404", "F435", "F436"}) {
        BOOST_CHECK_EQUAL(last[g], 10000);
    }

    BOOST_CHECK_EQUAL(count.size(), 5u);
}

BOOST_AUTO_TEST_CASE(crisis_classes_and_abort_by_step)
{
    FailsScope fails;
    const DecisionData data = DefaultDecisionData();

    // Life threatening faults of the charts are classified as such.
    for (const XFails& f : Assets->fails) {
        if (f.MissionStep.size() == 4 && f.MissionStep[1] == '4') {
            if (f.code == 3 || f.code == 16) {
                BOOST_CHECK(ClassifyFailure(f.code) == CrisisClass::LifeThreat);
            }
        }
    }

    // step letters of the new steps and their abort bases
    BOOST_CHECK_EQUAL(StepLetter(35), 'j');
    BOOST_CHECK_EQUAL(StepLetter(36), 'k');
    BOOST_CHECK_EQUAL(AbortBase(data, 35), 80);   // drop: high
    BOOST_CHECK_EQUAL(AbortBase(data, 36), 40);   // apex: emergency landing

    // Ejection seats work at ignition (low altitude) only ...
    BOOST_CHECK(AbortAvailable(data, 0, "ejection_seats"));
    BOOST_CHECK_EQUAL(AbortBase(data, 0, "ejection_seats"), 50);
    BOOST_CHECK_EQUAL(AbortLabel(data, 0, "ejection_seats"),
                      "ABORT: EJECTION SEATS");
    // ... higher up (apex, reentry) the abort is the emergency landing.
    BOOST_CHECK(AbortSystemFor(data, 36, "ejection_seats") == nullptr);
    BOOST_CHECK(AbortSystemFor(data, 3, "ejection_seats") == nullptr);
    BOOST_CHECK_EQUAL(AbortLabel(data, 36, "ejection_seats"), "ABORT MISSION");

    // the shipped decisions.json has the same values
    const DecisionData& shipped = GetDecisionData();
    BOOST_CHECK_EQUAL(AbortBase(shipped, 35), 80);
    BOOST_CHECK_EQUAL(AbortBase(shipped, 36), 40);

    // template link of crisis texts
    BOOST_CHECK_EQUAL(FindScenario(shipped, "crisis", "F004", 3,
                                   CrisisClass::LifeThreat, "US.MR4").title,
                      "HATCH FIRES EARLY");
    BOOST_CHECK(FindScenario(shipped, "crisis", "F004", 3,
                             CrisisClass::LifeThreat, "").title
                != "HATCH FIRES EARLY");
    BOOST_CHECK_EQUAL(FindScenario(shipped, "crisis", "F436", 3,
                                   CrisisClass::LifeThreat).title,
                      "ATTITUDE CONTROL AT APEX");
}

BOOST_AUTO_TEST_CASE(prestige_above_100_km_is_given_once)
{
    DataScope scope("HISTORICAL_US");
    BOOST_CHECK_EQUAL(int(Data->Prestige[Prestige_AboveHundredKm].Add[0]), 6);
    BOOST_CHECK_EQUAL(int(Data->Prestige[Prestige_AboveHundredKm].Add[1]), 0);
    BOOST_CHECK_EQUAL(int(Data->Prestige[Prestige_AboveHundredKm].Add[2]), 0);

    std::memset(Mev, 0, sizeof(Mev));
    Mev[0].StepInfo = 1;
    Mev[0].trace = 0x7f;
    Data->Prestige[Prestige_AboveHundredKm].Place = -1;
    Data->Prestige[Prestige_AboveHundredKm].mPlace = -1;

    BOOST_CHECK_EQUAL(int(Set_Goal(0, Prestige_AboveHundredKm, 0)), 6);
    BOOST_CHECK_EQUAL(int(Data->Prestige[Prestige_AboveHundredKm].Place), 0);
    // the second flight above 100 km earns nothing
    BOOST_CHECK_EQUAL(int(Set_Goal(0, Prestige_AboveHundredKm, 0)), 0);
    BOOST_CHECK_EQUAL(int(Data->Prestige[Prestige_AboveHundredKm].Points[0]), 6);
    std::memset(Mev, 0, sizeof(Mev));
}

BOOST_AUTO_TEST_CASE(arrays_have_room_for_the_new_category)
{
    BOOST_CHECK_EQUAL(MAXIMUM_PRESTIGE_NUM, 29);
    BOOST_CHECK_EQUAL(int(sizeof(Players::Prestige) / sizeof(PrestType)), 29);
    BOOST_CHECK_EQUAL(int(sizeof(Players::PD[0])), 29);
}

BOOST_AUTO_TEST_CASE(wear_and_air_launch_survive_save_and_load)
{
    Equipment in = {};
    in.FlightsUsed = 7;
    in.Maintenance = 2;
    std::stringstream ss;
    {
        cereal::JSONOutputArchive ar(ss);
        ar(cereal::make_nvp("e", in));
    }
    Equipment out = {};
    {
        cereal::JSONInputArchive ar(ss);
        ar(cereal::make_nvp("e", out));
    }
    BOOST_CHECK_EQUAL(out.FlightsUsed, 7);
    BOOST_CHECK_EQUAL(out.Maintenance, 2);

    // whole game state of a scenario with the X-15
    DataScope scope("HISTORICAL_US");
    const int x = X15Index();
    Data->P[0].Manned[x].FlightsUsed = 4;
    Data->P[0].Mission[1].AirLaunch = true;
    Data->P[0].Mission[1].Template = TemplateFieldOf("US.X15_HIGH");
    std::stringstream st;
    {
        cereal::JSONOutputArchive ar(st);
        ar(cereal::make_nvp("d", *Data));
    }
    std::unique_ptr<Players> back(new Players());
    {
        cereal::JSONInputArchive ar(st);
        ar(cereal::make_nvp("d", *back));
    }
    BOOST_CHECK_EQUAL(back->P[0].Manned[x].FlightsUsed, 4);
    BOOST_CHECK(back->P[0].Mission[1].AirLaunch);
    BOOST_CHECK_EQUAL(back->P[0].Mission[1].Template,
                      TemplateFieldOf("US.X15_HIGH"));
}

BOOST_AUTO_TEST_CASE(x15_templates)
{
    const auto high = TemplatesForScenario("HISTORICAL_US", Mission_HighAltitude);
    BOOST_CHECK_EQUAL(high.size(), 3u);
    BOOST_CHECK(TemplatesForScenario("CLASSIC", Mission_HighAltitude).empty());
    const MissionTemplate* t = TemplateOf(TemplateFieldOf("US.X15_100KM"));
    BOOST_REQUIRE(t != nullptr);
    BOOST_CHECK_EQUAL(t->goal, "above_100km");
    BOOST_CHECK_EQUAL(t->year, 1963);
    BOOST_CHECK_EQUAL(t->month, 7);
    BOOST_CHECK(TemplateBonusDue(*t, 63, 6));   // July 1963 (month 6, 0-based)
    BOOST_CHECK(!TemplateBonusDue(*t, 64, 6));
}

BOOST_AUTO_TEST_SUITE_END()
