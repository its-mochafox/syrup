#include "EmbeddedAssets.h"

#include <algorithm>

namespace syrup::assets
{

const Asset* findAsset (const std::string& path)
{
    const auto scan = [&path] (const Asset* list, unsigned count) -> const Asset*
    {
        if (list == nullptr)
            return nullptr;

        for (unsigned i = 0; i < count; ++i)
            if (path == list[i].path)
                return &list[i];
        return nullptr;
    };

    if (const auto* found = scan (uiAssets, uiAssetCount))
        return found;

    return scan (presetsAssets, presetsAssetCount);
}

std::vector<std::string> listAssetsWithPrefix (const std::string& prefix)
{
    std::vector<std::string> result;

    const auto scan = [&result, &prefix] (const Asset* list, unsigned count)
    {
        if (list == nullptr)
            return;

        for (unsigned i = 0; i < count; ++i)
        {
            const std::string path (list[i].path);
            if (path.rfind (prefix, 0) == 0)
                result.push_back (path);
        }
    };

    scan (uiAssets, uiAssetCount);
    scan (presetsAssets, presetsAssetCount);

    std::sort (result.begin (), result.end ());
    return result;
}

} // namespace syrup::assets