/* Copyright (C) 2019
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111-1307 USA
 */

#include "hardware.h"

#include <algorithm>
#include <cassert>
#include <stdexcept>

#include "game_main.h"
#include "hardware_catalog.h"
#include "hardware_images.h"
#include "macros.h"
#include "mission_util.h"
#include "options.h"
#include "scenario.h"


namespace
{

void CheckCategory(int equipmentIndex)
{
    if (equipmentIndex < PROBE_HARDWARE || equipmentIndex > MISC_HARDWARE) {
        throw std::invalid_argument(
            "Error in function HardwareCount: "
            "argument is not part of the EquipmentIndex enum");
    }
}

} // namespace


/**
 * The hardware list of a player for an equipment category.
 *
 * \throws std::invalid_argument  if equipmentIndex is not valid.
 */
std::vector<Equipment>& HardwareList(BuzzData& player, int equipmentIndex)
{
    CheckCategory(equipmentIndex);

    switch (equipmentIndex) {
    case PROBE_HARDWARE:
        return player.Probe;

    case ROCKET_HARDWARE:
        return player.Rocket;

    case MANNED_HARDWARE:
        return player.Manned;

    default:
        return player.Misc;
    }
}


const std::vector<Equipment>& HardwareList(const BuzzData& player,
                                           int equipmentIndex)
{
    return HardwareList(const_cast<BuzzData&>(player), equipmentIndex);
}


/**
 * Number of hardware programs of a player in an equipment category,
 * i.e. the size of the player's list.
 *
 * \throws std::invalid_argument  if equipmentIndex is not valid.
 */
int HardwareCount(int player, int equipmentIndex)
{
    assert(player >= 0 && player < NUM_PLAYERS);
    return int(HardwareList(Data->P[player], equipmentIndex).size());
}


/**
 * Number of hardware programs in an equipment category: the longer of the
 * two players' lists in the game state, or, without a game state, the
 * size from the default (CLASSIC) scenario.
 *
 * \throws std::invalid_argument  if equipmentIndex is not valid.
 */
int HardwareCount(int equipmentIndex)
{
    CheckCategory(equipmentIndex);

    if (Data != nullptr) {
        size_t n = 0;

        for (int plr = 0; plr < NUM_PLAYERS; plr++) {
            n = std::max(n, HardwareList(Data->P[plr], equipmentIndex).size());
        }

        if (n > 0) {
            return int(n);
        }
    }

    return GetScenario(DefaultScenarioId()).count(equipmentIndex);
}


/**
 * Number of crewed programs of a player: capsules, minishuttles and
 * spaceplanes of the Manned list.  They are the first entries of the list
 * (ProgramToMannedIndex()).
 */
int ProgramCount(const BuzzData& player)
{
    int n = 0;

    for (const Equipment& e : player.Manned) {
        const HardwareEntry* entry = CatalogEntryForEquipment(e);

        if (entry != nullptr
            && (entry->role == HardwareRole::Capsule
                || entry->role == HardwareRole::Minishuttle
                || entry->role == HardwareRole::Spaceplane)) {
            n++;
        }
    }

    return n;
}


int ProgramCount(int player)
{
    assert(player >= 0 && player < NUM_PLAYERS);
    return ProgramCount(Data->P[player]);
}


/** Whether a program of the Manned list carries a crew (not a lander). */
static bool IsCrewedProgram(const Equipment& e)
{
    const HardwareEntry* entry = CatalogEntryForEquipment(e);

    return entry != nullptr
           && (entry->role == HardwareRole::Capsule
               || entry->role == HardwareRole::Minishuttle
               || entry->role == HardwareRole::Spaceplane);
}


/**
 * List positions (Manned index) of the crewed programs of a player, in
 * list order.  Their program numbers (as used for Crew[], Assign and
 * MissionType::Prog) are the positions plus one.
 */
std::vector<int> CrewedPrograms(const BuzzData& player)
{
    std::vector<int> result;

    for (size_t i = 0; i < player.Manned.size(); i++) {
        if (IsCrewedProgram(player.Manned[i])) {
            result.push_back(int(i));
        }
    }

    return result;
}


std::vector<int> CrewedPrograms(int player)
{
    assert(player >= 0 && player < NUM_PLAYERS);
    return CrewedPrograms(Data->P[player]);
}


/**
 * Number of rows of the crew tables (Crew, CrewCount) of a player: they
 * are indexed by program number, so there is a row up to the last crewed
 * program of the Manned list plus the unused row 0.
 */
int CrewRowCount(const BuzzData& player)
{
    const std::vector<int> crewed = CrewedPrograms(player);
    return crewed.empty() ? 1 : crewed.back() + 2;
}


/** Whether a program number (Manned index + 1) is a crewed program. */
bool IsProgramNumber(int player, int program)
{
    assert(player >= 0 && player < NUM_PLAYERS);
    const BuzzData& p = Data->P[player];

    return program >= 1 && size_t(program) <= p.Manned.size()
           && IsCrewedProgram(p.Manned[program - 1]);
}


/**
 * The classic program (1 to 5) that serves as the pattern for the
 * crew positions and texts of a program: the program itself if it is one
 * of the classic ones, otherwise the classic program of the same crew
 * size (one man = 1, two = 2, three = 3, four = 5).
 */
