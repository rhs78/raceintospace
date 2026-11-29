// Image resolution for hardware catalog entries (stage 4f).
//
// Every image kind of a catalog entry is named by a file in the "images"
// block of data/gamedata/hardware.json.  A file that does not exist (neither
// in a custom overlay directory nor in the data directory) is replaced by the
// placeholder data/images/placeholder/<kind>[_<category>].png.
//
// HD-ready naming: for "<name>.png" an optional "<name>@4x.png" may exist next
// to it.  It is only recorded and logged for now (ImageLookup::hdFile);
// rendering of the 4x file comes with the true-colour layer.

#ifndef HARDWARE_IMAGES_H
#define HARDWARE_IMAGES_H

#include <functional>
#include <string>
#include <vector>

#include "hardware_catalog.h"

enum class ImageKind {
    Rd,           ///< research and purchase screen, 104x77, opaque
    Liftoff,      ///< launch pad and mission display, 100x80, transparent
    Vab,          ///< VAB sprite, transparent
    VabBoosters,  ///< VAB sprite of a rocket with boosters
    Aprog,        ///< astronaut program image, 80x50
    Patch,        ///< mission patch, 30x31
    Mhist,        ///< mission history icon, 9x7
    Intel,        ///< intelligence briefing image, 157x100
};

/** Name of a kind as used in the catalog and the placeholder file names. */
const char* ImageKindName(ImageKind kind);

/** Result of a lookup. */
struct ImageLookup {
    std::string file;          ///< file to load (never empty)
    bool placeholder = false;  ///< true if the catalog file is missing
    std::string requested;     ///< file name named by the catalog ("" if none)
    std::string hdFile;        ///< existing "<name>@4x.png", "" if none
};

using FileExistsFn = std::function<bool(const std::string&)>;

/**
 * The file name the catalog gives for a kind, with the patch template
 * expanded ("{n}" and "{n+K}" become the number n or n+K).  "" if the entry
 * names no file.
 */
std::string CatalogImageName(const HardwareEntry& entry, ImageKind kind,
                             int n = 0);

/** "<name>@4x.png" for "<name>.png"; "" if name has no ".png" ending. */
std::string HdImageName(const std::string& name);

/** The placeholder of a kind for a hardware category ("probe", "rocket" ...). */
std::string PlaceholderImageName(ImageKind kind, const std::string& category);

/** Look an image up with a custom existence test (used by tests). */
ImageLookup LookupHardwareImage(const HardwareEntry& entry, ImageKind kind,
                                int n, const FileExistsFn& exists);

/** Look an image up in the virtual file system. */
ImageLookup LookupHardwareImage(const HardwareEntry& entry, ImageKind kind,
                                int n = 0);

/** Shortcut: the file to load. */
std::string HardwareImageFile(const HardwareEntry& entry, ImageKind kind,
                              int n = 0);

/**
 * VAB sprites.  The 28 sprites per side of the classic sprite sheet have the
 * ids 0..27 (catalog field vab_sprite).  Hardware without such a position
 * but with a "vab" file gets a further id from 28 on: its image is appended
 * to the sheet when the VAB is loaded (vab.cpp).
 */
constexpr int VAB_CLASSIC_SPRITES = 28;

struct VabExtraSprite {
    const HardwareEntry* entry;
    bool boosters;  ///< the image is the entry's vab_boosters file
};

/** The appended sprites of a side, in id order (id = 28 + position). */
std::vector<VabExtraSprite> VabExtraSprites(const HardwareCatalog& catalog,
                                            int player);

/** VAB sprite id of a catalog entry (-1: no image), see above. */
int VabSpriteId(const HardwareCatalog& catalog, const HardwareEntry& entry,
                bool boosters = false);
int VabSpriteId(const HardwareEntry& entry, bool boosters = false);

#endif // HARDWARE_IMAGES_H
