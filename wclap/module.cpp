/*
    Generative MIDI as module.wasm: the original's processor, wrapped by the kit's plugin.cpp. GENERATIVE_MIDI_HEADLESS leaves
    out the editor, which is ui.wasm (editor.cpp). sync.h lists what the two exchange beside parameters and states.
*/

#include "sync.h"

#include <wclap_juce/plugin.h>

#include <clap/plugin-features.h>

#include <optional>

namespace
{
using namespace generative_midi_sync;

/** Runs on the main thread, while the audio thread may be processing. */
struct Page final : wclap_juce::PageExtension
{
    void receive (juce::AudioProcessor& processor, std::uint8_t type, const void* payload, std::size_t size) override
    {
        auto& p = static_cast<GenerativeMIDIProcessor&> (processor);

        if (type == kFile)
        {
            getFiles (p).receive (payload, size);
        }
        else if (type == kPreset)
        {
            if (size <= 1024)
                presetName = juce::String::fromUTF8 (static_cast<const char*> (payload), (int) size);
        }
        else if (type == kLayers)
        {
            getLayers (p).receive (payload, size);
            pageEditedState = true;
        }
    }

    void opened() override
    {
        if (files)
            files->forget();
        justOpened = true;
    }

    void update (juce::AudioProcessor& processor, const Sender& send) override
    {
        auto& p = static_cast<GenerativeMIDIProcessor&> (processor);

        if (justOpened)
        {
            if (! getFiles (p).sendChanges ([&] (const auto& frame) { send (kFile, frame.data(), frame.size()); }, 1 << 20))
                return;

            justOpened = false;
            send (kPreset, presetName.toRawUTF8(), presetName.getNumBytesAsUTF8());
            getLayers (p).assumeSent(); // the page has just got the state
            sentStatus.reset();
        }

        // The engine fills an empty first layer when it is activated
        getLayers (p).sendChanges ([&] (const void* data, size_t size) { send (kLayers, data, size); });

        if (const auto status = WebDisplay::read (p); ! sentStatus || std::memcmp (&status, &*sentStatus, sizeof (status)) != 0)
        {
            sentStatus = status;
            send (kStatus, &status, sizeof (status));
        }

        MidiActivityEvent notes[MidiActivityLog::kMaxEvents];
        if (const auto count = p.getMidiActivityLog().pop (notes, MidiActivityLog::kMaxEvents); count > 0)
            send (kNotes, notes, (size_t) count * sizeof (MidiActivityEvent));
    }

private:
    wclap_juce::FileSync& getFiles (GenerativeMIDIProcessor& p)
    {
        if (! files)
            files.emplace (p.getPresetManager().getPresetDirectory());
        return *files;
    }

    LayerSync& getLayers (GenerativeMIDIProcessor& p)
    {
        if (! layers)
            layers.emplace (p.getPolyrhythmEngine());
        return *layers;
    }

    std::optional<wclap_juce::FileSync> files;
    std::optional<LayerSync> layers;
    std::optional<Status> sentStatus;
    juce::String presetName;
    bool justOpened = false;
};
} // namespace

std::unique_ptr<wclap_juce::PageExtension> wclap_juce::createPageExtension() { return std::make_unique<Page>(); }

const wclap_juce::PluginInfo& wclap_juce::getPluginInfo()
{
    static const char* const features[] = { CLAP_PLUGIN_FEATURE_NOTE_EFFECT, nullptr };

    static const PluginInfo info {
        "com.opensource.generativemidi", // the original's bundle id, it has no CLAP
        "Generative MIDI",
        "OpenSource",
        "https://github.com/joshband/GenerativeMIDI",
        JucePlugin_VersionString,
        "Plays notes from Euclidean rhythms, polyrhythms, Markov chains, cellular automata and chaos",
        features,
        "/ui/index.html",
        1280,
        760
    };

    return info;
}
