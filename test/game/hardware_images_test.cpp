/**
 * Tests of the graphics binding of stage 4f: images of catalog entries are
 * resolved by file name (catalog name, custom overlay, placeholder), the
 * "@4x" variant is recorded, animation ids fall back to existing clips and
 * the AI buys and researches additional hardware along with the classic one.
 */
#include <boost/test/unit_test.hpp>

#include <filesystem>
#include <fstream>
#include <memory>
#include <set>
#include <sstream>
#include <string>

#include <json/json.h>

#include "display/palettized_surface.h"
#include "game/aipur.h"
#include "game/data.h"
#include "game/filesystem.h"
#include "game/game_main.h"
#include "game/hardware.h"
#include "game/hardware_catalog.h"
#include "game/hardware_images.h"
#include "game/proto.h"
#include "game/scenario.h"
#include "game/state_utils.h"

namespace fs = std::filesystem;


namespace
{

const char* const KINDS[] = {"rd", "liftoff", "vab", "aprog", "patch",
                             "mhist", "intel"
                            };
const char* const CATEGORIES[] = {"probe", "rocket", "manned", "misc"};
const ImageKind ALL_KINDS[] = {ImageKind::Rd, ImageKind::Liftoff,
                               ImageKind::Vab, ImageKind::VabBoosters,
                               ImageKind::Aprog, ImageKind::Patch,
                               ImageKind::Mhist, ImageKind::Intel
                              };

bool OnDisk(const std::string& name)
{
    return fs::exists(fs::path(TEST_DATADIR) / name);
}

/** The test data directory mounted behind a custom overlay directory. */
struct ImageFiles {
    fs::path custom;

    ImageFiles()
    {
        static bool mounted = false;
        static fs::path dir;

        if (!mounted) {
            dir = fs::temp_directory_path() / "ris_custom_images_test";
            fs::remove_all(dir);
            fs::create_directories(dir / "images" / "hw" / "test");
            fs::create_directories(dir / "images" / "hw" / "classic" / "vab");
            Filesystem::init("game_test");
            // addPath prepends: the later path is searched first, like the
            // custom directories after the data directory in game_main.cpp
            Filesystem::addPath(TEST_DATADIR);
            Filesystem::addPath(dir.string().c_str());
            mounted = true;
        }

        custom = dir;
    }
};

const HardwareEntry& Entry(const char* id)
{
    const HardwareEntry* e = GetHardwareCatalog().At(
                                 GetHardwareCatalog().IndexOf(id));
    BOOST_REQUIRE_MESSAGE(e != nullptr, id);
    return *e;
}

/** Palette indices of a rectangle of an image. */
std::vector<uint8_t> Indices(const display::PalettizedSurface& s, int x1,
                             int y1, int x2, int y2)
{
    std::vector<uint8_t> out;
    const uint8_t* px = static_cast<const uint8_t*>(s.surface()->pixels);

    for (int y = y1; y <= y2; y++) {
        for (int x = x1; x <= x2; x++) {
            out.push_back(px[y * s.surface()->pitch + x]);
        }
    }

    return out;
}

struct ExtraScope {
    Players* saved;
    std::unique_ptr<Players> players;

    explicit ExtraScope(const char* scenario)
        : saved(Data), players(new Players())
    {
        BuildStartState(*players, scenario, StartModel::Basic);
        Data = players.get();
    }

    ~ExtraScope()
    {
        Data = saved;
    }
};

} // namespace


BOOST_AUTO_TEST_SUITE(hardware_images_suite)

// ---------------------------------------------------------------------
// Names
// ---------------------------------------------------------------------

BOOST_AUTO_TEST_CASE(patch_template_and_hd_name)
{
    HardwareEntry e;
    e.images.patch = "images/patches/patches.but.{n+10}.png";
    BOOST_CHECK_EQUAL(CatalogImageName(e, ImageKind::Patch, 3),
                      "images/patches/patches.but.13.png");
    e.images.patch = "images/hw/x.patch.{n}.png";
    BOOST_CHECK_EQUAL(CatalogImageName(e, ImageKind::Patch, 2),
                      "images/hw/x.patch.2.png");
    BOOST_CHECK_EQUAL(HdImageName("images/a/b.png"), "images/a/b@4x.png");
    BOOST_CHECK_EQUAL(HdImageName("images/a/b.txt"), "");
}