int ProgramTemplate(int player, int program)
{
    assert(player >= 0 && player < NUM_PLAYERS);

    if (program >= 1 && program <= MANNED_PROGRAM_COUNT) {
        return program;
    }

    const BuzzData& p = Data->P[player];

    if (program < 1 || size_t(program) > p.Manned.size()) {
        return 1;
    }

    switch (CrewSize(p.Manned[program - 1])) {
    case 2:
        return 2;

    case 3:
        return 3;

    case 4:
        return 5;

    default:
        return 1;
    }
}


/**
 * Size the tables that hang on the hardware lists (Buy,
 * IntelHardwareTable, Crew, CrewCount) to the lists of the player.
 * Existing contents are kept; new entries are zero.
 */
void SizeHardwareTables(BuzzData& player)
{
    player.Buy.resize(4);
    player.IntelHardwareTable.resize(4);

    for (int c = 0; c < 4; c++) {
        const size_t n = HardwareList(player, c).size();
        player.Buy[c].resize(n, 0);
        player.IntelHardwareTable[c].resize(n, 0);
    }

    // Rows by program number (see CrewRowCount()); row 0 is unused.
    const size_t rows = size_t(CrewRowCount(player));
    std::array<int8_t, MAX_CREWS_IN_PROGRAM> zeroCount;
    zeroCount.fill(0);
    std::array<std::array<int8_t, ASTRONAUT_FLT_CREW_MAX + 1>,
        MAX_CREWS_IN_PROGRAM> zeroCrew;

    for (auto& c : zeroCrew) {
        c.fill(0);
    }

    player.CrewCount.resize(rows, zeroCount);
    player.Crew.resize(rows, zeroCrew);
}


/**
 * The catalog entry of the program at a position of a player's list.
 * Without a game state (or with empty lists) the lists of the default
 * (CLASSIC) scenario define the positions.
 *
 * \return  nullptr if the position does not exist.
 */
const HardwareEntry* HardwareEntryAt(int player, int equipmentIndex, int unit)
{
    assert(player >= 0 && player < NUM_PLAYERS);
    CheckCategory(equipmentIndex);

    if (Data == nullptr
        || HardwareList(Data->P[player], equipmentIndex).empty()) {
        const std::vector<int>& list =
            GetScenario(DefaultScenarioId()).list(player, equipmentIndex);

        if (unit < 0 || size_t(unit) >= list.size()) {
            return nullptr;
        }

        return GetHardwareCatalog().At(list[unit]);
    }

    const std::vector<Equipment>& list =
        HardwareList(Data->P[player], equipmentIndex);

    if (unit < 0 || size_t(unit) >= list.size()) {
        return nullptr;
    }

    return CatalogEntryForEquipment(list[unit]);
}


/**
 * Check that the hardware lists and tables of a game state are consistent
 * with the hardware catalog and the scenario of the state (used for loaded
 * save games).
 *
 * \throws std::out_of_range  if an entry is not in the catalog, is of the
 *   wrong side or category, or a table has the wrong size.
 * \throws std::runtime_error  if the scenario is unknown.
 */
void ValidateHardwareState(const Players& data)
{
    const HardwareCatalog& catalog = GetHardwareCatalog();
    ScenarioOf(data);  // throws for an unknown scenario

    for (int plr = 0; plr < NUM_PLAYERS; plr++) {
        const BuzzData& p = data.P[plr];

        for (int c = PROBE_HARDWARE; c <= MISC_HARDWARE; c++) {
            const std::vector<Equipment>& list = HardwareList(p, c);

            if (list.empty() || list.size() > 100) {
                throw std::out_of_range("hardware list has an invalid size");
            }

            for (const Equipment& e : list) {
                const HardwareEntry* entry = catalog.At(e.CatalogIndex);

                if (entry == nullptr || entry->player != plr
                    || entry->categoryIndex() != c) {
                    throw std::out_of_range(
                        "hardware program does not fit the catalog");
                }
            }

            if (p.Buy.size() != 4 || p.Buy[c].size() != list.size()
                || p.IntelHardwareTable.size() < 4
                || p.IntelHardwareTable[c].size() < list.size()) {
                throw std::out_of_range("hardware table has the wrong size");
            }
        }

        const size_t rows = size_t(CrewRowCount(p));

        if (p.Crew.size() != rows || p.CrewCount.size() != rows) {
            throw std::out_of_range("crew table has the wrong size");
        }

        // Program numbers (Manned index + 1) must exist in the list.
        const int programs = int(p.Manned.size());
        bool ok = true;

        for (int i = 0; i < p.AstroCount; i++) {
            ok = ok && p.Pool[i].Assign >= 0 && p.Pool[i].Assign <= programs;
        }

        for (int i = 0; i < MAX_MISSIONS; i++) {
            ok = ok && p.Mission[i].Prog >= 0 && p.Mission[i].Prog <= programs
                 && p.Future[i].Prog >= 0 && p.Future[i].Prog <= programs;
        }

        if (!ok) {
            throw std::out_of_range("program number is not in the list");
        }
    }
}


/**
 * Whether the research and purchase screens offer a program: all but the
 * ones the catalog marks as not researchable (the photo reconnaissance
 * and, for the USA, the Kicker C that only the USSR has).
 */
bool IsResearchable(const Equipment& program)
{
    const HardwareEntry* e = CatalogEntryForEquipment(program);
    return e != nullptr && e->researchable;
}


