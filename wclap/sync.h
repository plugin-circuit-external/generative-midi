/*
    What the editor (ui.wasm) and the engine (module.wasm) exchange beside parameters and states. Both sides hold a complete
    GenerativeMIDIProcessor. The editor's never plays: it is what the editor edits and shows.

        file     both           a preset of the user, see wclap_juce/file_sync.h
        preset   both           the current preset's name in UTF-8. Back once, when a page opens, after the files
        layers   both           u8 1 = start at their phase, as after loading a preset; the polyrhythm layers as a ValueTree
        status   module -> UI   Status, when it has changed
        notes    module -> UI   MidiActivityEvent[], the notes for the activity pane

    Everything here runs on the main thread.
*/

#pragma once

#include "PluginProcessor.h"

#include <wclap_juce/file_sync.h>
#include <wclap_juce/protocol.h>

#include <cstring>

/** What the editor shows of the playing engine, about 30 times a second. */
struct Status
{
    int32_t step, isAdvancing;
    uint32_t noteCount;

    uint32_t historySerial; // Markov: the last notes, the newest first
    int32_t historyCount, history[16];
    int32_t lastProbNote;

    int32_t cellGeneration, cellCount;
    uint32_t cells[2];

    float stochasticValue, stochasticTertiary;
    int32_t layerSteps[PolyrhythmEngine::kMaxLayers];
};

/** A friend of the engines: they have no setters for what they play. */
struct WebDisplay
{
    static Status read (GenerativeMIDIProcessor& p)
    {
        Status s {};
        s.step = p.getCurrentStep();
        s.isAdvancing = p.isClockAdvancing() ? 1 : 0;
        s.noteCount = p.getNoteActivityCount();

        auto& algorithmic = p.getAlgorithmicEngine();
        s.historySerial = algorithmic.getHistorySerial();
        s.historyCount = juce::jmin (16, algorithmic.getHistoryCount());
        for (int i = 0; i < s.historyCount; ++i)
            s.history[i] = algorithmic.getHistoryNoteFromNewest (i);
        s.lastProbNote = algorithmic.getLastProbNote();

        bool cells[64] {};
        int count = 0;
        s.cellGeneration = algorithmic.getCellularAutomaton().copyCells (cells, 64, count);
        s.cellCount = count;
        for (int i = 0; i < count; ++i)
            s.cells[i / 32] |= (cells[i] ? 1u : 0u) << (i % 32);

        s.stochasticValue = p.getStochasticEngine().getCurrentValue();
        s.stochasticTertiary = p.getStochasticEngine().getTertiaryValue();

        for (int i = 0; i < PolyrhythmEngine::kMaxLayers; ++i)
            s.layerSteps[i] = p.getPolyrhythmEngine().getCurrentStep (i);
        return s;
    }

    static void show (GenerativeMIDIProcessor& p, const Status& s)
    {
        p.lastSubdivisionStep = juce::jmax (0, (int) s.step);
        p.clockAdvancing = s.isAdvancing != 0;
        p.noteActivityCounter = s.noteCount;

        auto& algorithmic = p.algorithmicEngine;
        algorithmic.historyCount = juce::jlimit (0, 16, (int) s.historyCount);
        algorithmic.historyWrite = algorithmic.historyCount;
        for (int i = 0; i < algorithmic.historyCount; ++i)
            algorithmic.noteHistory[algorithmic.historyCount - 1 - i] = juce::jlimit (0, 127, (int) s.history[i]);
        algorithmic.historySerial = s.historySerial;
        algorithmic.lastProbNote = juce::jlimit (0, 127, (int) s.lastProbNote);

        auto& automaton = algorithmic.cellularAutomaton;
        automaton.bits = (uint64_t) s.cells[1] << 32 | s.cells[0];
        automaton.sizeBits = juce::jlimit (0, 64, (int) s.cellCount);
        automaton.generation = s.cellGeneration;

        p.stochasticEngine.currentValue = s.stochasticValue;
        p.stochasticEngine.tertiaryValue = s.stochasticTertiary;

        for (int i = 0; i < PolyrhythmEngine::kMaxLayers; ++i)
            p.polyrhythmEngine.play[(size_t) i].step = juce::jlimit (0, 127, (int) s.layerSteps[i]);
    }

    /** Changes when the layers have to start at their phase again: after loading them, or removing one. */
    static unsigned getLoadId (const PolyrhythmEngine& engine) { return engine.current.load()->loadId; }
};

namespace generative_midi_sync
{
enum Frame : uint8_t
{
    kFile = juce::webclap::protocol::firstPluginType,
    kPreset,
    kLayers,
    kStatus,
    kNotes
};

//==============================================================================
/** The polyrhythm layers of one side, and what the other has. A whole state would do for them too, but it starts them again. */
class LayerSync
{
public:
    explicit LayerSync (PolyrhythmEngine& e) : engine (e) { assumeSent(); }

    /** The other side has what is here now: they come with a state, too. */
    void assumeSent()
    {
        sent.clear();
        for (int i = 0; i < engine.getNumLayers(); ++i)
            sent.push_back (*engine.getLayer (i));
        sentLoadId = WebDisplay::getLoadId (engine);
    }

    /** Sends them if they have changed. */
    template <typename Send>
    void sendChanges (Send&& send)
    {
        const auto isLoaded = WebDisplay::getLoadId (engine) != sentLoadId;
        if (! isLoaded && ! hasChanged())
            return;

        juce::MemoryOutputStream stream;
        stream.writeByte (isLoaded ? 1 : 0);
        engine.toValueTree().writeToStream (stream);
        assumeSent();
        send (stream.getData(), stream.getDataSize());
    }

    void receive (const void* data, size_t size)
    {
        if (size < 2 || size > 1 << 20)
            return;

        const auto* bytes = static_cast<const char*> (data);
        engine.loadFromValueTree (juce::ValueTree::readFromData (bytes + 1, size - 1), bytes[0] != 0);
        assumeSent();
    }

private:
    bool hasChanged() const
    {
        if ((int) sent.size() != engine.getNumLayers())
            return true;

        for (size_t i = 0; i < sent.size(); ++i)
        {
            const auto &a = sent[i], &b = *engine.getLayer ((int) i);
            if (a.division != b.division || a.length != b.length || a.phase != b.phase || a.enabled != b.enabled
                || a.pitchOffset != b.pitchOffset || a.velocityMultiplier != b.velocityMultiplier || a.pattern != b.pattern
                || a.velocities != b.velocities || a.pitches != b.pitches)
                return true;
        }
        return false;
    }

    PolyrhythmEngine& engine;
    std::vector<PolyrhythmLayer> sent;
    unsigned sentLoadId = 0;
};
} // namespace generative_midi_sync
