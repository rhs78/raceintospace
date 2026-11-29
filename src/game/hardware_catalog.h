#ifndef HARDWARE_CATALOG_H
#define HARDWARE_CATALOG_H

/**
 * \file hardware_catalog.h
 *
 * Descriptive hardware catalog (stage 4a), loaded from
 * data/gamedata/hardware.json.  See doc/fork/hardware-katalog.md.
 *
 * In this step the catalog only describes the 21 original programs per
 * side; game behaviour is unchanged.
 */

#include <map>
#include <string>
#include <vector>

#include "data.h"

/** Hardware role, replaces index checks in the game code. */
enum class HardwareRole {
    OrbitalProbe,
    LunarProbe,
    InterplanetaryProbe,
    Launcher,
    Booster,
    Capsule,
    Minishuttle,
    Lander,
    Kicker,
    Eva,
    DockingModule,
    PhotoRecon,
    // Schema extension of stage 4c: roles for later content (validation
    // only, no game mechanics yet).
    Spaceplane,   ///< winged vehicle, lands on a runway (manned category)
    LabModule,    ///< lab flown with a capsule (misc category)
    Station,      ///< long-lived object in orbit (misc category)
};

struct HardwareImages {
    std::string rd;             /**< research screen image */
    std::string liftoff;        /**< liftoff screen image */
    int vabSprite = -1;         /**< VabSprite index, -1 if none */
    int vabSpriteBoosters = -1; /**< VabSprite index with boosters, -1 if none */
    std::string aprog;          /**< astronaut program image, "" if none */
    int patchBase = -1;         /**< first patch image index, -1 if none */
    int mhist = -1;             /**< mission history image slot, -1 if none (JSON "mhist_slot") */

    // Image file names (stage 4f).  Every kind is resolved by file name,
    // see hardware_images.h.  "" means the entry names no file (placeholder).
    std::string vab;            /**< VAB sprite (rocket, probe, capsule ...) */
    std::string vabBoosters;    /**< VAB sprite of a rocket with boosters */
    std::string patch;          /**< mission patch template, "{n}" = patch number, "{n+K}" */
    std::string mhistFile;      /**< mission history image (JSON "mhist") */
    std::string intel;          /**< intelligence briefing image */
};

/** One step of the "gradual" technology transfer formula. */
struct TechTransferStep {
    enum class Op {
        Set,  ///< if value > above (and > greaterThan): tt = (value - offset) / divisor
        Max,  ///< if value > above and (value - offset) / compareDivisor > tt: tt = (value - offset) / divisor
        Cap   ///< if tt > capMax: tt = capTo
    };

    Op op = Op::Set;
    std::string from;         /**< id of the program whose Safety is read */
    std::string greaterThan;  /**< Set: value must also exceed this program's */
    int above = 0;
    int offset = 0;
    double divisor = 1.0;
    double compareDivisor = 0.0;    /**< Max: 0 means divisor */
    bool compareDouble = false;     /**< Max: compare in double precision */
    float capMax = 0.0f;
    float capTo = 0.0f;
};

/**
 * "When any program of every group has Safety >= atLeast, the result is
 * safety."  Groups are OR-ed inside, AND-ed between.
 */
struct TechTransferRule {
    std::vector<std::vector<std::string>> when;
    int atLeast = 75;
    int safety = 0;
};

/**
 * Starting safety of a program that is started when related programs
 * already exist.  Two variants exist: the player's gradual formula and
 * the AI's threshold rules.  Applied by ApplyTechTransfer() (hardware.cpp).
 */
struct TechTransfer {
    bool hasGradual = false;
    int base = 0;                           /**< Safety = base + tt */
    std::vector<TechTransferStep> steps;
    std::vector<TechTransferRule> overrides; /**< applied after, last match wins */
    std::vector<TechTransferRule> threshold; /**< AI: in order, last match wins */
};

/** A point in game time: year (years since 1900) and season (0 spring, 1 fall). */
struct HardwareDate {
    int year = -1;              ///< -1: not set
    int season = 0;

    bool isSet() const { return year >= 0; }
    /** Ordinal in half years, for comparisons. */
    int ordinal() const { return year * 2 + season; }
};

