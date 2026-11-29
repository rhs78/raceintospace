#include "hardware_images.h"

#include <cstdlib>
#include <set>

#include "filesystem.h"
#include "log4c.h"
#include "logging.h"

LOG_DEFAULT_CATEGORY(LOG_ROOT_CAT)

namespace
{

const std::string& NameOf(const HardwareImages& im, ImageKind kind)
{
    switch (kind) {
    case ImageKind::Rd: return im.rd;

    case ImageKind::Liftoff: return im.liftoff;

    case ImageKind::Vab: return im.vab;

    case ImageKind::VabBoosters: return im.vabBoosters;

    case ImageKind::Aprog: return im.aprog;

    case ImageKind::Patch: return im.patch;

    case ImageKind::Mhist: return im.mhistFile;

    case ImageKind::Intel: return im.intel;
    }

    static const std::string none;
    return none;
}

} // namespace


const char* ImageKindName(ImageKind kind)
{
    switch (kind) {
    case ImageKind::Rd: return "rd";

    case ImageKind::Liftoff: return "liftoff";

    case ImageKind::Vab:
    case ImageKind::VabBoosters: return "vab";

    case ImageKind::Aprog: return "aprog";

    case ImageKind::Patch: return "patch";

    case ImageKind::Mhist: return "mhist";

    case ImageKind::Intel: return "intel";
    }

    return "";
}


std::string CatalogImageName(const HardwareEntry& entry, ImageKind kind, int n)
{
    std::string name = NameOf(entry.images, kind);

    // Expand "{n}" and "{n+K}".
    for (size_t open = name.find("{n"); open != std::string::npos;
         open = name.find("{n", open)) {
        const size_t close = name.find('}', open);

        if (close == std::string::npos) {
            break;
        }

        int value = n;
        const std::string inner = name.substr(open + 2, close - open - 2);

        if (!inner.empty() && inner[0] == '+') {
            value += std::atoi(inner.c_str() + 1);
        }

        name.replace(open, close - open + 1, std::to_string(value));
    }

    return name;
}


std::string HdImageName(const std::string& name)
{
    const std::string ext = ".png";

    if (name.size() <= ext.size()
        || name.compare(name.size() - ext.size(), ext.size(), ext) != 0) {
        return std::string();
    }

    return name.substr(0, name.size() - ext.size()) + "@4x" + ext;
}


std::string PlaceholderImageName(ImageKind kind, const std::string& category)
{
    return std::string("images/placeholder/") + ImageKindName(kind)
           + (category.empty() ? "" : "_" + category) + ".png";
}


ImageLookup LookupHardwareImage(const HardwareEntry& entry, ImageKind kind,
                                int n, const FileExistsFn& exists)
{
    ImageLookup r;
    r.requested = CatalogImageName(entry, kind, n);

    if (!r.requested.empty()) {
        const std::string hd = HdImageName(r.requested);

        if (!hd.empty() && exists(hd)) {
            r.hdFile = hd;
        }

        if (exists(r.requested)) {
            r.file = r.requested;
            return r;
        }
    }

    // Placeholder of the category, else the neutral one of the kind.
    r.placeholder = true;
    r.file = PlaceholderImageName(kind, entry.category);

    if (!exists(r.file)) {
        r.file = PlaceholderImageName(kind, std::string());
    }

    return r;
}


ImageLookup LookupHardwareImage(const HardwareEntry& entry, ImageKind kind,
                                int n)
{
    ImageLookup r = LookupHardwareImage(entry, kind, n,
    [](const std::string & f) { return Filesystem::exists(f); });

    // Log once per file; the HD variant is only recorded for now.
    static std::set<std::string> logged;

    if (logged.insert(r.requested + "|" + r.file).second) {
        if (r.placeholder) {
            LOG_INFO("image %s of %s missing, using placeholder %s",
                     r.requested.c_str(), entry.id.c_str(), r.file.c_str());
        }

        if (!r.hdFile.empty()) {
            LOG_INFO("HD variant %s found (not used yet)", r.hdFile.c_str());
        }
    }

    return r;
}


std::string HardwareImageFile(const HardwareEntry& entry, ImageKind kind, int n)
{
    return LookupHardwareImage(entry, kind, n).file;
}


std::vector<VabExtraSprite> VabExtraSprites(const HardwareCatalog& catalog,
                                            int player)
{
    std::vector<VabExtraSprite> extra;

    for (const HardwareEntry& e : catalog.entries()) {
        if (e.player != player) {
            continue;
        }

        if (e.images.vabSprite < 0 && !e.images.vab.empty()) {
            extra.push_back({&e, false});
        }

        if (e.images.vabSpriteBoosters < 0 && !e.images.vabBoosters.empty()) {
            extra.push_back({&e, true});
        }
    }

    return extra;
}


int VabSpriteId(const HardwareCatalog& catalog, const HardwareEntry& entry,
                bool boosters)
{
    const int classic = boosters ? entry.images.vabSpriteBoosters
                        : entry.images.vabSprite;

    if (classic >= 0) {
        return classic;
    }

    const std::vector<VabExtraSprite> extra = VabExtraSprites(catalog,
                                                              entry.player);

    for (size_t i = 0; i < extra.size(); i++) {
        if (extra[i].entry->id == entry.id && extra[i].boosters == boosters) {
            return VAB_CLASSIC_SPRITES + int(i);
        }
    }

    return -1;
}


int VabSpriteId(const HardwareEntry& entry, bool boosters)
{
    return VabSpriteId(GetHardwareCatalog(), entry, boosters);
}