/**
 * Availability of a catalog entry at a point in time (catalog fields
 * available_from and obsolete_from; not set means no limit).
 */
HardwareAvailability AvailabilityAt(const HardwareEntry& entry, int year,
                                    int season)
{
    const int now = year * 2 + season;

    if (entry.availableFrom.isSet() && now < entry.availableFrom.ordinal()) {
        return HardwareAvailability::NotYet;
    }

    if (entry.obsoleteFrom.isSet() && now >= entry.obsoleteFrom.ordinal()) {
        return HardwareAvailability::Obsolete;
    }

    return HardwareAvailability::Available;
}


/** True if all programs the entry requires are started on this side. */
bool RequirementsMet(const BuzzData& player, const HardwareEntry& entry)
{
    if (entry.requiredPrograms.empty()) {
        return true;
    }

    const HardwareCatalog& catalog = GetHardwareCatalog();

    for (const std::string& id : entry.requiredPrograms) {
        const int catalogIndex = catalog.IndexOf(id);
        bool started = false;

        for (int c = PROBE_HARDWARE; c <= MISC_HARDWARE && !started; c++) {
            for (const Equipment& e : HardwareList(player, c)) {
                if (e.CatalogIndex == catalogIndex && e.Num >= 0) {
                    started = true;
                    break;
                }
            }
        }

        if (!started) {
            return false;
        }
    }

    return true;
}


/**
 * Whether the research and purchase screens offer a program now: it is
 * researchable, available at the current date, not obsolete and its
 * required programs are started.  Units of obsolete hardware that are
 * already in stock stay usable (VAB), they are only not offered here.
 */
bool IsOffered(const BuzzData& player, const Equipment& program)
{
    const HardwareEntry* e = CatalogEntryForEquipment(program);
    return e != nullptr && e->researchable
           && IsAvailableNow(player, program);
}


/**
 * Whether a program may be bought or researched now: available at the
 * current date, not obsolete, required programs started (the dates of
 * the catalog entry; no limits: always).
 */
bool IsAvailableNow(const BuzzData& player, const Equipment& program)
{
    const HardwareEntry* e = CatalogEntryForEquipment(program);

    if (e == nullptr) {
        return true;
    }

    if (Data != nullptr
        && AvailabilityAt(*e, Data->Year, Data->Season)
        != HardwareAvailability::Available) {
        return false;
    }

    return RequirementsMet(player, *e);
}


/** True if the category has a program the screens offer. */
bool HasOfferedUnit(const BuzzData& player, int equipmentIndex)
{
    for (const Equipment& e : HardwareList(player, equipmentIndex)) {
        if (IsOffered(player, e)) {
            return true;
        }
    }

    return false;
}


/**
 * The first program of a category the research and purchase screens offer.
 * 0 if the list has none.
 */
int FirstResearchableUnit(const BuzzData& player, int equipmentIndex)
{
    const std::vector<Equipment>& list = HardwareList(player, equipmentIndex);

    for (size_t i = 0; i < list.size(); i++) {
        if (IsOffered(player, list[i])) {
            return int(i);
        }
    }

    return 0;
}


/**
 * Whether a rocket may fly a mission, by the reach of its catalog entry:
 * a suborbital rocket only flies the suborbital missions, a rocket that
 * does not reach beyond Earth orbit only flies missions in the LEO
 * region (unless the cheat option allows it).  A rocket without reach
 * is not limited.
 */
bool RocketReachAllows(const HardwareEntry& rocket, int missionCode,
                       bool beyondOrbitCheat)
{
    if (rocket.reach.empty() || missionCode == Mission_None) {
        return true;
    }

    if (rocket.reach == "suborbital") {
        return missionCode == Mission_SubOrbital
               || missionCode == Mission_U_SubOrbital;
    }

    if (!IsLEORegion(missionCode) && !beyondOrbitCheat) {
        return rocket.reach == "translunar"
               || rocket.reach == "interplanetary";
    }

    return true;
}


/** The target body a probe mission is flown to; "" if it has none. */
std::string MissionTarget(int missionCode)
{
    switch (missionCode) {
    case Mission_Orbital_Satellite: return "earth";

    case Mission_LunarFlyby:
    case Mission_Lunar_Probe:       return "moon";

    case Mission_VenusFlyby:        return "venus";

    case Mission_MarsFlyby:         return "mars";

    case Mission_MercuryFlyby:      return "mercury";

    case Mission_JupiterFlyby:      return "jupiter";

    case Mission_SaturnFlyby:       return "saturn";

    default:                        return "";
    }
}


/**
 * Whether a probe may be used for a mission: the probe's targets (catalog)
 * must include the mission's target.  A probe without targets, or a
 * mission without target, is not limited.
 */
bool ProbeMatchesMission(const HardwareEntry& probe, int missionCode)
{
    const std::string target = MissionTarget(missionCode);

    if (target.empty() || probe.targets.empty()) {
        return true;
    }

    return std::find(probe.targets.begin(), probe.targets.end(), target)
           != probe.targets.end();
}


/**
 * Whether the player has a probe for a mission that needs one (satellite,
 * lunar flyby/landing, planetary flybys): a program of the role the mission
 * uses whose targets include the mission's target.
 */
