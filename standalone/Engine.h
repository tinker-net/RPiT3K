#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "NAM/get_dsp.h"
#include "NAM/slimmable.h"
#include "dsp/Effects.h"
#include "dsp/Equalizer.h"
#include "dsp/Gate.h"
#include "dsp/Tuner.h"
#include <atomic>
#include <array>
#include <memory>
#include <cmath>

namespace t3k {
constexpr double rate=48000.0;
constexpr int quantum=64;
struct RigSpec {
    std::array<juce::File,4> files;
    std::array<double,2> quality{1.,1.};
};
struct Controls {
    std::atomic<float> input{1}, output{.25f}, bass{0}, mid{0}, treble{0}, gate{-81}, blend{.5f};
    std::atomic<float> compressor{0}, chorus{0}, delay{0}, reverb{0};
    std::atomic<float> chorusRate{.8f}, chorusDepth{.5f}, delayMs{350}, feedback{.35f}, decay{1.5f};
    std::atomic<int> reverbType{0};
    std::atomic<bool> pedal{true}, amp{true}, cab{true}, post{false};
};
struct Calibration { bool valid=false; double db=0, gain=1; juce::String message; };
Calibration calibrate(const juce::File& amplifier,double quality,double adc);
class Rig {
public:
    explicit Rig(const RigSpec&);
    void process(const float*,float*,int,const Controls&);
private:
    std::array<std::unique_ptr<nam::DSP>,4> stages;
    std::array<float,quantum> a{},b{},c{},d{};
    float pedalMix=1,ampMix=1,cabMix=1,gateGain=1, inputGain=1, outputGain=.25f;
    Eq3Band eq;
    NoiseGate gate;
    RigCompressor pre,post;
    RigChorus chorus;
    RigDelay delay;
    RigReverb reverb;
    float oldBass=100,oldMid=100,oldTreble=100;
    // Coefficients are preallocated, updated without allocating in process().
    void updateEQ(float,float,float);
    static void run(nam::DSP*,float*,float*,int);
};
class Engine final : public juce::AudioIODeviceCallback {
public:
    Controls controls;
    std::atomic<bool> enabled{false},tuning{false},metro{false};
    std::atomic<float> inputPeak{0},outputPeak{0},bpm{120},metroVolume{.15f};
    std::atomic<int> beats{4};
    std::atomic<double> deviceRate{0};
    std::atomic<int> bufferSize{0};
    struct Track { juce::AudioBuffer<float> data; double sampleRate=48000; };
    std::atomic<bool> playing{false},loop{false};
    std::atomic<double> position{0},speed{1},loopStart{0},loopEnd{0},duration{0};
    std::atomic<float> trackVolume{.5f},pitchHz{0};
    Engine();
    ~Engine() override;
    // Producer is the message thread only; construction is done on a worker.
    void publish(std::unique_ptr<Rig>);
    void publishTrack(std::unique_ptr<Track>);
    void collect();
    void audioDeviceAboutToStart(juce::AudioIODevice*) override;
    void audioDeviceStopped() override;
    void audioDeviceIOCallbackWithContext(const float* const*,int,float* const*,int,int,const juce::AudioIODeviceCallbackContext&) override;
private:
    Rig* active=nullptr;
    std::atomic<Rig*> pending{nullptr},retired{nullptr};
    Track* track=nullptr;
    std::atomic<Track*> nextTrack{nullptr},oldTrack{nullptr};
    std::array<float,quantum> in{},out{};
    double clickPhase=0, clickAge=1000, lastCrossing=0, sampleCounter=0;
    int beat=0;
    GuitarTuner tuner;
    juce::LagrangeInterpolator inputResampler, outputResampler;
    std::vector<float> domainIn, domainOut, hostOut;
    int inputCarry=0, outputCarry=0;
    double domainClock=0;
};
}
