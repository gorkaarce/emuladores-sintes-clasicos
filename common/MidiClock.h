#pragma once
#include <JuceHeader.h>
#include <cmath>

namespace emu {

// Recibe reloj MIDI (24 pulsos por negra), Start / Continue / Stop, y estima el tempo.
struct ClockIn {
    bool running = false, started = false; long ticks = -1; double lastTick = -1, interval = 0, bpm = 120;
    bool handle(const juce::MidiMessage& m, double absSample, double fs) {
        if (m.isMidiStart()) { running = true; started = true; ticks = -1; return true; }
        if (m.isMidiContinue()) { running = true; return true; }
        if (m.isMidiStop()) { running = false; return true; }
        if (m.isMidiClock()) {
            if (lastTick >= 0) { const double d = absSample - lastTick;
                if (d > 0 && d < fs) { interval = interval <= 0 ? d : interval * .85 + d * .15; bpm = juce::jlimit(10.0, 400.0, 60.0 * fs / (interval * 24.0)); } }
            lastTick = absSample; if (running) ++ticks; return true;
        }
        return m.isSongPositionPointer() || m.isActiveSense();
    }
    // posición en negras, interpolada entre pulsos
    double beats(double absSample) const {
        if (ticks < 0) return -1;
        const double frac = interval > 0 ? juce::jlimit(0.0, .999, (absSample - lastTick) / interval) : 0.0;
        return ((double) ticks + frac) / 24.0;
    }
};

// Genera reloj MIDI sincronizado al tempo de la máquina.
struct ClockOut {
    bool was = false; double beat = 0; long nextTick = 0;
    void process(juce::MidiBuffer& out, int N, bool running, double bpm, double fs, bool followHost, double hostPpq) {
        if (!running) { if (was) out.addEvent(juce::MidiMessage::midiStop(), 0); was = false; return; }
        const double bps = bpm / 60.0 / fs;
        if (followHost) beat = hostPpq;
        if (!was) { if (!followHost) beat = 0; nextTick = (long) std::ceil(beat * 24.0 - 1e-9); out.addEvent(juce::MidiMessage::midiStart(), 0); was = true; }
        if ((double) nextTick / 24.0 < beat - .1 || (double) nextTick / 24.0 > beat + 1.0) nextTick = (long) std::ceil(beat * 24.0 - 1e-9);
        while (true) {
            const double s = ((double) nextTick / 24.0 - beat) / bps; if (s >= (double) N) break;
            out.addEvent(juce::MidiMessage::midiClock(), juce::jlimit(0, N - 1, (int) s)); ++nextTick;
        }
        beat += bps * N;
    }
};

} // namespace emu