bool MissionOffered(int player, int missionCode)
{
    if (missionCode == Mission_HighAltitude) {
        // Needs a started airframe program that is offered now.
        // Not offered if mission_extra.json (type 62) was not found
        if (Data == nullptr
            || int(AllMissionData().size()) <= Mission_HighAltitude) {
            return false;
        }

        for (const Equipment& e : Data->P[player].Manned) {
            if (e.Num >= 0 && IsAirLaunch(e) && IsOffered(Data->P[player], e)) {
                return true;
            }
        }

        return false;
    }

    if (Data == nullptr || missionCode <= Mission_None
        || HardwareList(Data->P[player], PROBE_HARDWARE).empty()) {
        return true;
    }

    const mStr plan = GetMissionPlan(missionCode);
    HardwareRole role;

    if (plan.mVab[0] == 0x20 && missionCode == Mission_Orbital_Satellite) {
        role = HardwareRole::OrbitalProbe;
    } else if (plan.mVab[0] == 0x04) {
        role = HardwareRole::InterplanetaryProbe;
    } else if (plan.mVab[0] == 0x02) {
        role = HardwareRole::LunarProbe;
    } else {
        return true;
    }

    for (int unit : HardwareIndicesByRole(player, role)) {
        const HardwareEntry* e = HardwareEntryAt(player, PROBE_HARDWARE, unit);

        if (e != nullptr && ProbeMatchesMission(*e, missionCode)) {
            return true;
        }
    }

    return false;
}


/**
 * Category and unit the research and purchase screens show first: the
 * first category (probes, rockets, capsules, misc) that offers a program.
 */
void FirstOfferedUnit(const BuzzData& player, int& equipmentIndex, int& unit)
{
    for (int c = PROBE_HARDWARE; c <= MISC_HARDWARE; c++) {
        if (HasOfferedUnit(player, c)) {
            equipmentIndex = c;
            unit = FirstResearchableUnit(player, c);
            return;
        }
    }

    equipmentIndex = PROBE_HARDWARE;
    unit = 0;
}


/**
 * The next (step > 0) or previous (step < 0) program of a category the
 * research and purchase screens offer, wrapping around the list.  The
 * list is the player's real list, so programs of a scenario beyond the
 * classic ones are reached too.
 *
 * \param unit  the current position in the list.
 * \return  the new position; the same one if no other program qualifies.
 */
int CycleResearchableUnit(const BuzzData& player, int equipmentIndex,
                          int unit, int step)
{
    const std::vector<Equipment>& list = HardwareList(player, equipmentIndex);
    const int n = int(list.size());

    if (n == 0) {
        return 0;
    }

    const int dir = step < 0 ? -1 : 1;
    int i = unit;

    for (int k = 0; k < n; k++) {
        i = ((i + dir) % n + n) % n;

        if (IsOffered(player, list[i])) {
            return i;
        }
    }

    return unit;
}


/**
 * Position in the player's list (of the entry's category) of the program
 * of a catalog entry, -1 if the player does not have it.
 */
int HardwareListIndex(int player, const HardwareEntry& entry)
{
    assert(player >= 0 && player < NUM_PLAYERS);
    const int catalogIndex = GetHardwareCatalog().IndexOf(entry.id);

    for (int c = 0; c < 4; c++) {
        const std::vector<Equipment>& list =
            HardwareList(Data->P[player], c);

        for (size_t i = 0; i < list.size(); i++) {
            if (list[i].CatalogIndex == catalogIndex) {
                return int(i);
            }
        }
    }

    return -1;
}


/**
 * Positions in the player's hardware lists of all programs with a role,
 * in list order.  The programs may be in any category (e.g. probes in
 * Probe, docking module and kickers in Misc).
 */
std::vector<int> HardwareIndicesByRole(int player, HardwareRole role)
{
    assert(player >= 0 && player < NUM_PLAYERS);
    std::vector<int> result;

    for (int c = PROBE_HARDWARE; c <= MISC_HARDWARE; c++) {
        const std::vector<Equipment>& list =
            HardwareList(Data->P[player], c);

        for (size_t i = 0; i < list.size(); i++) {
            if (HasRole(list[i], role)) {
                result.push_back(int(i));
            }
        }

        if (!result.empty()) {
            break;  // a role lives in one category
        }
    }

    return result;
}


/** The first program with a role in the player's lists, -1 if none. */
int HardwareIndexByRole(int player, HardwareRole role)
{
    const std::vector<int> all = HardwareIndicesByRole(player, role);
    return all.empty() ? -1 : all.front();
}


/**
 * The first program with a role in the player's lists.  A player without
 * such a program (a scenario may leave it out) gets a placeholder that
 * reads as "not started" (Num -1); writes to it are lost.
 */
Equipment& ProgramByRole(int player, HardwareRole role)
{
    static Equipment none;
    assert(player >= 0 && player < NUM_PLAYERS);

    for (int c = PROBE_HARDWARE; c <= MISC_HARDWARE; c++) {
        for (Equipment& e : HardwareList(Data->P[player], c)) {
            if (HasRole(e, role)) {
                return e;
            }
        }
    }

    none = Equipment{};
    none.Num = -1;  // not started
    return none;
}


/** Misc index of the docking module of the player (-1 if there is none). */
int DockingModuleIndex(int player)
{
    return HardwareIndexByRole(player, HardwareRole::DockingModule);
}


/** Rocket index of the boosters of the player (-1 if there is none). */
int BoosterIndex(int player)
{
    return HardwareIndexByRole(player, HardwareRole::Booster);
}


