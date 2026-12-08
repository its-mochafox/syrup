#pragma once

#include <string>
#include <vector>

namespace syrup::assets
{

struct Asset
{
    const char* path; // e.g. "/index.html" or "/presets/init.json"
    unsigned size;
    const unsigned char* data;
};

// Defined by generated sources (see cmake/GenerateEmbeddedAssets.cmake).
extern const Asset* uiAssets;
extern unsigned uiAssetCount;
extern const Asset* presetsAssets;
extern unsigned presetsAssetCount;

/** Finds an embedded asset by path (leading '/' required). Returns nullptr if absent. */
const Asset* findAsset (const std::string& path);

/** Lists all embedded asset paths starting with the given prefix. */
std::vector<std::string> listAssetsWithPrefix (const std::string& prefix);

} // namespace syrup::assets