// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "KickEngine.h"
#include "SnareEngine.h"
#include "FmCymbal.h"
#include "TomEngine.h"
#include "PercVoices.h"
#include "Poly.h"
#include "BusProcessing.h"
#include "Product.h"
#include <vector>
#include "PadMap.h"
#include "NoteMap.h"
#include "Parameters.h"
#include "PatchManager.h"
#include "Sequencer.h"
#include <array>
#include <atomic>

class SynthProcessor : public juce::AudioProcessor
{
public:
    SynthProcessor();
    ~SynthProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    static BusesProperties makeBuses();
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return Product::name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }

    // Not exposed to the host - see PluginProcessor.cpp.
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    PatchManager patches { apvts };

    //==============================================================================
    // Pad (note) MIDI learn - used by the editor on the message thread. Lock-free.
    NoteMap noteMap;

    void armLearn (int pad)          { learnCcParam.store (-1); learnPad.store (pad); }   // -1 cancels
    int  getArmedPad() const         { return learnPad.load(); }
    int  getLearnCount() const       { return learnCount.load(); }
    int  getLastLearnedNote() const  { return lastLearnedNote.load(); }
    int  getHitCount (int pad) const { return hitCount[static_cast<size_t> (pad)].load (std::memory_order_relaxed); }
    void auditionPad (int pad);

    //==============================================================================
    // Knob (CC) MIDI learn. Params are addressed by their index in Params::specs.
    static int paramIndexForId (const juce::String& id);

    void armCcLearn (int paramIndex)    { learnPad.store (-1); learnCcParam.store (paramIndex); }   // -1 cancels
    int  getArmedCcParam() const        { return learnCcParam.load(); }
    int  getCcLearnCount() const        { return ccLearnCount.load(); }
    int  getLastLearnedCc() const       { return lastLearnedCc.load(); }
    int  ccForParam (int paramIndex) const;          // -1 if none
    void clearCcForParam (int paramIndex);
    void clearAllCcs();

    void cancelAllLearning()            { learnPad.store (-1); learnCcParam.store (-1); learnSlot.store (-1); }

    //==============================================================================
    // Step sequencer (SEQ VIEW). Ported from Dzira: 16 pattern slots x 16 tracks (one per pad) x 64 steps,
    // locked to the DAW's transport, with the synth's own clock (PLAY) while the DAW is stopped.
    dseq::Sequencer sequencer;

    // Sequencer parameters: automatable, saved with the project, NOT part of patches (patches are sounds).
    static constexpr const char* seqSourceId = "seq_source";   // 0 Internal, 1 MIDI, 2 Both
    static constexpr const char* seqTempoId  = "seq_tempo";    // own clock tempo, 40-300 BPM
    static constexpr const char* seqSyncId   = "seq_sync";     // own clock follows the DAW's tempo if it reports one
    static juce::String seqMuteId (int track);                 // "seq_mute_kick" ...
    static juce::String seqSoloId (int track);
    static const char* trackKey (int track);                   // "kick", "snare", ... (PadMap order)

    // Pattern trigger keys: each slot has its own MIDI note (unique; taking another slot's key swaps them).
    // Holding the key plays that slot in sync with the host. Defaults 84-99 (C5-D#6, middle C = C3), clear of every pad layout.
    static constexpr int firstSlotKey = 84;
    int  getSlotKey (int slot) const    { return slotKeys[static_cast<size_t> (slot)].load(); }
    int  slotForNote (int note) const noexcept;
    void assignSlotKey (int slot, int note);   // also takes the note away from any pad
    void resetSlotKeys();
    void armSlotLearn (int slot)        { learnPad.store (-1); learnCcParam.store (-1); learnSlot.store (slot); }   // -1 cancels
    int  getArmedSlot() const           { return learnSlot.load(); }
    void assignPadNote (int pad, int note)   // a pad takes this note (from any trigger key, too)
    {
        for (auto& k : slotKeys)
            if (k.load() == note) k.store (-1);
        noteMap.learn (note, pad);
    }

    std::atomic<bool> playRequested { false };    // PLAY: run on the own clock while the DAW is stopped
    std::atomic<bool> uiFreeRunning { false };    // true while that clock runs
    std::atomic<double> uiTempo { 120.0 };        // tempo in use
    std::atomic<bool> uiHostTempoKnown { false };
    std::atomic<bool> recEnabled { false };       // REC: played pads are written into the playing pattern
    std::atomic<int> recordedHits { 0 };          // bumped on each recorded hit
    std::atomic<uint32_t> rollShots { 0 };        // live roll pressed while nothing plays: one hit per bit

    void markStateChanged();                      // tells the host the project changed (patterns aren't parameters)

    juce::ValueTree patternsToTree() const;
    void patternsFromTree (const juce::ValueTree&);

    // Pattern files (.dspat, message thread). A pattern SET holds all 16 slots + the song; a single
    // PATTERN file holds one slot and loads into whichever slot you pick. Named saves go to
    // getPatternFolder(), like patches; the editor shows the set's name and a * when it has changed.
    static juce::File getPatternFolder();
    static constexpr const char* patternFileExtension = ".dspat";
    struct PatternFileInfo { juce::File file; juce::String name; bool single = false; };
    static std::vector<PatternFileInfo> listPatternFiles();
    static juce::File patternFileFor (const juce::String& name) { return getPatternFolder().getChildFile (name).withFileExtension (patternFileExtension); }
    bool savePatternSet (const juce::File&);                 // all slots + song; becomes the current set
    bool saveSinglePattern (int slot, const juce::File&);    // one slot
    enum class PatternLoad { Failed, Set, Single };
    PatternLoad loadPatternFile (const juce::File&, int slotForSingle);   // a set replaces everything
    void newPatternSet();                                    // clear every slot and the song
    juce::String getPatternSetName() const   { return patternSetName; }
    bool patternsModified() const;
    void markPatternsSaved();                                // current contents = what's on disk

    //==============================================================================
    // Meters for the editor (peak, linear unless noted).
    float getMeter (int channel) const  { return meters[static_cast<size_t> (channel & 1)].load (std::memory_order_relaxed); }
    float getPadPeak (int pad) const    { return padPeaks[static_cast<size_t> (pad)].load (std::memory_order_relaxed); }
    float getPadVelocity (int pad) const { return padVelocity[static_cast<size_t> (pad)].load (std::memory_order_relaxed); }
    float getTubeGlow() const           { return tubeGlow.load (std::memory_order_relaxed); }
    float getGainReductionDb() const    { return compGr.load (std::memory_order_relaxed); }
    uint32_t getOwnOutputMask() const   { return ownOutputMask.load (std::memory_order_relaxed); }   // pads on their own outputs

    // Voice presets (one instrument at a time, by category) - message thread.
    void applyVoicePreset (int pad, int presetIndex);
    std::array<juce::String, PadMap::numPads> voicePresetName;   // last preset loaded per pad (display only)

    // Editor state saved with the session (message thread only).
    int   uiView  = 0;       // 0 = rack view, 1 = pad view, 2 = seq view, 3 = master view
    int   uiBar   = 0;       // bar shown in the seq view (0-1)
    float uiScale = 0.8f;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void updateVoiceParams();
    template <typename Fire>
    void handleMidi (const juce::MidiMessage& m, int pos, int numSamples, dseq::Sequencer::Source source, Fire& fire);
    void queueHit (int pos, int pad, float velocity, int numSamples);
    void addEvent (int pos, int pad, float velocity);
    void resetAllVoices();
    void handleController (int cc, int value);
    void triggerPad (int pad, float velocity);
    float pv (int index) const { return raw[static_cast<size_t> (index)]->load(); }
    static int indexFor (const char* prefix, const char* suffix);
    void buildIndexTable();

    juce::String ccMapToString() const;
    void ccMapFromString (const juce::String&);

    static constexpr const char* noteMapProperty = "padNoteMap";
    static constexpr const char* ccMapProperty   = "ccMap";
    static constexpr const char* uiViewProperty  = "uiView";
    static constexpr const char* uiScaleProperty = "uiScale";
    static constexpr const char* uiBarProperty   = "uiBar";
    static constexpr const char* slotKeysProperty = "slotKeys";
    static constexpr const char* sequencerTag    = "Sequencer";
    static constexpr const char* patternSetProperty = "patternSetName";
    static constexpr const char* patternSetModifiedProperty = "patternSetModified";
    juce::String patternContent() const;
    static void patternFromTree (const juce::ValueTree& patternNode, dseq::Pattern&);     // the patterns + song, without view state (for "modified")
    juce::String patternSetName, patternSnapshot;
    bool patternsForcedModified = false;
    static constexpr const char* patchNameProperty = "patchName";
    static constexpr const char* patchModifiedProperty = "patchModified";
    static constexpr int numCcs = 120;    // CC 120-127 are channel-mode messages, never mapped

    std::array<juce::RangedAudioParameter*, static_cast<size_t> (Params::numParams)> paramList {};
    std::array<std::atomic<float>*, static_cast<size_t> (Params::numParams)> raw {};

    // parameter indices per voice, in Params::specs order of the voice's group
    std::array<std::array<int, 12>, PadMap::numPads> voiceIx {};
    std::array<int, PadMap::numPads> sendIx {};
    struct BusIx { int tubeOn, tubeDrive, tubeBias, tubeMix, tubeOut, tAttack, tSustain, compOn, compThresh, compRatio,
                   compAttack, compRelease, compMix, roomSize, roomDamp, roomLevel, width, mono, level, protect; } bx {};

    std::atomic<int> learnPad { -1 }, learnCount { 0 }, lastLearnedNote { -1 };
    std::atomic<int> learnCcParam { -1 }, ccLearnCount { 0 }, lastLearnedCc { -1 };
    std::atomic<int> learnSlot { -1 };
    std::array<std::atomic<int>, dseq::kPatternSlots> slotKeys;
    std::array<int8_t, 128> noteHolds {};   // audio thread: slot each held note started (-1 none)
    std::atomic<float>* seqSource = nullptr;
    std::atomic<float>* seqTempo = nullptr;
    std::atomic<float>* seqSync = nullptr;
    std::array<std::atomic<float>*, dseq::kSeqTracks> seqMutes {}, seqSolos {};
    double currentRate = 44100.0, hostBpm = 120.0, freePpq = 0.0;
    bool hostTempoKnown = false, wasTransportPlaying = false, freeRunning = false;
    std::array<std::atomic<int>, numCcs> ccToParam;
    std::array<std::atomic<int>, PadMap::numPads> hitCount {};
    std::array<std::atomic<bool>, PadMap::numPads> pendingAudition {};
    std::array<std::atomic<float>, 2> meters {};

    // Voices: each instrument owns several (overlapping hits, natural cymbal tails)
    Poly<KickEngine, 2>   kick1 { 11u }, kick2 { 12u };
    Poly<SnareEngine, 3>  snare1 { 21u }, snare2 { 22u };
    Poly<FmCymbal, 3>     closedHat { 31u };
    Poly<FmCymbal, 4>     openHat { 32u }, ride { 33u }, crash { 34u };
    Poly<TomEngine, 3>    loTom { 41u }, hiTom { 42u };
    Poly<RimVoice, 3>     rim { 51u };
    Poly<ClapVoice, 2>    clap { 52u };
    Poly<ShakerVoice, 3>  shaker { 53u };
    Poly<BellVoice, 3>    bell { 54u };
    Poly<ZapVoice, 2>     zap { 55u };
    Poly<PhantomVoice, 2> phantom { 56u };

    template <typename Fn> void forPad (int pad, Fn&& fn);   // calls fn (voice) for the pad's Poly

    // drum bus
    DrumBus::Room room;
    DrumBus::Tube12AX7 tube;
    DrumBus::TransientShaper transient;
    DrumBus::Compressor comp;
    DrumBus::Width width;
    std::array<std::array<DrumBus::Delay, 2>, PadMap::numPads> ownDelay;   // pad outputs: aligned with the tube's latency

    // per-pad render buffers (stereo) and the room send
    std::array<std::vector<float>, PadMap::numPads * 2> padBuf;
    std::array<bool, PadMap::numPads> padUsed {};
    void renderPads (int start, int end) noexcept;
    std::array<std::atomic<float>, PadMap::numPads> padPeaks {}, padVelocity {};
    std::atomic<float> tubeGlow { 0.0f }, compGr { 0.0f };
    std::atomic<uint32_t> ownOutputMask { 0 };

    // hits for the current block, and hits the engine delayed past its end
    struct Event   { int pos; int pad; float velocity; };
    struct Pending { juce::int64 time; int pad; float velocity; };
    std::array<Event, 256> events {};
    std::array<Pending, 64> pending {};
    int numEvents = 0, numPending = 0;
    juce::int64 sampleClock = 0;
    std::vector<float> sendBuffer;
    int blockCapacity = 0;
    void ensureCapacity (int n);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SynthProcessor)
};