BOOST_AUTO_TEST_CASE(classic_entries_name_existing_files)
{
    for (const HardwareEntry& e : GetHardwareCatalog().entries()) {
        // entries of the historical scenario: see the next test
        if (e.testOnly || e.legacyCat < 0) {
            continue;
        }

        BOOST_CHECK_MESSAGE(!e.images.rd.empty() && !e.images.liftoff.empty(),
                            e.id << " names rd and liftoff");

        // The original game has no pictures of these programs (they are
        // never shown); they resolve to the placeholders.
        if (e.id == "US.KICKER_C" || e.id == "SV.KICKER_C"
            || e.id == "US.PHOTO_RECON" || e.id == "SV.PHOTO_RECON") {
            continue;
        }

        for (ImageKind kind : ALL_KINDS) {
            for (int n = 0; n < (kind == ImageKind::Patch ? 5 : 1); n++) {
                const std::string name = CatalogImageName(e, kind, n);

                if (!name.empty()) {
                    BOOST_CHECK_MESSAGE(OnDisk(name),
                                        e.id << ": missing file " << name);
                }
            }
        }

        // The classic hardware has its sprites: capsules and probes have
        // a mission history icon, a program per slot an intel image.
        BOOST_CHECK_EQUAL(e.images.vabSprite >= 0, !e.images.vab.empty());

        if (e.legacyIdx >= 0 && e.legacyIdx < 7) {
            BOOST_CHECK_MESSAGE(!e.images.intel.empty(), e.id << " intel");
        }
    }
}

BOOST_AUTO_TEST_CASE(historical_entries_name_files_or_use_placeholders)
{
    // Entries of the historical US scenario either show the files of the
    // classic program they copy, or name their own files under
    // images/hw/<lowercase id>/ (placeholders until the files exist).
    int own = 0;

    for (const HardwareEntry& e : GetHardwareCatalog().entries()) {
        if (e.testOnly || e.legacyCat >= 0) {
            continue;
        }

        BOOST_CHECK_MESSAGE(!e.images.rd.empty() && !e.images.liftoff.empty(),
                            e.id << " names rd and liftoff");

        std::string lower = e.id;

        for (char& ch : lower) {
            ch = char(std::tolower((unsigned char) ch));
        }

        if (e.images.rd.compare(0, 10, "images/hw/") == 0) {
            own++;
            BOOST_CHECK_EQUAL(e.images.rd, "images/hw/" + lower + "/rd.png");
            BOOST_CHECK_EQUAL(e.images.liftoff,
                              "images/hw/" + lower + "/liftoff.png");
            BOOST_CHECK_EQUAL(e.images.vab, "images/hw/" + lower + "/vab.png");
        }
    }

    BOOST_CHECK_EQUAL(own, 10);
}

BOOST_AUTO_TEST_CASE(placeholders_exist_with_the_size_of_the_kind)
{
    ImageFiles files;
    const std::map<std::string, std::pair<int, int>> size = {
        {"rd", {104, 77}}, {"liftoff", {100, 80}}, {"aprog", {80, 50}},
        {"patch", {30, 31}}, {"mhist", {9, 7}}, {"intel", {157, 100}}
    };

    for (const char* kind : KINDS) {
        std::vector<std::string> names = {std::string("images/placeholder/")
                                          + kind + ".png"
                                         };

        for (const char* cat : CATEGORIES) {
            names.push_back(std::string("images/placeholder/") + kind + "_"
                            + cat + ".png");
        }

        for (const std::string& name : names) {
            BOOST_REQUIRE_MESSAGE(OnDisk(name), name);
            auto image = Filesystem::readImage(name);

            if (size.count(kind)) {
                BOOST_CHECK_EQUAL(int(image->width()), size.at(kind).first);
                BOOST_CHECK_EQUAL(int(image->height()), size.at(kind).second);
            } else {
                BOOST_CHECK(image->width() > 0 && image->height() > 0);
            }
        }
    }
}

