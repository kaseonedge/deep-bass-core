#include "deepbass/DeepBassEngine.h"
#include "deepbass/FactoryPresets.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <chrono>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace {

struct NoteEvent {
    double startBeat;
    double endBeat;
    int    midiNote;
    float  velocity;
};

void renderClip(
    const deepbass::FactoryPreset& preset,
    double bpm,
    int totalBars,
    const std::vector<NoteEvent>& notes,
    const std::filesystem::path& outPath
) {
    constexpr double kSampleRate = 48000.0;
    constexpr int    kBlockSize  = 128;

    deepbass::DeepBassEngine engine;
    engine.prepare(kSampleRate, kBlockSize);
    engine.setTempoBpm(bpm);

    const double totalBeats   = static_cast<double>(totalBars * 4);
    const double totalSec     = (60.0 / bpm) * totalBeats + 0.5; // +0.5s tail
    const int    totalSamples = static_cast<int>(std::ceil(totalSec * kSampleRate));

    juce::AudioBuffer<float> buffer(2, totalSamples);
    buffer.clear();

    const auto tStart = std::chrono::steady_clock::now();

    int samplePos = 0;
    while (samplePos < totalSamples) {
        const int n = std::min(kBlockSize, totalSamples - samplePos);
        const double blockStartBeat = (static_cast<double>(samplePos) / kSampleRate) * (bpm / 60.0);
        const double blockEndBeat   = (static_cast<double>(samplePos + n) / kSampleRate) * (bpm / 60.0);

        for (const auto& ev : notes) {
            if (ev.startBeat >= blockStartBeat && ev.startBeat < blockEndBeat) {
                engine.handleNoteOn(ev.midiNote, ev.velocity, preset.params);
            }
            if (ev.endBeat >= blockStartBeat && ev.endBeat < blockEndBeat) {
                engine.handleNoteOff(ev.midiNote);
            }
        }

        engine.process(
            buffer.getWritePointer(0) + samplePos,
            buffer.getWritePointer(1) + samplePos,
            n,
            preset.params
        );
        samplePos += n;
    }

    const auto tEnd = std::chrono::steady_clock::now();
    const double wallSec = std::chrono::duration<double>(tEnd - tStart).count();
    const double cpuPct  = (wallSec / totalSec) * 100.0;

    juce::WavAudioFormat wav;
    std::unique_ptr<juce::FileOutputStream> stream(new juce::FileOutputStream(juce::File(outPath.string())));
    if (!stream->openedOk()) {
        std::cerr << "Failed to open " << outPath << "\n";
        return;
    }
    stream->setPosition(0);
    stream->truncate();

    std::unique_ptr<juce::AudioFormatWriter> writer(
        wav.createWriterFor(stream.get(), kSampleRate, 2, 24, {}, 0)
    );
    if (!writer) {
        std::cerr << "Failed to create WAV writer for " << outPath << "\n";
        return;
    }
    stream.release(); // writer owns stream
    writer->writeFromAudioSampleBuffer(buffer, 0, totalSamples);

    std::cout << "Rendered " << preset.name
              << " (" << preset.archetype << ") -> " << outPath.filename().string()
              << " | latency=" << engine.getLatencySamples() << " smp"
              << " | realtime CPU=" << cpuPct << "%\n";
}

} // namespace

int main(int argc, char** argv) {
    std::filesystem::path outDir = "./bench_wavs/raw";
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::string(argv[i]) == "--out") {
            outDir = argv[i + 1];
        }
    }
    std::filesystem::create_directories(outDir);

    const auto presets = deepbass::makeFactoryPresets();

    // Liquid DnB / Neuro Reese phrase with octave jumps & legato overlaps (Eb minor, 174 BPM)
    const std::vector<NoteEvent> dnbPhrase = {
        {0.0, 3.8, 35, 0.9f},  // B1 (VI)
        {3.5, 6.0, 47, 0.9f},  // B2 octave jump (legato overlap)
        {6.0, 8.0, 39, 0.9f},  // Eb2 (i)
        {8.0, 11.8, 44, 0.9f}, // Ab2 (iv)
        {11.5, 14.0, 42, 0.9f},// Gb2 (III)
        {14.0, 15.8, 39, 0.9f} // Eb2
    };

    // Minimal DnB roller sustained notes (E1 / G1, 174 BPM)
    const std::vector<NoteEvent> minimalPhrase = {
        {0.0, 7.5, 40, 0.95f}, // E2 (pitched -2 oct -> E0/E1)
        {8.0, 11.5, 43, 0.95f},
        {12.0, 15.5, 38, 0.95f}
    };

    // Dark Dubstep wub sustained D1 (140 BPM)
    const std::vector<NoteEvent> dubstepPhrase = {
        {0.0, 7.8, 38, 1.0f},  // D2 (-1 oct -> D1)
        {8.0, 11.8, 41, 1.0f}, // F2
        {12.0, 15.8, 38, 1.0f}
    };

    // Deep House rhythmic pluck / sub pattern (124 BPM)
    const std::vector<NoteEvent> housePhrase = {
        {0.0, 0.6, 53, 0.9f}, {0.75, 1.3, 53, 0.85f}, {1.5, 2.2, 56, 0.9f}, {2.5, 3.2, 55, 0.85f},
        {4.0, 4.6, 53, 0.9f}, {4.75, 5.3, 53, 0.85f}, {5.5, 6.2, 60, 0.9f}, {6.5, 7.5, 58, 0.85f},
        {8.0, 8.6, 53, 0.9f}, {8.75, 9.3, 53, 0.85f}, {9.5, 10.2, 56, 0.9f}, {10.5, 11.2, 55, 0.85f},
        {12.0, 13.0, 51, 0.9f}, {13.5, 15.5, 53, 0.9f}
    };

    renderClip(presets[0], 174.0, 4, dnbPhrase,     outDir / "01_LiquidDnBReese.wav");
    renderClip(presets[1], 174.0, 4, minimalPhrase, outDir / "02_MinimalDeepBass.wav");
    renderClip(presets[2], 140.0, 4, dubstepPhrase, outDir / "03_DarkDubstepWub.wav");
    renderClip(presets[3], 124.0, 4, housePhrase,   outDir / "04_DeepHouseFMPluck.wav");
    renderClip(presets[4], 124.0, 4, housePhrase,   outDir / "05_DeepHouseResoSub.wav");
    renderClip(presets[5], 174.0, 4, dnbPhrase,     outDir / "06_NeuroNotchReese.wav");

    return 0;
}