/** Misc index of the EVA suits of the player (-1 if there is none). */
int EvaSuitsIndex(int player)
{
    return HardwareIndexByRole(player, HardwareRole::Eva);
}


/**
 * Put the hardware of a mission into the "nothing assigned" state: every
 * slot -1, no docking module, no boosters.  A mission with a launch
 * vehicle (HasLaunchVehicle()) has its hardware assigned.
 */
void ClearMissionHardware(MissionType& mission)
{
    for (int8_t& h : mission.Hard) {
        h = -1;
    }

    mission.DockingModule = -1;
    mission.Booster = false;
    mission.AirLaunch = false;
}


/** Whether a rocket (and with it the payload) is assigned to a mission. */
bool HasLaunchVehicle(const MissionType& mission)
{
    return mission.Hard[Mission_Rocket] >= 0 || mission.AirLaunch;
}


/**
 * The hardware program of one slot of a mission.
 *
 * \param slot  Mission_Capsule .. Mission_EVA; Mission_Probe_DM gives the
 *   probe, or the docking module if the mission has no probe.
 * \return  nullptr if the slot is empty.
 */
Equipment* MissionEquipment(int player, const MissionType& mission,
                            MissionHardwareType slot)
{
    assert(player >= 0 && player < NUM_PLAYERS);
    BuzzData& p = Data->P[player];
    const int index = (slot <= Mission_EVA) ? mission.Hard[slot] : -1;
    auto at = [](std::vector<Equipment>& list, int i) -> Equipment* {
        return (i >= 0 && size_t(i) < list.size()) ? &list[i] : nullptr;
    };

    switch (slot) {
    case Mission_Capsule:
    case Mission_LM:
        return at(p.Manned, index);

    case Mission_Kicker:
    case Mission_EVA:
        return at(p.Misc, index);

    case Mission_Probe_DM:
        if (index >= 0) {
            return at(p.Probe, index);
        }

        return at(p.Misc, mission.DockingModule);

    case Mission_PrimaryBooster:
        return at(p.Rocket, index);

    case Mission_SecondaryBooster:
        return mission.Booster ? at(p.Rocket, BoosterIndex(player)) : nullptr;

    default:
        return nullptr;
    }
}


/**
 * Slot (0 to 4) of the mission history image set that shows a capsule: the
 * image of the capsule's catalog entry (images.mhist), else its list
 * position for the classic programs, else the first.  The images exist for
 * five capsules per side only.
 */
int CapsuleImageSlot(int player, int mannedIndex)
{
    const HardwareEntry* e = HardwareEntryAt(player, MANNED_HARDWARE,
                                             mannedIndex);

    if (e != nullptr && e->images.mhist >= 7 + 8 * player
        && e->images.mhist <= 11 + 8 * player) {
        return e->images.mhist - (7 + 8 * player);
    }

    return (mannedIndex >= 0 && mannedIndex < MANNED_PROGRAM_COUNT)
           ? mannedIndex : 0;
}


/**
 * The mission history icon file (images.mhist) of a program, resolved like
 * all catalog images (placeholder if missing); "" if the position holds no
 * catalog program.
 */
std::string HardwareIconFile(int player, int category, int unit)
{
    const HardwareEntry* e = HardwareEntryAt(player, category, unit);

    if (e == nullptr || e->images.mhistFile.empty()) {
        return std::string();
    }

    return HardwareImageFile(*e, ImageKind::Mhist);
}


/**
 * Which of the three classic probe images (orbital 0, interplanetary 1,
 * lunar 2) shows a probe, per its role; -1 for no probe or a probe without
 * such a role.  The mission history images exist for these three only.
 */
int ProbeImageSlot(int player, int probeIndex)
{
    if (probeIndex < 0) {
        return -1;
    }

    const HardwareEntry* e = HardwareEntryAt(player, PROBE_HARDWARE, probeIndex);

    if (e == nullptr) {
        return -1;
    }

    switch (e->role) {
    case HardwareRole::OrbitalProbe:
        return 0;

    case HardwareRole::InterplanetaryProbe:
        return 1;

    case HardwareRole::LunarProbe:
        return 2;

    default:
        return -1;
    }
}


/**
 * Convert a program number (1 to 5, as used by the Manned program
 * hardware selection: Mercury/Vostok = 1 ... ) to an index into the
 * Manned array (0 to 4).
 */
int ProgramToMannedIndex(int program)
{
    return program - 1;
}


/** Inverse of ProgramToMannedIndex(). */
int MannedIndexToProgram(int mannedIndex)
{
    return mannedIndex + 1;
}


/**
 * Which capsule/minishuttle programs may fly a mission, ignoring whether
 * they have been purchased.
 *
 * The limits come from the hardware catalog (max_future_duration,
 * max_plan_days, max_min_equipment, reach, can_dock, direct_ascent,
 * soyuz_ll).  Before the catalog the two selection screens of crew.cpp
 * (HardRequest/SecondHard) used slightly different limits; they are
 * unified to the more generous (manned) rule.
 *
 * \param plr  0 for the USA, 1 for the USSR.
 * \param missionCode  the mission per MissionValues (mStr.Index).
 * \param futureDuration  Future[pad].Duration of the planned mission.
 * \return  one flag per position of the Manned list: true for each
 *          capsule, minishuttle or spaceplane that is suitable (landers
 *          are never suitable).
 */