// The single VAB images of the classic hardware equal the sprite sheets.
BOOST_AUTO_TEST_CASE(classic_vab_files_have_the_pixels_of_the_sheet)
{
    ImageFiles files;
    Json::Value vt;
    {
        std::ifstream in(std::string(TEST_DATADIR) + "/gamedata/vtable.json");
        Json::CharReaderBuilder rb;
        std::string errs;
        BOOST_REQUIRE(Json::parseFromStream(rb, in, &vt, &errs));
    }

    int checked = 0;

    for (const HardwareEntry& e : GetHardwareCatalog().entries()) {
        for (int variant = 0; variant < 2; variant++) {
            const int sprite = variant ? e.images.vabSpriteBoosters
                               : e.images.vabSprite;
            const ImageKind kind = variant ? ImageKind::VabBoosters
                                   : ImageKind::Vab;

            if (e.testOnly || sprite < 0) {
                continue;
            }

            const Json::Value& r = vt["value0"][e.player * 28 + sprite];
            auto sheet = Filesystem::readImage(
                             "images/vab.img." + std::to_string(e.player)
                             + ".png");
            auto file = Filesystem::readImage(CatalogImageName(e, kind));
            BOOST_CHECK_MESSAGE(
                Indices(*sheet, r["x1"].asInt(), r["y1"].asInt(),
                        r["x2"].asInt(), r["y2"].asInt())
                == Indices(*file, 0, 0, int(file->width()) - 1,
                           int(file->height()) - 1),
                e.id << " sprite " << sprite);
            checked++;
        }
    }

    BOOST_CHECK(checked > 20);
}

// ---------------------------------------------------------------------
// Resolution
// ---------------------------------------------------------------------

BOOST_AUTO_TEST_CASE(missing_files_resolve_to_the_placeholder_of_the_category)
{
    ImageFiles files;

    for (const HardwareEntry& e : GetHardwareCatalog().entries()) {
        if (!e.testOnly) {
            continue;
        }

        for (ImageKind kind : ALL_KINDS) {
            const std::string name = CatalogImageName(e, kind, 0);

            if (name.empty()) {
                continue;
            }

            const ImageLookup r = LookupHardwareImage(e, kind);
            BOOST_CHECK_MESSAGE(r.placeholder, e.id << " " << name);
            BOOST_CHECK_EQUAL(r.file, PlaceholderImageName(kind, e.category));
            BOOST_CHECK(OnDisk(r.file));
        }
    }

    // classic entries keep their files
    const ImageLookup classic = LookupHardwareImage(Entry("US.ATLAS"),
                                                    ImageKind::Rd);
    BOOST_CHECK(!classic.placeholder);
    BOOST_CHECK_EQUAL(classic.file, Entry("US.ATLAS").images.rd);
}

BOOST_AUTO_TEST_CASE(neutral_placeholder_when_the_category_one_is_missing)
{
    HardwareEntry e;
    e.category = "rocket";
    e.images.rd = "images/none.png";
    const auto only = [](const std::string & f) {
        return f == "images/placeholder/rd.png";
    };
    const ImageLookup r = LookupHardwareImage(e, ImageKind::Rd, 0, only);
    BOOST_CHECK(r.placeholder);
    BOOST_CHECK_EQUAL(r.file, "images/placeholder/rd.png");
}

