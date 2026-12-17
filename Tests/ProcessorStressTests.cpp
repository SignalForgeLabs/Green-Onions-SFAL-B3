#include "PluginProcessor.h"

#include <juce_core/juce_core.h>
#include <juce_audio_basics/juce_audio_basics.h>

#include <array>
#include <cassert>
#include <cmath>
#include <iostream>
#include <random>
#include <vector>

using namespace GreenOnions;

namespace
{

void setParamPlain(juce::AudioProcessorValueTreeState& apvts, const char* id, float plainValue)
{
    if (auto* p = apvts.getParameter(id))
        p->setValueNotifyingHost(p->convertTo0to1(plainValue));
}

void assertBufferClean(const juce::AudioBuffer<float>& buf, const char* context)
{
    for (int ch = 0; ch < buf.getNumChannels(); ++ch)
    {
        const float* data = buf.getReadPointer(ch);
        for (int i = 0; i < buf.getNumSamples(); ++i)
        {
            const float v = data[i];
            if (!std::isfinite(v))
            {
                std::cerr << "FAIL [" << context << "]: non-finite sample " << v
                          << " at ch=" << ch << " i=" << i << "\n";
                std::abort();
            }
            if (std::fpclassify(v) == FP_SUBNORMAL)
            {
                std::cerr << "FAIL [" << context << "]: denormal/subnormal sample " << v
                          << " at ch=" << ch << " i=" << i << "\n";
                std::abort();
            }
        }
    }
}

} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    std::cout << "Running Green Onions Headless Processor RT-Safety & Anti-Click Stress Tests...\n";

    GreenOnionsAudioProcessor proc;
    auto& apvts = proc.getAPVTS();

    // -------------------------------------------------------------------------
    // Test 1: Sample-rate switching (44.1 kHz -> 96 kHz -> 48 kHz) & variable
    //         non-power-of-two block sizes (32, 100, 300, 512, 2048) with
    //         extreme parameter jumps & bypass toggles.
    // -------------------------------------------------------------------------
    const std::array<double, 3> sampleRates = { 44100.0, 96000.0, 48000.0 };
    const std::array<int, 5>    blockSizes  = { 32, 100, 300, 512, 2048 };

    std::mt19937 rng(0xB3122147u);
    std::uniform_real_distribution<float> dist01(0.0f, 1.0f);

    float globalMaxStep = 0.0f;

    for (double sr : sampleRates)
    {
        proc.releaseResources();
        proc.prepareToPlay(sr, 2048);

        // Hold an active rich chord across Upper, Lower, and Pedals so any hard bypass
        // or parameter snap would immediately produce a loud waveform discontinuity!
        juce::MidiBuffer initMidi;
        initMidi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.9f), 0);
        initMidi.addEvent(juce::MidiMessage::noteOn(1, 64, 0.9f), 0);
        initMidi.addEvent(juce::MidiMessage::noteOn(1, 67, 0.9f), 0);
        initMidi.addEvent(juce::MidiMessage::noteOn(2, 48, 0.85f), 0);
        initMidi.addEvent(juce::MidiMessage::noteOn(3, 36, 0.9f), 0);

        juce::AudioBuffer<float> warmup(2, 512);
        proc.processBlock(warmup, initMidi);
        assertBufferClean(warmup, "warmup");

        float prevL = warmup.getSample(0, warmup.getNumSamples() - 1);
        float prevR = warmup.getSample(1, warmup.getNumSamples() - 1);

        // Run 40 blocks of randomized variable sizes with extreme automation & bypass toggles
        for (int b = 0; b < 40; ++b)
        {
            const int numSamples = blockSizes[static_cast<size_t>(b) % blockSizes.size()];

            // Slam continuous parameters & discrete bypass/mode switches to extremes every block
            setParamPlain(apvts, Params::kMasterGain,         (b % 2 == 0) ? 0.95f : 0.25f);
            setParamPlain(apvts, Params::kDrive,              (b % 2 == 0) ? 1.0f  : 0.05f);
            setParamPlain(apvts, Params::kSwell,              (b % 3 == 0) ? 1.0f  : 0.15f);
            setParamPlain(apvts, Params::kReverbMix,          (b % 2 == 0) ? 0.85f : 0.0f);
            setParamPlain(apvts, Params::kReverbDecay,        (b % 2 == 0) ? 0.95f : 0.1f);
            setParamPlain(apvts, Params::kLeslieOn,           (b % 3 == 0) ? 0.0f  : 1.0f);
            setParamPlain(apvts, Params::kLeslieCabinetModel, (b % 2 == 0) ? 1.0f  : 0.0f);
            setParamPlain(apvts, Params::kLeslieSpeed,        static_cast<float>(b % 3));
            setParamPlain(apvts, Params::kMicSpread,          dist01(rng));
            setParamPlain(apvts, Params::kMicDistance,        dist01(rng));
            setParamPlain(apvts, Params::kHornBalance,        dist01(rng));
            setParamPlain(apvts, Params::kMicLType,           static_cast<float>(b % 4));
            setParamPlain(apvts, Params::kMicRType,           static_cast<float>((b + 2) % 4));
            setParamPlain(apvts, Params::kMicLX,              0.15f + 0.70f * dist01(rng));
            setParamPlain(apvts, Params::kMicLY,              0.15f + 0.70f * dist01(rng));
            setParamPlain(apvts, Params::kMarshallOn,         (b % 2 == 0) ? 1.0f  : 0.0f);
            setParamPlain(apvts, Params::kMarshallGain,       (b % 2 == 0) ? 0.95f : 0.1f);
            setParamPlain(apvts, Params::kMarshallTone,       (b % 2 == 0) ? 0.95f : 0.05f);
            setParamPlain(apvts, Params::kMarshallMix,        (b % 2 == 0) ? 0.90f : 0.0f);
            setParamPlain(apvts, Params::kAmpSm57X,           0.20f + 0.30f * dist01(rng));
            setParamPlain(apvts, Params::kAmpSm57Y,           0.20f + 0.50f * dist01(rng));
            setParamPlain(apvts, Params::kAmpC414X,           0.20f + 0.30f * dist01(rng));
            setParamPlain(apvts, Params::kAmpC414Y,           0.20f + 0.50f * dist01(rng));
            setParamPlain(apvts, Params::kVCMode,             static_cast<float>((b * 2) % 7));
            setParamPlain(apvts, Params::kUpperVCOn,          (b % 2 == 0) ? 1.0f  : 0.0f);
            setParamPlain(apvts, Params::kLowerVCOn,          (b % 2 == 1) ? 1.0f  : 0.0f);
            setParamPlain(apvts, Params::kPercOn,             (b % 2 == 0) ? 1.0f  : 0.0f);
            setParamPlain(apvts, Params::kPercSoft,           (b % 3 == 0) ? 1.0f  : 0.0f);
            setParamPlain(apvts, Params::kOrganModel,         static_cast<float>(b % 5));
            setParamPlain(apvts, Params::kUpperDrawbarIds[0], (b % 2 == 0) ? 8.0f  : 0.0f);
            setParamPlain(apvts, Params::kUpperDrawbarIds[2], (b % 2 == 0) ? 8.0f  : 0.0f);

            juce::AudioBuffer<float> buf(2, numSamples);
            juce::MidiBuffer midi;
            proc.processBlock(buf, midi);
            assertBufferClean(buf, "stress_block");

            const float* dL = buf.getReadPointer(0);
            const float* dR = buf.getReadPointer(1);
            for (int i = 0; i < numSamples; ++i)
            {
                const float stepL = std::abs(dL[i] - prevL);
                const float stepR = std::abs(dR[i] - prevR);
                globalMaxStep = std::max(globalMaxStep, std::max(stepL, stepR));
                prevL = dL[i];
                prevR = dR[i];
            }
        }
    }

    // With anti-click smoothing across all bypasses, drawbars, V/C, Leslie, Marshall & Master Gain,
    // no single-sample step discontinuity should ever exceed a safe musical slew bound (< 0.45)
    std::cout << "  [PASS] Multi-SR (44.1/96/48 kHz) & variable-block extreme automation stress "
              << "(maxStep=" << globalMaxStep << ")\n";
    assert(globalMaxStep < 0.45f);

    // -------------------------------------------------------------------------
    // Test 2: Zero DC Offset after asymmetric saturation + silence decay
    // -------------------------------------------------------------------------
    {
        constexpr double sr = 48000.0;
        proc.releaseResources();
        proc.prepareToPlay(sr, 512);

        // Engage heavy asymmetric saturation (AO-28 Drive = 1.0 + Marshall 1962 KT66 Gain = 1.0)
        setParamPlain(apvts, Params::kIdleGeneratorMute, 1.0f);
        setParamPlain(apvts, Params::kDrive,             1.0f);
        setParamPlain(apvts, Params::kSwell,             1.0f);
        setParamPlain(apvts, Params::kMarshallOn,        1.0f);
        setParamPlain(apvts, Params::kMarshallGain,      1.0f);
        setParamPlain(apvts, Params::kMarshallMix,       1.0f);
        setParamPlain(apvts, Params::kLeslieOn,          1.0f);
        setParamPlain(apvts, Params::kMasterGain,        0.85f);

        // Play notes for 0.5 seconds, then release all notes
        juce::MidiBuffer noteOn;
        noteOn.addEvent(juce::MidiMessage::noteOn(1, 60, 1.0f), 0);
        noteOn.addEvent(juce::MidiMessage::noteOn(1, 67, 1.0f), 0);
        juce::AudioBuffer<float> buf(2, 512);
        proc.processBlock(buf, noteOn);
        for (int b = 0; b < 46; ++b)
        {
            juce::MidiBuffer empty;
            proc.processBlock(buf, empty);
            assertBufferClean(buf, "asymmetric_sat");
        }

        // Release all notes and process 3.0 seconds of silence (allowing idle gate + reverb + DC blocker to settle)
        juce::MidiBuffer allOff;
        allOff.addEvent(juce::MidiMessage::allNotesOff(1), 0);
        proc.processBlock(buf, allOff);

        double sumL = 0.0, sumR = 0.0;
        int    measureCount = 0;
        const int totalSilenceBlocks = static_cast<int>((3.0 * sr) / 512.0);
        for (int b = 0; b < totalSilenceBlocks; ++b)
        {
            juce::MidiBuffer empty;
            proc.processBlock(buf, empty);
            assertBufferClean(buf, "silence_tail");

            // Measure DC mean over the final 0.5 seconds
            if (b >= totalSilenceBlocks - 46)
            {
                const float* dL = buf.getReadPointer(0);
                const float* dR = buf.getReadPointer(1);
                for (int i = 0; i < buf.getNumSamples(); ++i)
                {
                    sumL += static_cast<double>(dL[i]);
                    sumR += static_cast<double>(dR[i]);
                    ++measureCount;
                }
            }
        }

        const double dcL = std::abs(sumL / static_cast<double>(measureCount));
        const double dcR = std::abs(sumR / static_cast<double>(measureCount));
        std::cout << "  [PASS] Zero DC offset after heavy asymmetric saturation + silence "
                  << "(dcL=" << dcL << ", dcR=" << dcR << ")\n";
        assert(dcL < 1e-4 && dcR < 1e-4);
    }

    // -------------------------------------------------------------------------
    // Test 3: Rapid 32-Note Chords + Sustain Pedal (CC64) Pumping + Pitch-Bend
    //         Sweeps + Factory Preset Switching at 44.1 kHz & 96 kHz
    // -------------------------------------------------------------------------
    {
        const std::array<double, 2> srs    = { 44100.0, 96000.0 };
        const std::array<int, 4>    blocks = { 32, 100, 512, 2048 };
        float maxChordStep = 0.0f;

        for (double sr : srs)
        {
            proc.releaseResources();
            proc.prepareToPlay(sr, 2048);

            // Engage percussion so staccato 32-note releases exercise the 8' contact percussion gate
            setParamPlain(apvts, Params::kPercOn,      1.0f);
            setParamPlain(apvts, Params::kPercSoft,    0.0f);
            setParamPlain(apvts, Params::kPercFast,    0.0f); // Slow decay so perc is still loud at note-off
            setParamPlain(apvts, Params::kMasterGain,  0.85f);

            float prevL = 0.0f, prevR = 0.0f;

            for (int iter = 0; iter < 32; ++iter)
            {
                const int numSamples = blocks[static_cast<size_t>(iter) % blocks.size()];
                juce::MidiBuffer midi;

                // Switch factory registration preset every 4 blocks
                if (iter % 4 == 0)
                    proc.setCurrentProgram((iter / 4) % proc.getNumPrograms());

                // Rapid 32-note chord strikes on even blocks, abrupt 32-note releases on odd blocks
                if (iter % 2 == 0)
                {
                    for (int n = 0; n < 16; ++n)
                    {
                        midi.addEvent(juce::MidiMessage::noteOn(1, 48 + n * 2, 0.9f), 0);
                        midi.addEvent(juce::MidiMessage::noteOn(2, 40 + n * 2, 0.85f), 0);
                    }
                    midi.addEvent(juce::MidiMessage::controllerEvent(1, 64, 127), 0); // Sustain down
                }
                else
                {
                    for (int n = 0; n < 16; ++n)
                    {
                        midi.addEvent(juce::MidiMessage::noteOff(1, 48 + n * 2), 0);
                        midi.addEvent(juce::MidiMessage::noteOff(2, 40 + n * 2), 0);
                    }
                    midi.addEvent(juce::MidiMessage::controllerEvent(1, 64, 0), 0); // Sustain up
                }

                // Rapid pitch-bend sweep across the block
                const int pbVal = static_cast<int>((static_cast<double>(iter) / 31.0) * 16383.0);
                midi.addEvent(juce::MidiMessage::pitchWheel(1, pbVal), numSamples / 2);

                juce::AudioBuffer<float> buf(2, numSamples);
                proc.processBlock(buf, midi);
                assertBufferClean(buf, "chord_32_stress");

                const float* dL = buf.getReadPointer(0);
                const float* dR = buf.getReadPointer(1);
                for (int i = 0; i < numSamples; ++i)
                {
                    maxChordStep = std::max(maxChordStep, std::max(std::abs(dL[i] - prevL), std::abs(dR[i] - prevR)));
                    prevL = dL[i];
                    prevR = dR[i];
                }
            }
        }

        std::cout << "  [PASS] Rapid 32-note chords + CC64 pumping + pitch-bend + preset switches "
                  << "(44.1/96 kHz, maxStep=" << maxChordStep << ")\n";
        assert(maxChordStep < 0.45f);
    }

    std::cout << "All Processor RT-Safety & Anti-Click Stress Tests passed!\n";
    return 0;
}
