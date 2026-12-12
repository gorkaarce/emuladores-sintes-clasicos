#pragma once
#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <vector>
#include "Dsp.h"

namespace cinta {

// Sonido cargado en una cinta (se crea en el hilo de la interfaz y el audio solo lo lee)
struct SampleData {
    juce::AudioBuffer<float> buf; double rate = 48000; juce::String path, name;
    std::vector<float> pmin, pmax; // picos para dibujar la forma de onda
    int len() const { return buf.getNumSamples(); }
};

struct DeckP { bool on = true, rev = false, solo = false, gran = false; float vol = .7f, pan = .5f, spd = 0, flt = .5f, st = 0, ln = 1, fx = 1;
               int lfoShape = 0; float lfoRate = .3f, lfoSt = 0, lfoEn = 0, scan = .5f, gSize = .4f, gDens = .4f, gSpray = .2f; };

struct Params {
    bool play = true; int midiMode = 0; float inGain = .5f, out = .7f;
    DeckP d[4];
    bool tOn = true; int tModel = 0; float wow = .25f, flut = .15f, sat = .3f, hiss = .1f, age = .2f, dis = 0;
    bool cOn = false; float cRate = .3f, cDepth = .5f, cMix = .5f;
    bool eOn = true; int eModel = 0, eHeads = 4; float eRate = .5f, eInt = .45f, eVol = .45f, eBass = .3f, eTreb = .5f, eWow = .3f;
    bool mOn = false; float mDec = .5f, mTone = .5f, mMix = .3f;
    bool nOn = false, nFrz = false; float nSize = .4f, nDens = .4f, nSpread = .5f, nPitch = 0, nMix = .4f;
    bool rOn = true; float rSize = .6f, rMix = .25f;
};

struct Grain { bool on = false; double pos = 0, inc = 1; int len = 0, age = 0; float pl = .7f, pr = .7f; };

struct Deck {
    std::atomic<SampleData*> smp { nullptr };
    std::atomic<float> uiPos { -1 }, uiWear { 0 }, uiA { 0 }, uiB { 1 };
    // estado del audio
    SampleData* last = nullptr;
    double pos = 0, regA = 0, regL = 0; bool regInit = false;
    float ratio = 0, wear = 0, fade = 0, drop = 1, dropT = 1; int dropLeft = 0;
    Biquad lp[2], hp[2];
    // LFO de inicio/final y granos propios
    double lfoPh = 0; float shCur = 0, shNext = 0; double scan = 0; int gNext = 0; std::array<Grain, 32> gr;
};


class Engine {
public:
    void prepare(double sampleRate, int maxBlock);
    void process(juce::AudioBuffer<float>& out, const juce::AudioBuffer<float>* in, const juce::MidiBuffer& midi, const Params& P);
    Deck deck[4];
    std::atomic<bool> resetWear { false };
    std::atomic<float> outLevel { 0 };
    std::atomic<int> heldNote { -1 };

private:
    double fs = 48000; juce::Random rnd;
    float mot = 0, gate = 0, transpose = 0; bool first = true; int held[16]; int nHeld = 0; bool restart = false;
    // cinta
    DelayLine tapeD[2]; double wowPh = 0, flPh = 0; float drift = 0, driftT = 0; int driftN = 0;
    Biquad ageLp[2], ageHp[2], hissHp[2], hissLp[2];
    // coro
    DelayLine chD[2]; double chPh = 0;
    // eco
    DelayLine eD; float eT = -1; double ewPh = 0, efPh = 0; Biquad eLp, eHp; float eFbState = 0;
    // muelle
    DelayLine sD[2]; Biquad sAp[2][8], sLp[2], sHp[2];
    // nube
    std::vector<float> cbL, cbR; int cw = 0, toNext = 0; std::array<Grain, 48> grains;
    // reverb
    FDN rev;
    float smWet[6] {}; // fundidos al activar/desactivar pedales
    inline float readS(const SampleData* s, int ch, double p) const;
    void spawnGrain(const Params& P);
};

} // namespace cinta
