/*
    Mission templates (stage B2/B3): named presets on existing mission
    types.  See mission_template.h and doc/fork/spez-b2-b3.md.
*/

#include "mission_template.h"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <sstream>
#include <stdexcept>

#include <json/json.h>

#include "fs.h"
#include "mission_util.h"
#include "scenario.h"

extern std::vector<struct mStr> missionData;

namespace
{

[[noreturn]] void Fail(const std::string& id, const std::string& what)
{
    throw std::runtime_error("mission_templates.json: " + id + ": " + what);
}

std::string ReqString(const Json::Value& v, const char* key,
                      const std::string& id)
{
    if (!v.isMember(key) || !v[key].isString()) {
        Fail(id, std::string("missing or invalid string '") + key + "'");
    }

    return v[key].asString();
}

int MissionCodeOf(const std::string& base, const std::string& id)
{
    if (missionData.empty()) {
        GetMissionData();
    }

    for (const mStr& m : missionData) {
        if (m.Name == base) {
            return m.Index;
        }
    }

    Fail(id, "unknown base_mission '" + base + "'");
}

MissionTemplate ParseTemplate(const Json::Value& v)
{
    MissionTemplate t;
    t.id = v.isMember("id") && v["id"].isString() ? v["id"].asString() : "?";

    if (t.id == "?" || t.id.empty()) {
        Fail("?", "template without id");
    }

    t.name = ReqString(v, "name", t.id);

    if (t.name.empty() || t.name.size() > size_t(MAX_TEMPLATE_NAME)) {
        Fail(t.id, "name must have 1.." + std::to_string(MAX_TEMPLATE_NAME)
             + " characters");
    }

    t.description = ReqString(v, "description", t.id);

    if (t.description.size() > size_t(MAX_TEMPLATE_TEXT)) {
        Fail(t.id, "description is too long");
    }

    if (!v.isMember("date") || !v["date"].isObject()
        || !v["date"]["year"].isInt()) {
        Fail(t.id, "date needs a year");
    }

    t.year = v["date"]["year"].asInt();
    t.month = v["date"].get("month", 0).asInt();

    if (t.year < 1900 || t.year > 2000 || t.month < 0 || t.month > 12) {
        Fail(t.id, "bad date");
    }

    t.baseName = ReqString(v, "base_mission", t.id);
    t.baseMission = MissionCodeOf(t.baseName, t.id);

    if (v.isMember("duration_level")) {
        const std::string d = ReqString(v, "duration_level", t.id);

        if (d.size() != 1 || d[0] < 'A' || d[0] > 'F') {
            Fail(t.id, "duration_level must be A..F");
        }

        if (!missionData[t.baseMission].Dur) {
            Fail(t.id, "duration_level needs a duration mission");
        }

        t.durationLevel = d[0];
    }

    t.crew = v.get("crew", 0).asInt();

    if (t.crew < 0 || t.crew > 4) {
        Fail(t.id, "bad crew");
    }

    if (v.isMember("requires")) {
        if (!v["requires"].isArray()) {
            Fail(t.id, "'requires' must be an array");
        }

        for (const Json::Value& r : v["requires"]) {
            if (!r.isString()) {
                Fail(t.id, "'requires' holds a non-string");
            }

            t.requiredHardware.push_back(r.asString());
        }
    }

    const std::string status = ReqString(v, "status", t.id);

    if (status != "flown" && status != "unflown") {
        Fail(t.id, "status must be flown or unflown");
    }

    t.flown = (status == "flown");

    if (v.isMember("bonus")) {
        const Json::Value& b = v["bonus"];

        if (!b.isObject() || !b["prestige"].isInt()
            || b["prestige"].asInt() < 0 || b["prestige"].asInt() > 5) {
            Fail(t.id, "bad bonus");
        }

        if (t.month == 0 || !t.flown) {
            Fail(t.id, "a bonus needs a flown mission with a known month");
        }

        t.bonusPrestige = b["prestige"].asInt();
        t.bonusMonths = b.get("within_months", 6).asInt();

        if (t.bonusMonths < 0 || t.bonusMonths > 12) {
            Fail(t.id, "bad bonus window");
        }
    }

    if (v.isMember("goal")) {
        t.goal = ReqString(v, "goal", t.id);

        if (t.goal != "above_100km") {
            Fail(t.id, "unknown goal '" + t.goal + "'");
        }
    }

    if (v.isMember("scenarios")) {
        for (const Json::Value& s : v["scenarios"]) {
            t.scenarios.push_back(s.asString());
        }
    }

    return t;
}

std::unique_ptr<MissionTemplates> g_templates;

}  // namespace


