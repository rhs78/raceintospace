#ifndef MISSION_TEMPLATE_H
#define MISSION_TEMPLATE_H

/**
 * \file mission_template.h
 *
 * Named mission templates (stage B2/B3, doc/fork/spez-b2-b3.md).  A
 * template is a name, a short text and a preset on an existing mission
 * type: no new mission mechanics.  The templates are listed in
 * data/gamedata/mission_templates.json and offered in the scenarios that
 * list them (field "mission_templates" of the scenario).
 *
 * MissionType::Template holds 0 for "no template" and the position of the
 * template in the file plus one otherwise.
 */

#include <string>
#include <vector>

#include "data.h"

struct MissionTemplate {
    std::string id;             ///< e.g. "US.MR3"
    std::string name;           ///< shown in the game, at most 24 characters
    std::string description;    ///< English, at most MAX_TEMPLATE_TEXT characters
    int year = 0;               ///< full year, e.g. 1961
    int month = 0;              ///< 1..12, 0 if the date is not known
    std::string baseName;       ///< name of the base mission type
    int baseMission = 0;        ///< mission code of the base type
    char durationLevel = 0;     ///< 'A'..'F' or 0 (preset for duration missions)
    int crew = 0;
    std::vector<std::string> requiredHardware;   ///< catalog ids (informational)
    bool flown = true;          ///< historically flown or cancelled
    int bonusPrestige = 0;      ///< prestige for a successful flight near the date
    int bonusMonths = 6;        ///< window around the date (months)
    /**
     * Special goal of the flight ("above_100km": the apex step of the
     * high-altitude flight earns the prestige category above 100 km).
     */
    std::string goal;
    std::vector<std::string> scenarios;  ///< optional: only these scenarios
};

const int MAX_TEMPLATE_NAME = 24;
const int MAX_TEMPLATE_TEXT = 110;

/** The prestige category "first flight above 100 km" (stage B3). */
const int Prestige_AboveHundredKm = 28;

class MissionTemplates
{
public:
    /**
     * Parse and validate the content of mission_templates.json.
     * \throws std::runtime_error  on parse or validation errors.
     */
    static MissionTemplates FromJsonText(const std::string& text);

    const std::vector<MissionTemplate>& all() const { return mTemplates; }

    /** Position of a template by id, -1 if unknown. */
    int IndexOf(const std::string& id) const;

private:
    std::vector<MissionTemplate> mTemplates;
};

/**
 * The templates loaded from mission_templates.json (lazily, once).
 * \throws std::runtime_error  if the file is missing or invalid.
 */
const MissionTemplates& GetMissionTemplates();

/** Drop the cached templates (tests). */
void ResetMissionTemplates();

/** The template of MissionType::Template, nullptr for "none". */
const MissionTemplate* TemplateOf(int templateField);

/** The template field value (position + 1) of a template id, 0 if unknown. */
int TemplateFieldOf(const std::string& id);

/**
 * Template field values (position + 1) offered in the scenario of a game
 * state for a mission type, in file order.  Empty if the scenario lists
 * no templates (classic) or none for the type.
 */
std::vector<int> TemplatesFor(const Players& data, int missionCode);

/** Same for a scenario id. */
std::vector<int> TemplatesForScenario(const std::string& scenarioId,
                                      int missionCode);

/** Duration level (1..6) of a template letter, 0 if none. */
int TemplateDurationValue(const MissionTemplate& t);

/**
 * "1961 MAY - FLOWN" style line of a template: date (year, month if
 * known) and status.
 */
std::string TemplateDateText(const MissionTemplate& t);

/**
 * Does a flight of the template in the given game time earn its bonus?
 * \param launchYear   years since 1900.
 * \param launchMonth  0..11.
 */
bool TemplateBonusDue(const MissionTemplate& t, int launchYear, int launchMonth);

/**
 * Prestige bonus of a successful mission flown from a template near its
 * historical date (0 if none).
 */
int TemplateBonusPoints(int templateField, int launchYear, int launchMonth);

/** Break a text into lines of at most \p width characters (word wrap). */
std::vector<std::string> WrapTemplateText(const std::string& text, size_t width);

#endif // MISSION_TEMPLATE_H
