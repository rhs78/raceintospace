/**
 * \file autoplay.cpp
 *
 * Headless autoplay mode: a complete AI vs. AI game without human input.
 * See doc/fork/autoplay.md.
 */

#include "autoplay.h"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <exception>
#include <stdexcept>

#include "admin.h"
#include "data.h"
#include "endgame.h"
#include "game_main.h"
#include "aimis.h"
#include "aipur.h"
#include "astros.h"
#include "crew.h"
#include "hardware.h"
#include "mission_template.h"
#include "options.h"
#include "pbm.h"
#include "randomize.h"
#include "records.h"
#include "scenario.h"
#include "state_utils.h"

extern Players* Data;
extern char plr[NUM_PLAYERS];
extern char AI[2];
extern unsigned char LOAD;
extern unsigned char QUIT;
extern char Option;
void InitData();
void MainLoop();

AutoplayConfig autoplayConfig;

void AutoplayLog(const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    fputs("[autoplay] ", stdout);
    vprintf(fmt, ap);
    fputc('\n', stdout);
    va_end(ap);
    fflush(stdout);
}

const char* AutoplayModelName(int model)
{
    switch (model) {
    case 0: return "basic";
    case 1: return "historical";
    case 2: return "random";
    default: return nullptr;
    }
}

namespace
{
const char* SeasonName(int season)
{
    return season == 0 ? "Spring" : "Fall";
}
}

void AutoplayNewGame()
{
    const AutoplayConfig& cfg = autoplayConfig;

    // Deterministic from here on: every brandom()/rand() call derives
    // from the seed.
    srand(cfg.seed);

    MakeRecords();

    const std::string scenario =
        cfg.scenario.empty() ? std::string(DefaultScenarioId()) : cfg.scenario;
    const StartModel model = cfg.model == 1 ? StartModel::Historical
                             : StartModel::Basic;

    try {
        BuildStartState(*Data, scenario, model);
    } catch (const std::exception& e) {
        fprintf(stderr, "autoplay: cannot build the start state of scenario "
                "'%s': %s\n", scenario.c_str(), e.what());
        exit(2);
    }

    // Same sequence as the preferences screen (prefs.cpp), with both
    // sides computer controlled.  Input: 0 basic, 2 historical, 4 random
    // (even numbers: historical crews).
    Data->Def.Plr1 = 2;  // AI + USA
    Data->Def.Plr2 = 3;  // AI + USSR
    Data->Def.Lev1 = cfg.seed % 3;
    Data->Def.Lev2 = (cfg.seed / 3) % 3;
    Data->Def.Ast1 = Data->Def.Ast2 = 0;
    Data->Def.Input = 2 * cfg.model;
    Data->Def.Sandbox = cfg.sandbox ? 1 : 0;

    if (cfg.startYear != 0) {
        Data->StartYear = cfg.startYear;
    }

    if (cfg.years > 0) {
        Data->EndYear = Data->StartYear + cfg.years - 1;
        if (Data->EndYear - Data->StartYear >= MAX_GAME_YEARS) {
            Data->EndYear = Data->StartYear + MAX_GAME_YEARS - 1;
        }
    }

    if (Data->EndYear < Data->StartYear) {
        fprintf(stderr, "autoplay: end year %d before start year %d\n",
                Data->EndYear, Data->StartYear);
        exit(2);
    }

    if (cfg.model == 2) {
        RandomizeEq();
    }

    for (int i = 0; i < NUM_PLAYERS; i++) {
        for (int c = PROBE_HARDWARE; c <= MISC_HARDWARE; c++) {
            for (Equipment& e : HardwareList(Data->P[i], c)) {
                e.MSF = e.MaxRD;
            }
        }
    }

    CacheCrewFile();

    LOAD = QUIT = 0;
    MAIL = -1;
    Option = -1;

    plr[0] = Data->Def.Plr1;
    plr[1] = Data->Def.Plr2;
    Data->plr[0] = Data->Def.Plr1;
    Data->plr[1] = Data->Def.Plr2;
    AI[0] = AI[1] = 1;

    Data->Year = Data->StartYear;
    Data->Season = 0;

    AutoplayLog("seed=%u scenario=%s model=%s sandbox=%d start=19%d end=19%d "
                "levels=%d/%d", cfg.seed, scenario.c_str(),
                AutoplayModelName(cfg.model), (int) Data->Def.Sandbox,
                Data->StartYear, Data->EndYear, (int) Data->Def.Lev1,
                (int) Data->Def.Lev2);

    InitData();
    MainLoop();
    AutoplayLogEnd();
}