MissionTemplates MissionTemplates::FromJsonText(const std::string& text)
{
    Json::Value doc;
    Json::CharReaderBuilder builder;
    std::string errors;
    std::istringstream in(text);

    if (!Json::parseFromStream(builder, in, &doc, &errors)) {
        throw std::runtime_error("mission_templates.json: " + errors);
    }

    if (!doc.isObject() || !doc["templates"].isArray()) {
        throw std::runtime_error("mission_templates.json: no 'templates' array");
    }

    MissionTemplates result;

    for (const Json::Value& v : doc["templates"]) {
        MissionTemplate t = ParseTemplate(v);

        if (result.IndexOf(t.id) >= 0) {
            Fail(t.id, "duplicate id");
        }

        result.mTemplates.push_back(std::move(t));
    }

    return result;
}


int MissionTemplates::IndexOf(const std::string& id) const
{
    for (size_t i = 0; i < mTemplates.size(); i++) {
        if (mTemplates[i].id == id) {
            return int(i);
        }
    }

    return -1;
}


const MissionTemplates& GetMissionTemplates()
{
    if (!g_templates) {
        const std::string path = locate_file("mission_templates.json", FT_DATA);

        if (path.empty()) {
            throw std::runtime_error("mission_templates.json not found");
        }

        std::ifstream file(path);
        std::stringstream buffer;
        buffer << file.rdbuf();
        g_templates.reset(new MissionTemplates(
                              MissionTemplates::FromJsonText(buffer.str())));
    }

    return *g_templates;
}


void ResetMissionTemplates()
{
    g_templates.reset();
}


const MissionTemplate* TemplateOf(int templateField)
{
    if (templateField <= 0) {
        return nullptr;
    }

    try {
        const auto& all = GetMissionTemplates().all();
        return size_t(templateField) <= all.size() ? &all[templateField - 1]
               : nullptr;
    } catch (const std::exception&) {
        return nullptr;
    }
}


int TemplateFieldOf(const std::string& id)
{
    try {
        return GetMissionTemplates().IndexOf(id) + 1;
    } catch (const std::exception&) {
        return 0;
    }
}


std::vector<int> TemplatesForScenario(const std::string& scenarioId,
                                      int missionCode)
{
    std::vector<int> result;

    try {
        const Scenario& scenario = GetScenario(scenarioId);
        const auto& all = GetMissionTemplates().all();

        for (size_t i = 0; i < all.size(); i++) {
            const MissionTemplate& t = all[i];

            if (t.baseMission != missionCode || !scenario.offersTemplate(t.id)) {
                continue;
            }

            if (!t.scenarios.empty()
                && std::find(t.scenarios.begin(), t.scenarios.end(),
                             scenario.id()) == t.scenarios.end()) {
                continue;
            }

            result.push_back(int(i) + 1);
        }
    } catch (const std::exception&) {
        result.clear();
    }

    return result;
}


std::vector<int> TemplatesFor(const Players& data, int missionCode)
{
    return TemplatesForScenario(ScenarioOf(data).id(), missionCode);
}


int TemplateDurationValue(const MissionTemplate& t)
{
    return t.durationLevel == 0 ? 0 : t.durationLevel - 'A' + 1;
}


std::string TemplateDateText(const MissionTemplate& t)
{
    static const char* months[] = {
        "JAN", "FEB", "MAR", "APR", "MAY", "JUN",
        "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"
    };
    std::string s = std::to_string(t.year);

    if (t.month >= 1 && t.month <= 12) {
        s += std::string(" ") + months[t.month - 1];
    }

    s += t.flown ? " - FLOWN" : " - CANCELLED";
    return s;
}


bool TemplateBonusDue(const MissionTemplate& t, int launchYear, int launchMonth)
{
    if (t.bonusPrestige <= 0 || t.month < 1) {
        return false;
    }

    const int flight = (1900 + launchYear) * 12 + launchMonth;
    const int target = t.year * 12 + (t.month - 1);
    return std::abs(flight - target) <= t.bonusMonths;
}


int TemplateBonusPoints(int templateField, int launchYear, int launchMonth)
{
    const MissionTemplate* t = TemplateOf(templateField);
    return (t != nullptr && TemplateBonusDue(*t, launchYear, launchMonth))
           ? t->bonusPrestige : 0;
}


std::vector<std::string> WrapTemplateText(const std::string& text, size_t width)
{
    std::vector<std::string> lines;
    std::istringstream words(text);
    std::string word, line;

    while (words >> word) {
        if (!line.empty() && line.size() + 1 + word.size() > width) {
            lines.push_back(line);
            line.clear();
        }

        line += (line.empty() ? "" : " ") + word;
    }

    if (!line.empty()) {
        lines.push_back(line);
    }

    return lines;
}
