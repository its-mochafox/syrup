#include "PluginEditor.h"
#include "EmbeddedAssets.h"
#include "ParameterIDs.h"

#include <cmath>
#include <cstdlib>

namespace params = syrup::params;

SyrupEditor::SyrupEditor (SyrupProcessor& processor)
    : juce::AudioProcessorEditor (&processor), processor_ (processor)
{
    setSize (1000, 620);
    setResizable (false, false);

    auto options = juce::WebBrowserComponent::Options {}
                       .withNativeIntegrationEnabled()
                       .withResourceProvider (&SyrupEditor::serveAsset)
                       .withEventListener ("uiEvent",
                                           [this] (juce::var payload) { handleUiEvent (std::move (payload)); });

#if JUCE_WINDOWS
    // The IE default backend cannot serve the embedded assets or run the
    // UI's modern JavaScript; use the statically linked WebView2 engine.
    options = options.withBackend (juce::WebBrowserComponent::Options::Backend::webview2);
#endif

    browser_ = std::make_unique<juce::WebBrowserComponent> (options);
    addAndMakeVisible (*browser_);

    // Mark dirty on any parameter change so host automation reaches the UI.
    auto state = processor_.getAPVTS().copyState();
    for (int i = 0; i < state.getNumChildren(); ++i)
    {
        const auto child = state.getChild (i);
        if (auto* parameter = processor_.getAPVTS().getParameter (child.getType().toString()))
        {
            auto listener = std::make_unique<ChangeFlagListener> (stateDirty_);
            parameter->addListener (listener.get());
            changeListeners_.emplace_back (parameter, std::move (listener));
        }
    }

    if (const char* devUrl = std::getenv ("SYRUP_UI_DEV_URL"))
        browser_->goToURL (devUrl);
    else
        browser_->goToURL (juce::WebBrowserComponent::getResourceProviderRoot());

    startTimerHz (20);
}

SyrupEditor::~SyrupEditor()
{
    stopTimer();

    for (auto& [parameter, listener] : changeListeners_)
        parameter->removeListener (listener.get());

    changeListeners_.clear();
}

void SyrupEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff181a20));
}

void SyrupEditor::resized()
{
    if (browser_ != nullptr)
        browser_->setBounds (getLocalBounds());
}

std::optional<juce::WebBrowserComponent::Resource> SyrupEditor::serveAsset (const juce::String& pathIn)
{
    auto path = pathIn;

    if (path.isEmpty() || path == "/")
        path = "/index.html";

    if (const int query = path.indexOfChar ('?'); query >= 0)
        path = path.substring (0, query);

    const auto* asset = syrup::assets::findAsset (path.toStdString());
    if (asset == nullptr)
        return std::nullopt;

    juce::WebBrowserComponent::Resource resource;
    resource.data.assign (reinterpret_cast<const std::byte*> (asset->data),
                          reinterpret_cast<const std::byte*> (asset->data + asset->size));
    resource.mimeType = mimeTypeFor (path);
    return resource;
}

juce::String SyrupEditor::mimeTypeFor (const juce::String& path)
{
    if (path.endsWith(".html")) return "text/html";
    if (path.endsWith(".js") || path.endsWith(".mjs")) return "text/javascript";
    if (path.endsWith(".css")) return "text/css";
    if (path.endsWith(".json") || path.endsWith(".map")) return "application/json";
    if (path.endsWith(".svg")) return "image/svg+xml";
    if (path.endsWith(".png")) return "image/png";
    if (path.endsWith(".jpg") || path.endsWith(".jpeg")) return "image/jpeg";
    if (path.endsWith(".woff2")) return "font/woff2";
    if (path.endsWith(".ico")) return "image/x-icon";
    return "application/octet-stream";
}

void SyrupEditor::handleUiEvent (juce::var payload)
{
    const auto* object = payload.getDynamicObject();
    if (object == nullptr)
        return;

    const juce::String action = object->getProperty ("action").toString();

    if (action == "paramChange")
    {
        handleParamChange (payload);
    }
    else if (action == "ready")
    {
        pushParamInfo();
        pushStateToUi();
        pushPresetList();
    }
    else if (action == "requestState")
    {
        pushStateToUi();
    }
    else if (action == "requestPresets")
    {
        pushPresetList();
    }
    else if (action == "requestTable")
    {
        pushTableData (object->getProperty ("osc").toString());
    }
    else if (action == "loadPreset")
    {
        processor_.loadPresetByName (object->getProperty ("name").toString());
        pushStateToUi();
    }
    else if (action == "savePreset")
    {
        processor_.saveCurrentPresetAs (object->getProperty ("name").toString());
        pushPresetList();
    }
    else if (action == "deletePreset")
    {
        processor_.deletePresetByName (object->getProperty ("name").toString());
        pushPresetList();
    }
}