void AutoplayEquipExtras(int plr)
{
    if (!options.autoplay) {
        return;
    }

    for (int c = PROBE_HARDWARE; c <= MISC_HARDWARE; c++) {
        for (Equipment& e : HardwareList(Data->P[plr], c)) {
            const HardwareEntry* entry = HardwareInfo(e);

            if (entry == nullptr || !entry->testOnly) {
                continue;
            }

            // Better than every classic program, so that the AI's choice
            // (the safest usable one) picks the test hardware.
            e.Num = std::max<int>(e.Num, 2);
            e.MaxRD = std::max<int>(e.MaxRD, 99);
            e.MaxSafety = std::max<int>(e.MaxSafety, 99);
            e.Safety = std::max<int>(e.Safety, 99);
            e.Delay = 0;
        }
    }
}

int AutoplayTestProgram(int plr, int program, int missionCode, int duration)
{
    if (!options.autoplay || program < 1 || Data == nullptr) {
        return program;
    }

    const std::vector<Equipment>& list = Data->P[plr].Manned;

    if (size_t(program) > list.size()) {
        return program;
    }

    const HardwareEntry* classic = HardwareInfo(list[program - 1]);

    if (classic == nullptr || classic->testOnly
        || ((Data->TurnIndex() + plr) % 2) != 0) {
        return program;
    }

    AutoplayEquipExtras(plr);
    const std::vector<bool> suitable =
        CapsuleEligibility(plr, missionCode, duration);

    for (size_t i = 0; i < list.size(); i++) {
        const HardwareEntry* e = HardwareInfo(list[i]);

        if (e != nullptr && e->testOnly && IsProgramNumber(plr, int(i) + 1)
            && list[i].Num >= 0 && i < suitable.size() && suitable[i]
            && CrewSize(list[i]) == CrewSize(list[program - 1])) {
            return int(i) + 1;
        }
    }

    return program;
}