std::vector<bool>
CapsuleEligibility(int plr, int missionCode, int futureDuration)
{
    const int count = (Data != nullptr
                       && !HardwareList(Data->P[plr], MANNED_HARDWARE).empty())
                      ? HardwareCount(plr, MANNED_HARDWARE)
                      : HardwareCount(MANNED_HARDWARE);
    std::vector<bool> ok(count, false);

    const mStr plan = GetMissionPlan(missionCode);

    // Capsules of this side that can fly the Soyuz lunar landing.
    bool sideHasSoyuzLL = false;

    for (int i = 0; i < count; i++) {
        const HardwareEntry* e = HardwareEntryAt(plr, MANNED_HARDWARE, i);

        if (e != nullptr && e->soyuzLL) {
            sideHasSoyuzLL = true;
        }
    }

    for (int i = 0; i < count; i++) {
        const HardwareEntry* e = HardwareEntryAt(plr, MANNED_HARDWARE, i);

        if (e == nullptr || (e->role != HardwareRole::Capsule
                             && e->role != HardwareRole::Minishuttle
                             && e->role != HardwareRole::Spaceplane)) {
            continue;
        }

        bool allowed = true;

        // High-altitude flights are flown by air launched airframes only,
        // and these fly nothing else; an airframe in maintenance is not
        // available.
        if ((missionCode == Mission_HighAltitude) != (e->launchMode == "air_launch")) {
            allowed = false;
        }

        if (e->launchMode == "air_launch" && Data != nullptr
            && i < int(Data->P[plr].Manned.size())
            && Data->P[plr].Manned[i].Maintenance > 0) {
            allowed = false;
        }

        // Lunar missions need a capsule that reaches the Moon.
        if (plan.Lun == 1 && e->reach != "translunar"
            && e->reach != "interplanetary") {
            allowed = false;
        }

        // Docking missions need a capsule that can dock.
        if (plan.Doc == 1 && !e->canDock) {
            allowed = false;
        }

        if (e->maxMinEquipment >= 0 && plan.mEq > e->maxMinEquipment) {
            allowed = false;
        }

        if (e->maxPlanDays >= 0 && plan.Days > e->maxPlanDays) {
            allowed = false;
        }

        if (e->maxFutureDuration >= 0 && futureDuration > e->maxFutureDuration) {
            allowed = false;
        }

        // Only a direct ascent capsule can attempt a Direct Ascent
        // Lunar Landing.
        if (missionCode == Mission_DirectAscent_LL && !e->directAscent) {
            allowed = false;
        }

        // Only a Soyuz capsule may attempt a Soyuz Lunar Landing
        // (checked only for a side that has one: the USA has none).
        if (missionCode == Mission_Soyuz_LL && sideHasSoyuzLL && !e->soyuzLL) {
            allowed = false;
        }

        ok[i] = allowed;
    }

    return ok;
}


namespace
{

const HardwareEntry& CatalogEntry(const Equipment& program)
{
    const HardwareEntry* entry = CatalogEntryForEquipment(program);

    if (entry == nullptr) {
        throw std::invalid_argument(
            "Error in function HardwareType: "
            "program's hardware index is not recognized.");
    }

    return *entry;
}

} // namespace


/**
 * Check the crew capacity for a Capsule/Minishuttle or Lunar Module.
 *
 * \param program  a Manned hardware program.
 * \return  number of crew allowed/required (0 if unmanned).
 */
int CrewSize(const Equipment &program)
{
    // Throws std::invalid_argument for unrecognized hardware, like
    // HardwareType().
    const HardwareEntry& entry = CatalogEntry(program);
    return entry.crew;
}


/**
 * The mission slot (capsule, kicker, ...) a hardware program fills.
 *
 * \param program  a hardware program from the catalog.
 * \throws std::invalid_argument  if the program is not in the catalog.
 */
MissionHardwareType HardwareType(const Equipment &program)
{
    return CatalogEntry(program).missionType();
}


/**
 * Accessor for the player hardware programs.
 *
 * \param player  0 for the USA, 1 for the USSR
 * \param type    which category of hardware program, per EquipmentIndex
 * \param program the index of the hardware program, per the relevant
 *        Equip<type>Index enum
 */
Equipment &HardwareProgram(int player, int type, int program)
{
    assert(player >= 0 && player < NUM_PLAYERS);
    assert(type >= 0 && type < 4);
    std::vector<Equipment>& list = HardwareList(Data->P[player], type);
    assert(program >= 0 && size_t(program) < list.size());
    return list.at(program);
}


/**
 * Calculates the safety rating for a rocket with boosters attachment.
 *
 * \param safetyRocket  The rocket program's Safety factor.
 * \param safetyBooster  The booster program's Safety factor.
 * \return  the Safety test value for the rocket/booster combination.
 */
int RocketBoosterSafety(int safetyRocket, int safetyBooster)
{
    if (options.boosterSafety == 0) {
        return ((safetyRocket * safetyBooster) / 100);
    }

    if (options.boosterSafety == 1) {
        return (MIN(safetyRocket, safetyBooster));
    } else {
        return ((safetyRocket + safetyBooster) / 2);
    }
}
int RocketMaxRD(int MaxRDRocket, int MaxRDBooster)
{
    if (options.boosterSafety == 0) {
        return ((MaxRDRocket * MaxRDBooster) / 100);
    }

    if (options.boosterSafety == 1) {
        return (MIN(MaxRDRocket, MaxRDBooster));
    } else {
        return ((MaxRDRocket + MaxRDBooster) / 2);
    }
}