BOOST_AUTO_TEST_CASE(hd_variant_is_recorded_but_not_used)
{
    HardwareEntry e;
    e.category = "rocket";
    e.images.rd = "images/rd/new.png";
    const auto exists = [](const std::string & f) {
        return f == "images/rd/new.png" || f == "images/rd/new@4x.png"
               || f == "images/placeholder/rd_rocket.png";
    };
    ImageLookup r = LookupHardwareImage(e, ImageKind::Rd, 0, exists);
    BOOST_CHECK(!r.placeholder);
    BOOST_CHECK_EQUAL(r.file, "images/rd/new.png");
    BOOST_CHECK_EQUAL(r.hdFile, "images/rd/new@4x.png");

    // only the 4x file: not usable yet, the placeholder shows
    const auto hdOnly = [](const std::string & f) {
        return f == "images/rd/new@4x.png"
               || f == "images/placeholder/rd_rocket.png";
    };
    r = LookupHardwareImage(e, ImageKind::Rd, 0, hdOnly);
    BOOST_CHECK(r.placeholder);
    BOOST_CHECK_EQUAL(r.hdFile, "images/rd/new@4x.png");
}

BOOST_AUTO_TEST_CASE(custom_overlay_wins)
{
    ImageFiles files;
    const HardwareEntry& rocket = Entry("US.TEST_ROCKET");
    BOOST_REQUIRE(LookupHardwareImage(rocket, ImageKind::Rd).placeholder);

    // a file for the new rocket replaces its placeholder
    fs::copy_file(fs::path(TEST_DATADIR) / "images/rd/rdfull.but.0.png",
                  files.custom / rocket.images.rd,
                  fs::copy_options::overwrite_existing);
    const ImageLookup own = LookupHardwareImage(rocket, ImageKind::Rd);
    BOOST_CHECK(!own.placeholder);
    BOOST_CHECK_EQUAL(own.file, rocket.images.rd);

    // a custom file replaces the classic file of the same name
    const HardwareEntry& kickerA = Entry("US.KICKER_A");
    const std::string name = kickerA.images.vab;
    BOOST_REQUIRE(!name.empty());
    fs::copy_file(fs::path(TEST_DATADIR) / Entry("US.KICKER_B").images.vab,
                  files.custom / name, fs::copy_options::overwrite_existing);
    auto replaced = Filesystem::readImage(HardwareImageFile(kickerA,
                                                            ImageKind::Vab));
    auto kickerB = Filesystem::readImage(Entry("US.KICKER_B").images.vab);
    BOOST_CHECK_EQUAL(int(replaced->width()), int(kickerB->width()));
    BOOST_CHECK(Indices(*replaced, 0, 0, int(replaced->width()) - 1,
                        int(replaced->height()) - 1)
                == Indices(*kickerB, 0, 0, int(kickerB->width()) - 1,
                           int(kickerB->height()) - 1));
}

// Hardware without a sprite position gets appended VAB sprite ids.
BOOST_AUTO_TEST_CASE(vab_sprite_ids)
{
    const HardwareCatalog& cat = GetHardwareCatalog();
    BOOST_CHECK_EQUAL(VabSpriteId(Entry("US.ATLAS")), 0);
    BOOST_CHECK_EQUAL(VabSpriteId(Entry("US.ATLAS"), true), 4);
    BOOST_CHECK_EQUAL(VabSpriteId(Entry("US.EVA_SUITS")), -1);

    std::set<int> ids;

    for (int plr = 0; plr < NUM_PLAYERS; plr++) {
        for (const VabExtraSprite& x : VabExtraSprites(cat, plr)) {
            const int id = VabSpriteId(cat, *x.entry, x.boosters);
            BOOST_CHECK(id >= VAB_CLASSIC_SPRITES && id < 127);
            BOOST_CHECK(ids.insert(plr * 1000 + id).second);
        }
    }

    BOOST_CHECK(VabSpriteId(Entry("US.TEST_ROCKET")) >= VAB_CLASSIC_SPRITES);
    BOOST_CHECK(VabSpriteId(Entry("US.TEST_ROCKET"), true)
                != VabSpriteId(Entry("US.TEST_ROCKET")));
}

// ---------------------------------------------------------------------
// Videos
// ---------------------------------------------------------------------