void AutoplayHistoricalFlights(int plr)
{
    if (!options.autoplay || Data == nullptr || plr != 0) {
        return;
    }

    const Scenario& scenario = ScenarioOf(*Data);

    if (!scenario.allTemplates() && scenario.templateIds().empty()) {
        return;
    }

    BuzzData& p = Data->P[plr];

    // The AI of the classic positions takes no decisions for the human-only
    // side: stock what the test flights need (like AutoplayEquipExtras).
    for (int c : {MANNED_HARDWARE, ROCKET_HARDWARE}) {
        for (Equipment& e : HardwareList(p, c)) {
            const HardwareEntry* entry = HardwareInfo(e);

            if (entry == nullptr || !IsOffered(p, e)
                || entry->role == HardwareRole::Lander
                || entry->role == HardwareRole::Booster) {
                continue;
            }

            if (e.Num < 2) {
                e.Num = 2;
            }

            e.Delay = 0;
            e.Safety = std::max<int>(e.Safety, e.MaxRD);
            e.MaxSafety = std::max<int>(e.MaxSafety, e.Safety);
        }
    }

    if (p.AstroCount < 8 && p.AstroDelay <= 0) {
        p.Cash = std::max<int>(p.Cash, 60);
        AIAstroPur(plr);
    }

    // Assemble and fly the missions of this turn (air launch included).
    AILaunch(plr);

    // Plan the next turn on a free pad: high-altitude flight, suborbital
    // or orbital Mercury mission, each with a template.
    int pad = -1;

    for (int i = 0; i < MAX_MISSIONS; i++) {
        if (p.LaunchFacility[i] == LAUNCHPAD_OPERATIONAL
            && p.Future[i].MissionCode == Mission_None) {
            pad = i;
            break;
        }
    }

    const int kinds[3] = {Mission_HighAltitude, Mission_SubOrbital,
                          Mission_Earth_Orbital};
    const int missionCode = kinds[Data->TurnIndex() % 3];
    int program = 0;

    for (size_t u = 0; pad >= 0 && u < p.Manned.size(); u++) {
        const Equipment& e = p.Manned[u];
        const HardwareEntry* entry = HardwareInfo(e);

        if (entry == nullptr || e.Num < 1 || !IsOffered(p, e)) {
            continue;
        }

        const std::vector<bool> ok =
            CapsuleEligibility(plr, missionCode, 1);

        if (u < ok.size() && ok[u] && (missionCode != Mission_HighAltitude
                                       || AirframeAvailable(e))) {
            program = int(u) + 1;
        }
    }

    // The AI downgrades a mission it has no crew for; that does not know
    // the air launched mission.
    if (pad < 0 || program < 1) {
        return;
    }

    char prog[2] = {char(program), char(program)};
    AIFuture(plr, missionCode, pad, prog);

    if (p.Future[pad].MissionCode != missionCode) {
        ClrFut(plr, pad);   // no crew: the planning was downgraded
        return;
    }

    const std::vector<int> offers = TemplatesFor(*Data, missionCode);

    if (!offers.empty()) {
        p.Future[pad].Template =
            int16_t(offers[(Data->TurnIndex() / 3) % offers.size()]);
    }

    AutoplayLog("USA planned mission %d on pad %d%s%s", missionCode, pad,
                offers.empty() ? "" : " template ",
                offers.empty() ? ""
                : TemplateOf(p.Future[pad].Template)->id.c_str());
}


std::string AutoplayHardwareSummary(int plr, const MissionType& mission)
{
    static const char* const slots[] = {"capsule", "kicker", "lm", "payload",
                                        "rocket", "eva"
                                       };
    std::string text;

    for (int i = Mission_Capsule; i <= Mission_EVA; i++) {
        const Equipment* e =
            MissionEquipment(plr, mission, static_cast<MissionHardwareType>(i));

        if (e == nullptr) {
            continue;
        }

        text += std::string(text.empty() ? "" : " ") + slots[i] + "=" + e->Name;

        if (i == Mission_Rocket && mission.Booster) {
            text += "+B";
        }
    }

    return text;
}

void AutoplayLogTurn()
{
    AutoplayLog("turn %d: 19%02d %s  cash USA=%d USSR=%d  budget USA=%d USSR=%d",
                Data->TurnIndex() + 1, Data->Year, SeasonName(Data->Season),
                (int) Data->P[0].Cash, (int) Data->P[1].Cash,
                (int) Data->P[0].Budget, (int) Data->P[1].Budget);
}

void AutoplayLogEnd()
{
    const PrestType& landing = Data->Prestige[Prestige_MannedLunarLanding];
    const int usa = PrestigeTotal(0);
    const int ussr = PrestigeTotal(1);
    const char* names[] = {"USA", "USSR"};

    if (landing.Place != -1) {
        AutoplayLog("END: manned lunar landing by %s in 19%d; points USA=%d USSR=%d",
                    names[(int) landing.Place & 1], Data->Year, usa, ussr);
    } else {
        const int win = FinalScoreWinner();
        AutoplayLog("END: no landing, winner on points: %s; points USA=%d USSR=%d",
                    win < 0 ? "none (tie)" : names[win], usa, ussr);
    }

    if (Data->Prestige[Prestige_AboveHundredKm].Place != -1) {
        AutoplayLog("above 100 km: first by %s",
                    names[(int) Data->Prestige[Prestige_AboveHundredKm].Place & 1]);
    }

    AutoplayLog("RESULT OK");
}
