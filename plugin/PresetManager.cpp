#include "PresetManager.h"
#include "EmbeddedAssets.h"
#include "ParameterIDs.h"

#include <algorithm>

#include <juce_data_structures/juce_data_structures.h>

namespace
{
juce::String readEmbeddedAsset (const std::string& path)
{
    if (const auto* asset = syrup::assets::findAsset (path))
        return juce::String::createStringFromData (asset->data, static_cast<int> (asset->size));

    return {};
}

juce::String presetNameFromJson (const juce::String& json, const juce::String& fallback)
{
    const auto parsed = juce::JSON::parse (json);
    if (const auto* obj = parsed.getDynamicObject())
        if (obj->hasProperty ("name"))
            return obj->getProperty ("name").toString();

    return fallback;
}
} // namespace

PresetManager::PresetManager()
{
    // Factory presets are embedded under /presets/*.json.
    for (const auto& path : syrup::assets::listAssetsWithPrefix ("/presets/"))
    {
        if (! juce::String (path).endsWith (".json"))
            continue;

        const auto json = readEmbeddedAsset (path);
        if (json.isEmpty())
            continue;

        PresetInfo info;
        info.isFactory = true;
        info.name = presetNameFromJson (json, path.substr (9)); // strip "/presets/"
        factoryPresets_.push_back (info);
    }
}

std::vector<PresetManager::PresetInfo> PresetManager::getAllPresets() const
{
    auto all = factoryPresets_;

    for (const auto& file : getUserPresetDirectory().findChildFiles (juce::File::findFiles, "*.json"))
    {
        PresetInfo info;
        info.isFactory = false;
        info.file = file;
        info.name = file.getFileNameWithoutExtension();
        all.push_back (info);
    }

    return all;
}

juce::String PresetManager::getPresetJson (const PresetInfo& info) const
{
    if (info.isFactory)
    {
        // Factory names came from the JSON itself; find the asset by name.
        for (const auto& path : syrup::assets::listAssetsWithPrefix ("/presets/"))
        {
            const auto json = readEmbeddedAsset (path);
            if (presetNameFromJson (json, "") == info.name)
                return json;
        }
        return {};
    }

    if (! info.file.existsAsFile())
        return {};

    return info.file.loadFileAsString();
}

bool PresetManager::applyPresetJson (const juce::String& json, juce::AudioProcessorValueTreeState& apvts)
{
    const auto parsed = juce::JSON::parse (json);
    const auto* root = parsed.getDynamicObject();

    if (root == nullptr)
        return false;

    const auto* parameters = root->getProperty ("parameters").getDynamicObject();
    if (parameters == nullptr)
        return true; // name-only preset

    for (const auto& key : parameters->getProperties())
    {
        const juce::String id = key.name.toString();
        juce::var value = key.value;

        auto* parameter = apvts.getParameter (id);
        if (parameter == nullptr)
            continue;

        float normalised = 0.0f;

        if (auto* floatParam = dynamic_cast<juce::AudioParameterFloat*> (parameter))
        {
            normalised = floatParam->getNormalisableRange().convertTo0to1 (static_cast<float> (value));
        }
        else if (auto* intParam = dynamic_cast<juce::AudioParameterInt*> (parameter))
        {
            const float v = static_cast<float> (value);
            const float min = intParam->getNormalisableRange().start;
            const float max = intParam->getNormalisableRange().end;
            normalised = max > min ? (v - min) / (max - min) : 0.0f;
        }
        else if (auto* choiceParam = dynamic_cast<juce::AudioParameterChoice*> (parameter))
        {
            const int count = static_cast<int> (choiceParam->choices.size());
            const int index = std::clamp (static_cast<int> (value), 0, count - 1);
            normalised = count > 1 ? static_cast<float> (index) / static_cast<float> (count - 1) : 0.0f;
        }
        else if (auto* boolParam = dynamic_cast<juce::AudioParameterBool*> (parameter))
        {
            normalised = static_cast<bool> (value) ? 1.0f : 0.0f;
            (void) boolParam;
        }
        else
        {
            continue;
        }

        parameter->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, normalised));
    }

    return true;
}

bool PresetManager::saveUserPreset (const juce::String& name, const juce::String& json) const
{
    const auto file = getUserPresetDirectory().getChildFile (sanitisePresetName (name) + ".json");
    return file.replaceWithText (json);
}

bool PresetManager::deleteUserPreset (const juce::String& name) const
{
    const auto file = getUserPresetDirectory().getChildFile (sanitisePresetName (name) + ".json");
    return file.deleteFile();
}

juce::String PresetManager::sanitisePresetName (const juce::String& name)
{
    auto sanitised = name.replace ("\"", "").replace ("/", "-").replace ("\\", "-");
    return sanitised.isEmpty() ? "Untitled" : sanitised;
}

juce::File PresetManager::getUserPresetDirectory()
{
    auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                   .getChildFile ("Syrup")
                   .getChildFile ("Presets");

    if (! dir.exists())
        dir.createDirectory();

    return dir;
}