namespace
{

/** Safety of the program with the given catalog id, for a player. */
int SafetyOf(int plr, const std::string& id)
{
    const int index = GetHardwareCatalog().IndexOf(id);

    if (index < 0) {
        throw std::invalid_argument("tech transfer: unknown program " + id);
    }

    for (int c = 0; c < 4; c++) {
        for (const Equipment& e : HardwareList(Data->P[plr], c)) {
            if (e.CatalogIndex == index) {
                return e.Safety;
            }
        }
    }

    // The scenario does not have this program: it contributes nothing.
    return 0;
}

/** All groups of a rule hold: some program of each group is at_least. */
bool RuleHolds(int plr, const TechTransferRule& rule)
{
    for (const auto& group : rule.when) {
        bool any = false;

        for (const std::string& id : group) {
            if (SafetyOf(plr, id) >= rule.atLeast) {
                any = true;
                break;
            }
        }

        if (!any) {
            return false;
        }
    }

    return true;
}

/** Safety of a new program computed by the gradual formula. */
int GradualTransfer(int plr, const TechTransfer& tt)
{
    float acc = 0.0f;

    for (const TechTransferStep& st : tt.steps) {
        switch (st.op) {
        case TechTransferStep::Op::Cap:
            if (acc > st.capMax) {
                acc = st.capTo;
            }

            break;

        case TechTransferStep::Op::Set: {
            const int n = SafetyOf(plr, st.from);

            if (n > st.above
                && (st.greaterThan.empty() || n > SafetyOf(plr, st.greaterThan))) {
                acc = (float)(n - st.offset) / (float)st.divisor;
            }

            break;
        }

        case TechTransferStep::Op::Max: {
            const int n = SafetyOf(plr, st.from);

            if (n <= st.above) {
                break;
            }

            const double cmp = st.compareDivisor > 0.0 ? st.compareDivisor
                               : st.divisor;
            const bool greater = st.compareDouble
                                 ? (double)(n - st.offset) / cmp > (double)acc
                                 : (float)(n - st.offset) / (float)cmp > acc;

            if (greater) {
                acc = (float)(n - st.offset) / (float)st.divisor;
            }

            break;
        }
        }
    }

    return (int)(tt.base + acc);
}

} // namespace


/**
 * Set the starting Safety (and Base) of a program that has just been
 * started, from the Safety of related programs, per the catalog's
 * tech_transfer data.
 *
 * \param plr  0 for the USA, 1 for the USSR.
 * \param category  the EquipmentIndex (PROBE_HARDWARE, etc.)
 * \param unit  the program index within the category.
 * \param mode  the player's gradual formula or the AI's threshold rules.
 *   Programs without data for the mode keep their Safety.
 */
void ApplyTechTransfer(int plr, int category, int unit, TechTransferMode mode)
{
    Equipment& program = HardwareProgram(plr, category, unit);
    const HardwareEntry* entry = CatalogEntryForEquipment(program);

    if (entry != nullptr) {
        const TechTransfer& tt = entry->techTransfer;
        // All inputs are read before the program's Safety is changed.
        int result = program.Safety;

        if (mode == TechTransferMode::Gradual) {
            if (tt.hasGradual) {
                result = GradualTransfer(plr, tt);

                for (const TechTransferRule& rule : tt.overrides) {
                    if (RuleHolds(plr, rule)) {
                        result = rule.safety;
                    }
                }
            }
        } else {
            for (const TechTransferRule& rule : tt.threshold) {
                if (RuleHolds(plr, rule)) {
                    result = rule.safety;
                }
            }
        }

        program.Safety = result;
    }

    program.Base = program.Safety;
}


/** Catalog entry of a program, or nullptr if it is not in the catalog. */
const HardwareEntry* HardwareInfo(const Equipment& program)
{
    return CatalogEntryForEquipment(program);
}


bool HasRole(const Equipment& program, HardwareRole role)
{
    const HardwareEntry* e = CatalogEntryForEquipment(program);
    return e != nullptr && e->role == role;
}


/** Whether the program is an orbital, lunar or interplanetary probe. */
bool IsProbe(const Equipment& program)
{
    const HardwareEntry* e = CatalogEntryForEquipment(program);
    return e != nullptr
           && (e->role == HardwareRole::OrbitalProbe
               || e->role == HardwareRole::LunarProbe
               || e->role == HardwareRole::InterplanetaryProbe);
}


/** Whether the program is the kicker used for unmanned probe missions. */
bool IsProbeKicker(const Equipment& program)
{
    const HardwareEntry* e = CatalogEntryForEquipment(program);
    return e != nullptr && e->role == HardwareRole::Kicker && e->probeKicker;
}


/** Whether the program is a capsule that flies direct ascent landings. */
bool IsDirectAscentCapsule(const Equipment& program)
{
    const HardwareEntry* e = CatalogEntryForEquipment(program);
    return e != nullptr && e->directAscent;
}


/** Whether the program is a capsule with a crew of one. */
bool IsAirLaunch(const Equipment& program)
{
    const HardwareEntry* e = CatalogEntryForEquipment(program);
    return e != nullptr && e->launchMode == "air_launch";
}