BOOST_AUTO_TEST_CASE(anim_fallback_until_own_clips_exist)
{
    const std::vector<std::string> keys = {"110DEFAULT", "110AUR000",
                                           "230#SR5", "110BSC2"
                                          };
    BOOST_CHECK(AnimIdHasClips(keys, 0, "R0"));
    BOOST_CHECK(!AnimIdHasClips(keys, 1, "R0"));
    BOOST_CHECK(AnimIdHasClips(keys, 1, "R5"));
    BOOST_CHECK(AnimIdHasClips(keys, 1, "C2"));
    BOOST_CHECK(!AnimIdHasClips(keys, 0, "R9"));

    const HardwareEntry& rocket = Entry("US.TEST_ROCKET");
    BOOST_CHECK_EQUAL(rocket.animId, "R9");
    BOOST_CHECK_EQUAL(rocket.animFallback, "R0");

    AssetData* saved = Assets;
    AssetData own;
    Assets = &own;

    // no clips of R9: the clips of R0 are used
    BOOST_CHECK_EQUAL(EffectiveAnimId(rocket), "R0");

    // own clips: the new id
    MissionSequenceKey key;
    key.MissionStep = "F000";
    key.MissionIdSequence = "110AUR9000";
    own.fSeq.push_back(key);
    BOOST_CHECK_EQUAL(EffectiveAnimId(rocket), "R9");
    // classic entries never fall back
    BOOST_CHECK_EQUAL(EffectiveAnimId(Entry("US.ATLAS")), "R0");
    Assets = saved;
}

BOOST_AUTO_TEST_CASE(extra_equipment_uses_the_fallback_id)
{
    ExtraScope scope("TEST_EXTRA");
    const Equipment& rocket = Data->P[0].Rocket[ROCKET_HW_COUNT];
    BOOST_REQUIRE(HardwareInfo(rocket)->testOnly);
    BOOST_CHECK_EQUAL(std::string(rocket.ID, 2), "R0");
}

// ---------------------------------------------------------------------
// AI
// ---------------------------------------------------------------------

BOOST_AUTO_TEST_CASE(classic_scenario_has_no_twins)
{
    ExtraScope scope("CLASSIC");

    for (int category = 0; category < 4; category++) {
        for (int unit = 0; unit < 7; unit++) {
            BOOST_CHECK(AiExtraTwins(0, category, unit).empty());
        }
    }
}

BOOST_AUTO_TEST_CASE(ai_buys_extra_hardware)
{
    ExtraScope scope("TEST_EXTRA");

    for (int plr = 0; plr < NUM_PLAYERS; plr++) {
        BuzzData& p = Data->P[plr];
        p.Cash = 5000;
        const int xProbe = PROBE_HW_COUNT;
        const int xRocket = ROCKET_HW_COUNT;
        BOOST_REQUIRE(HardwareInfo(p.Probe[xProbe])->testOnly);
        BOOST_REQUIRE(HardwareInfo(p.Rocket[xRocket])->testOnly);

        BOOST_CHECK(AiExtraTwins(plr, PROBE_HARDWARE, PROBE_HW_ORBITAL)
                    == std::vector<int>{xProbe});
        // only the first launcher mirrors to the extra one
        BOOST_CHECK(AiExtraTwins(plr, ROCKET_HARDWARE, ROCKET_HW_TWO_STAGE)
                    .empty());

        const int probeBefore = p.Probe[xProbe].Num;
        const int rocketBefore = p.Rocket[xRocket].Num;
        BOOST_CHECK_EQUAL(probeBefore, PROGRAM_NOT_STARTED);

        // buying the classic orbital probe starts the extra probe, too
        GenPur(plr, PROBE_HARDWARE, PROBE_HW_ORBITAL);
        BOOST_CHECK(p.Probe[PROBE_HW_ORBITAL].Num >= 1);
        BOOST_CHECK(p.Probe[xProbe].Num >= 1);

        // a purchase of a higher stage does not touch the extra rocket
        GenPur(plr, ROCKET_HARDWARE, ROCKET_HW_TWO_STAGE);
        BOOST_CHECK_EQUAL(p.Rocket[xRocket].Num, rocketBefore);

        GenPur(plr, ROCKET_HARDWARE, ROCKET_HW_ONE_STAGE);
        BOOST_CHECK(p.Rocket[xRocket].Num >= 1);
    }
}

BOOST_AUTO_TEST_SUITE_END()
