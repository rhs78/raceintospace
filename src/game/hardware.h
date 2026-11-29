#ifndef HARDWARE_H
#define HARDWARE_H

#include <array>
#include <string>
#include <vector>

#include "data.h"
#include "hardware_catalog.h"

/**
 * Number of hardware programs per category in the CLASSIC scenario.  Only
 * for code and tests that are specific to the classic hardware; other code
 * must use HardwareCount() (list sizes of the game state).
 */
const int PROBE_HW_COUNT = 3;
const int ROCKET_HW_COUNT = 5;   // includes the Boosters
const int MANNED_HW_COUNT = 7;   // includes the Lunar Modules
const int MISC_HW_COUNT = 6;

/**
 * Number of crewed programs (Manned[0..4] - capsules/minishuttle) in the
 * CLASSIC scenario.  See ProgramCount() for the general value.
 */
const int MANNED_PROGRAM_COUNT = 5;

int HardwareCount(int equipmentIndex);
int HardwareCount(int player, int equipmentIndex);
std::vector<Equipment>& HardwareList(BuzzData& player, int equipmentIndex);
const std::vector<Equipment>& HardwareList(const BuzzData& player,
                                           int equipmentIndex);
int ProgramCount(const BuzzData& player);
int ProgramCount(int player);
std::vector<int> CrewedPrograms(const BuzzData& player);
std::vector<int> CrewedPrograms(int player);
int CrewRowCount(const BuzzData& player);
bool IsProgramNumber(int player, int program);
int ProgramTemplate(int player, int program);
void SizeHardwareTables(BuzzData& player);
void ValidateHardwareState(const Players& data);
const HardwareEntry* HardwareEntryAt(int player, int equipmentIndex, int unit);
bool IsResearchable(const Equipment& program);
int FirstResearchableUnit(const BuzzData& player, int equipmentIndex);

/** Availability of a program at a date (catalog available_from, obsolete_from). */
enum class HardwareAvailability { NotYet, Available, Obsolete };
HardwareAvailability AvailabilityAt(const HardwareEntry& entry, int year,
                                    int season);
bool RequirementsMet(const BuzzData& player, const HardwareEntry& entry);
bool IsOffered(const BuzzData& player, const Equipment& program);
bool IsAvailableNow(const BuzzData& player, const Equipment& program);
bool HasOfferedUnit(const BuzzData& player, int equipmentIndex);
void FirstOfferedUnit(const BuzzData& player, int& equipmentIndex, int& unit);

// Reach of rockets and targets of probes (stage B1).
bool RocketReachAllows(const HardwareEntry& rocket, int missionCode,
                       bool beyondOrbitCheat = false);
std::string MissionTarget(int missionCode);
bool ProbeMatchesMission(const HardwareEntry& probe, int missionCode);
bool MissionOffered(int player, int missionCode);
int CycleResearchableUnit(const BuzzData& player, int equipmentIndex,
                          int unit, int step);
int HardwareListIndex(int player, const HardwareEntry& entry);

// Mission hardware (stage 4d): list positions, no encodings.
std::vector<int> HardwareIndicesByRole(int player, HardwareRole role);
int HardwareIndexByRole(int player, HardwareRole role);
Equipment& ProgramByRole(int player, HardwareRole role);
int DockingModuleIndex(int player);
int BoosterIndex(int player);
int EvaSuitsIndex(int player);
void ClearMissionHardware(MissionType& mission);
bool HasLaunchVehicle(const MissionType& mission);
Equipment* MissionEquipment(int player, const MissionType& mission,
                            MissionHardwareType slot);
int ProbeImageSlot(int player, int probeIndex);

/** Extra programs the AI buys and researches along with a classic one. */
std::vector<int> AiExtraTwins(int plr, int category, int unit);

/** True if the sequence keys (seq/fseq) hold clips for an animation id. */
bool AnimIdHasClips(const std::vector<std::string>& sequenceKeys, int player,
                    const std::string& animId);

/** Equipment::ID of a program: anim_id, or anim_fallback without own clips. */
std::string EffectiveAnimId(const HardwareEntry& entry);

/** Mission history icon file of a program ("" if none, see HardwareImageFile). */
std::string HardwareIconFile(int player, int category, int unit);
int CapsuleImageSlot(int player, int mannedIndex);
int ProgramToMannedIndex(int program);
int MannedIndexToProgram(int mannedIndex);

std::vector<bool>
CapsuleEligibility(int plr, int missionCode, int futureDuration);

/** Which technology transfer variant of the catalog to apply. */
enum class TechTransferMode {
    Gradual,   ///< the player's formula (rdplex.cpp BuyUnit)
    Threshold  ///< the AI's threshold rules (aipur.cpp GenPur)
};

void ApplyTechTransfer(int plr, int category, int unit,
                       TechTransferMode mode);

const HardwareEntry* HardwareInfo(const Equipment& program);
bool HasRole(const Equipment& program, HardwareRole role);
bool IsProbe(const Equipment& program);
bool IsProbeKicker(const Equipment& program);
bool IsDirectAscentCapsule(const Equipment& program);
bool IsOneManCapsule(const Equipment& program);

/** The program is dropped from a carrier plane (launch_mode air_launch). */
bool IsAirLaunch(const Equipment& program);

/** Is the Manned program an airframe that the player can plan now? */
bool AirframeAvailable(const Equipment& program);

/** False for reusable vehicles (minishuttles aside, e.g. the X-15). */
bool ConsumedOnFlight(const Equipment& program);

/**
 * Book a flight of a reusable airframe: count it, lock it for a turn after
 * a partial failure, retire it at the end of its life, consume it when it
 * is lost with the pilot.  No effect on consumed hardware.
 */
void AirframeFlown(Equipment& program, bool partialFailure, bool destroyed);

/**
 * Assemble a high-altitude flight on a pad: reserve the airframe of the
 * mission's program, no rocket.  The mission's hardware must be cleared.
 * \return false if the airframe is not available.
 */
bool AssembleAirLaunch(int plr, int pad);

/** Flights left until the airframe is retired, -1 if unlimited. */
int FlightsLeft(const Equipment& program);
int ProgramCrewCapacity(int program);

int CrewSize(const Equipment& program);
Equipment &HardwareProgram(int player, int type, int program);
MissionHardwareType HardwareType(const Equipment& program);
int RocketBoosterSafety(int safetyRocket, int safetyBooster);
int RocketMaxRD(int MaxRDRocket, int MaxRDBooster);

#endif // HARDWARE_H