void SyrupEditor::pushTableData (const juce::String& osc)
{
    if (browser_ == nullptr)
        return;

    const juce::String tableId = osc == "B" ? params::oscBTable : params::oscATable;
    auto* parameter = processor_.getAPVTS().getParameter (tableId);

    const auto* choice = dynamic_cast<juce::AudioParameterChoice*> (parameter);
    if (choice == nullptr)
        return;

    const int choiceIndex = choice->getIndex();
    const auto& tables = processor_.getFactoryTables();

    juce::String json { "{\"osc\":\"" + osc + "\",\"frames\":[" };

    if (choiceIndex > 0 && choiceIndex - 1 < static_cast<int> (tables.size()))
    {
        const auto& table = tables[static_cast<std::size_t> (choiceIndex - 1)];

        constexpr int maxFrames = 64;
        constexpr int samplesPerFrame = 128;
        const int stride = table.getFrames()[0].size() / samplesPerFrame;
        const int numFrames = std::min (table.getNumFrames(), maxFrames);

        for (int f = 0; f < numFrames; ++f)
        {
            json += (f == 0 ? juce::String () : juce::String (","));
            json += "[";
            const auto& frame = table.getFrames()[static_cast<std::size_t> (f)];

            for (int s = 0; s < samplesPerFrame; ++s)
            {
                const float sample = frame[static_cast<std::size_t> (s * stride)];
                if (s > 0)
                    json += ",";
                json += juce::String (sample, 4);
            }

            json += "]";
        }
    }

    json += "]}";

    browser_->emitEventIfBrowserIsVisible ("tableData", juce::var (juce::JSON::parse (json)));
}

void SyrupEditor::handleParamChange (juce::var payload)
{
    const auto* object = payload.getDynamicObject();
    if (object == nullptr)
        return;

    const juce::String id = object->getProperty ("id").toString();
    auto* parameter = processor_.getAPVTS().getParameter (id);

    if (parameter == nullptr)
        return;

    // The UI speaks display values (Hz, seconds, choice indices, ...); the
    // parameter's own range converts them, including any skew.
    const double value = static_cast<double> (object->getProperty ("value"));
    float normalised = 0.0f;

    if (auto* floatParam = dynamic_cast<juce::AudioParameterFloat*> (parameter))
    {
        normalised = floatParam->getNormalisableRange().convertTo0to1 (static_cast<float> (value));
    }
    else if (auto* intParam = dynamic_cast<juce::AudioParameterInt*> (parameter))
    {
        const auto& range = intParam->getNormalisableRange();
        normalised = range.end > range.start
                     ? static_cast<float> ((value - range.start) / (range.end - range.start))
                     : 0.0f;
    }
    else if (auto* choiceParam = dynamic_cast<juce::AudioParameterChoice*> (parameter))
    {
        const int count = static_cast<int> (choiceParam->choices.size());
        const int index = juce::jlimit (0, count - 1, static_cast<int> (value));
        normalised = count > 1 ? static_cast<float> (index) / static_cast<float> (count - 1) : 0.0f;
    }
    else if (dynamic_cast<juce::AudioParameterBool*> (parameter) != nullptr)
    {
        normalised = value >= 0.5 ? 1.0f : 0.0f;
    }
    else
    {
        return;
    }

    parameter->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, normalised));
}

void SyrupEditor::pushStateToUi()
{
    if (browser_ == nullptr)
        return;

    const auto json = processor_.getCurrentPresetJson();
    browser_->emitEventIfBrowserIsVisible ("state", juce::var (juce::JSON::parse (json)));
}

void SyrupEditor::pushParamInfo()
{
    if (browser_ == nullptr)
        return;

    auto state = processor_.getAPVTS().copyState();

    // Build the parameter metadata as JSON (display-safe: names and choices
    // contain no quotes or backslashes).
    juce::String json = "[";
    bool first = true;

    for (int i = 0; i < state.getNumChildren(); ++i)
    {
        const auto child = state.getChild (i);
        auto* parameter = processor_.getAPVTS().getParameter (child.getType().toString());
        if (parameter == nullptr)
            continue;

        juce::String entry = "{\"id\":\"" + child.getType().toString()
                             + "\",\"name\":\"" + parameter->getName (255) + "\"";

        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (parameter))
        {
            entry += ",\"type\":\"choice\",\"choices\":[";
            for (int c = 0; c < static_cast<int> (choice->choices.size()); ++c)
            {
                if (c > 0)
                    entry += ",";
                entry += "\"" + choice->choices[c] + "\"";
            }
            entry += "]";
        }
        else if (auto* intParam = dynamic_cast<juce::AudioParameterInt*> (parameter))
        {
            entry += ",\"type\":\"int\",\"min\":" + juce::String (intParam->getNormalisableRange().start)
                     + ",\"max\":" + juce::String (intParam->getNormalisableRange().end);
        }
        else if (dynamic_cast<juce::AudioParameterBool*> (parameter) != nullptr)
        {
            entry += ",\"type\":\"bool\"";
        }
        else if (auto* floatParam = dynamic_cast<juce::AudioParameterFloat*> (parameter))
        {
            const auto& range = floatParam->getNormalisableRange();
            entry += ",\"type\":\"float\",\"min\":" + juce::String (range.start, 7)
                     + ",\"max\":" + juce::String (range.end, 7);

            // Flag exponentially skewed (log) ranges so the UI maps knob
            // positions logarithmically; detected by comparing the range's
            // midpoint against the linear midpoint.
            const double mid = range.convertFrom0to1 (0.5);
            if (std::abs (mid - 0.5 * (range.start + range.end)) > 1e-4 * (std::abs (mid) + 1.0))
                entry += ",\"log\":true";
        }
        else
        {
            continue;
        }

        entry += "}";
        json += (first ? "" : ",") + entry;
        first = false;
    }

    json += "]";

    browser_->emitEventIfBrowserIsVisible ("paramInfo", juce::var (juce::JSON::parse (json)));
}

void SyrupEditor::pushPresetList()
{
    if (browser_ == nullptr)
        return;

    browser_->emitEventIfBrowserIsVisible ("presetList",
                                           juce::var (juce::JSON::parse (processor_.getPresetListJson())));
}

void SyrupEditor::timerCallback()
{
    if (stateDirty_.exchange (false))
        pushStateToUi();
}