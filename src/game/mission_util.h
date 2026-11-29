#ifndef MISSION_UTIL_H
#define MISSION_UTIL_H

#include <vector>

#include "data.h"

bool Equals(const MissionType& m1, const MissionType& m2);
const char* GetDurationParens(int duration);
/** The classic mission types (mission.json); the loaded list of all types
 *  (with those of mission_extra.json) is AllMissionData(). */
std::vector<mStr> GetMissionData();
const std::vector<mStr>& AllMissionData();
mStr GetMissionPlan(int code);
void DrawMissionName(int val, int posX, int posY, int len);
bool IsDocking(int mission);
bool IsDuration(int mission);
bool IsEVA(int mission);
bool IsJoint(int mission);
bool IsLEORegion(int mission);
bool IsLunarLanding(int mission);
bool IsLM(int mission);
bool IsManned(int mission);
bool MissionTimingOk(int mission, unsigned int year, unsigned int season);

#endif // MISSION_UTIL_H