bool AirframeAvailable(const Equipment& program)
{
    return program.Num - program.Spok > 0 && program.Maintenance <= 0;
}


bool ConsumedOnFlight(const Equipment& program)
{
    const HardwareEntry* e = CatalogEntryForEquipment(program);
    return e == nullptr || e->consumedOnFlight;
}


void AirframeFlown(Equipment& program, bool partialFailure, bool destroyed)
{
    const HardwareEntry* e = CatalogEntryForEquipment(program);

    if (e == nullptr || e->consumedOnFlight) {
        return;
    }

    if (destroyed) {
        // Lost with the pilot: only now the airframe is consumed.
        if (program.Num > 0) {
            program.Num--;
        }

        program.FlightsUsed = 0;
        return;
    }

    program.FlightsUsed++;

    if (partialFailure) {
        program.Maintenance = 2;   // one turn without the airframe
    }

    if (e->lifetimeFlights > 0 && program.FlightsUsed >= e->lifetimeFlights) {
        // Retired; a replacement has to be bought.
        if (program.Num > 0) {
            program.Num--;
        }

        program.FlightsUsed = 0;
    }
}


bool AssembleAirLaunch(int plr, int pad)
{
    BuzzData& pData = Data->P[plr];
    MissionType& mission = pData.Mission[pad];

    if (mission.MissionCode != Mission_HighAltitude || mission.Prog < 1
        || size_t(mission.Prog) > pData.Manned.size()
        || !IsAirLaunch(pData.Manned[mission.Prog - 1])) {
        return false;
    }

    Equipment& airframe = pData.Manned[mission.Prog - 1];

    if (!AirframeAvailable(airframe)) {
        return false;
    }

    mission.Hard[Mission_Capsule] = mission.Prog - 1;
    mission.Hard[Mission_EVA] = -1;
    mission.AirLaunch = true;
    airframe.Spok++;
    return true;
}


int FlightsLeft(const Equipment& program)
{
    const HardwareEntry* e = CatalogEntryForEquipment(program);
    return (e == nullptr || e->lifetimeFlights <= 0) ? -1
           : e->lifetimeFlights - program.FlightsUsed;
}


bool IsOneManCapsule(const Equipment& program)
{
    const HardwareEntry* e = CatalogEntryForEquipment(program);
    return e != nullptr && e->role == HardwareRole::Capsule && e->crew == 1;
}


/**
 * Crew capacity of an astronaut program.
 *
 * \param program  0 for unassigned, otherwise the program number
 *   (Manned index + 1, see ProgramToMannedIndex()).
 */
int ProgramCrewCapacity(int program)
{
    if (program <= 0) {
        return 0;
    }

    // Crew sizes are the same for both sides; take the first player's.
    const HardwareEntry* e = HardwareEntryAt(0, MANNED_HARDWARE,
                                             ProgramToMannedIndex(program));
    return e == nullptr ? 0 : e->crew;
}


/**
 * True if one of the sequence keys (seq.json / fseq.json, format
 * "<3 digits><step letter><side U|S><anim id>...") belongs to the animation
 * id of a side.
 */
bool AnimIdHasClips(const std::vector<std::string>& sequenceKeys, int player,
                    const std::string& animId)
{
    const char side = (player == 0) ? 'U' : 'S';

    for (const std::string& key : sequenceKeys) {
        if (key.size() >= 7 && key[4] == side && key.compare(5, 2, animId) == 0) {
            return true;
        }
    }

    return false;
}


/**
 * The animation id written to the program (Equipment::ID): the entry's own
 * anim_id while the sequence files hold clips for it, else anim_fallback.
 */
std::string EffectiveAnimId(const HardwareEntry& entry)
{
    if (entry.animFallback.empty()) {
        return entry.animId;
    }

    if (Assets != nullptr) {
        std::vector<std::string> keys;

        for (const MissionSequenceKey& k : Assets->sSeq) {
            keys.push_back(k.MissionIdSequence);
        }

        for (const MissionSequenceKey& k : Assets->fSeq) {
            keys.push_back(k.MissionIdSequence);
        }

        if (AnimIdHasClips(keys, entry.player, entry.animId)) {
            return entry.animId;
        }
    }

    return entry.animFallback;
}


/**
 * Programs the AI treats like a classic program: additional programs (no
 * legacy slot) of the same role and crew size, mirrored by the AI's
 * purchases and research of the classic program.  Only the first classic
 * program of a role and crew size has twins, so each extra program is
 * bought once.  Empty in the classic scenario.
 *
 * \return  list positions of the twins.
 */
std::vector<int> AiExtraTwins(int plr, int category, int unit)
{
    std::vector<int> twins;
    const HardwareEntry* e = HardwareEntryAt(plr, category, unit);

    if (e == nullptr || e->legacyIdx < 0) {
        return twins;
    }

    for (int i = 0;; i++) {
        const HardwareEntry* x = HardwareEntryAt(plr, category, i);

        if (x == nullptr) {
            break;
        }

        if (x->role != e->role || x->crew != e->crew) {
            continue;
        }

        if (x->legacyIdx >= 0) {
            if (i < unit) {
                return std::vector<int>();   // not the first of its kind
            }
        } else if (x->researchable) {
            twins.push_back(i);
        }
    }

    return twins;
}