struct HardwareEntry {
    std::string id;             /**< e.g. "US.ATLAS" */
    std::string side;           /**< "US" or "SV" */
    int player = 0;             /**< 0 for US, 1 for SV */
    std::string category;       /**< probe, rocket, manned, misc */
    HardwareRole role = HardwareRole::Launcher;
    std::string name;           /**< default program name */
    std::string typeLabel;      /**< text shown after the name ("ROCKET") */
    bool labelReplacesName = false;
    int crew = 0;
    /** escape_tower, ejection_seats, none, ascent_stage; "" for unmanned. */
    std::string abortSystem;
    int unitWeight = 0;
    int maxPayload = 0;
    int durationDays = 0;
    char durationLevel = 0;     /**< 'A'..'F', 0 if not limited/applicable */
    // Capsule mission limits; -1 means no limit (see CapsuleEligibility()).
    int maxFutureDuration = -1;    /**< highest Future[].Duration level */
    int maxPlanDays = -1;          /**< highest mission plan Days level */
    int maxMinEquipment = -1;      /**< highest mStr::mEq of a mission */
    bool soyuzLL = false;          /**< may fly the Soyuz lunar landing */
    std::string reach;          /**< "" if not specified */
    bool canDock = false;
    bool directAscent = false;
    bool acceptsBoosters = false;
    bool landerNeedsDockingModule = false;
    std::vector<std::string> compatibleLanders;
    std::vector<std::string> compatibleKickers;
    /** Kickers offered for "capsule + kicker" missions (VAB code 0x81). */
    std::vector<std::string> kickersWithCapsule;
    /** Kickers offered on the second pad of joint missions (VAB 0x89). */
    std::vector<std::string> kickersSecondPad;
    bool probeKicker = false;       /**< kicker used for unmanned probes */
    TechTransfer techTransfer;
    std::string prestigeFirst;  /**< "" if none, else e.g. "OnePerson" */
    std::string animId;         /**< two characters, e.g. "C2" */
    /** anim_id of an original program whose clips are used while the
     *  sequence files hold none for animId; "" if none. */
    std::string animFallback;
    HardwareImages images;
    std::string helpId;         /**< e.g. "i20103" */
    /** Position in the 21 original programs per side (EquipmentIndex and
     *  index); -1 for programs that are not part of the original game. */
    int legacyCat = -1;
    int legacyIdx = -1;

    // Schema extensions of stage 4c (checked by validation, no mechanics).
    /** "rocket" (default) or "air_launch" (dropped from a carrier plane). */
    std::string launchMode = "rocket";
    /** False for vehicles that survive the flight (spaceplanes, stations). */
    bool consumedOnFlight = true;
    /** Reusable vehicles: flights until the airframe is retired (0 = unlimited). */
    int lifetimeFlights = 0;
    /** Probe kind: satellite, impact, flyby, orbiter, lander, rover,
     *  sample_return, atmosphere; "" for non-probes. */
    std::string probeType;
    std::vector<std::string> targets;   ///< earth, moon, venus, mars ...
    /** For satellites: research, weather, communication, reconnaissance. */
    std::string satelliteGoal;
    std::vector<std::string> compatibleLabs;  ///< lab_module ids
    /**
     * Capsule with compatible landers: on which pad of a joint mission the
     * kicker is flown.  "all" = on every pad, "second_pad" = only on the
     * lander's pad (default).
     */
    std::string kickerOnPart = "second_pad";
    /** Entry exists only for tests (scenario test_extra.json). */
    bool testOnly = false;
    /** Offered by the research and purchase screens (default true). */
    bool researchable = true;

    // Availability (stage B1).  Not set: always available.
    HardwareDate availableFrom;   ///< JSON "available_from": {year, season}
    HardwareDate obsoleteFrom;    ///< JSON "obsolete_from": no purchase or research from then on
    /** JSON "requires": ids of programs that must be started first. */
    std::vector<std::string> requiredPrograms;

    /** The mission slot this hardware fills. */
    MissionHardwareType missionType() const;

    /** The EquipmentIndex of the category (PROBE_HARDWARE ...). */
    int categoryIndex() const;
};

class HardwareCatalog
{
public:
    /**
     * Parse and validate a catalog document.
     * \throws std::runtime_error  on parse or validation errors.
     */
    static HardwareCatalog FromJsonText(const std::string& text);

    const std::vector<HardwareEntry>& entries() const { return mEntries; }

    const HardwareEntry* FindById(const std::string& id) const;

    /** Catalog index (position in entries()) of an id, -1 if unknown. */
    int IndexOf(const std::string& id) const;

    /** Entry by catalog index, nullptr if out of range. */
    const HardwareEntry* At(int index) const;

    /** Lookup by player (0/1) and legacy (EquipmentIndex, index). */
    const HardwareEntry* FindByLegacy(int player, int cat, int idx) const;

    /**
     * Lookup by legacy slot on whichever side has it. Only for data that
     * is identical for both sides (role, crew size).
     */
    const HardwareEntry* FindByLegacyAnySide(int cat, int idx) const;

    std::vector<const HardwareEntry*> FindByRole(HardwareRole role,
                                                 int player = -1) const;

private:
    void Validate() const;

    std::vector<HardwareEntry> mEntries;
    std::map<std::string, size_t> mById;
};

/**
 * The catalog loaded from hardware.json (lazily, once).
 * \throws std::runtime_error  if the file is missing or invalid.
 */
const HardwareCatalog& GetHardwareCatalog();

/**
 * Catalog entry of an Equipment, via its CatalogIndex.  The entry carries
 * the side, so the result is side specific.  Returns nullptr if the
 * Equipment has no valid catalog index.
 */
const HardwareEntry* CatalogEntryForEquipment(const Equipment& program);

/** Same as above; the player argument is only kept for older callers. */
const HardwareEntry* CatalogEntryForEquipment(const Equipment& program,
                                              int player);

HardwareRole HardwareRoleFromString(const std::string& s);

/**
 * The prestige category (Prestige_* value) of the first flight of a
 * program, from its prestige_first field, or -1 if it has none.
 */
int PrestigeFirstCategory(const HardwareEntry& entry);

#endif // HARDWARE_CATALOG_H
