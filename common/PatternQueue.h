#pragma once
#include <atomic>
#include <thread>

namespace emu {
// Cola de un solo patrón entre la interfaz y el audio: la interfaz deja el patrón siguiente
// y el motor lo aplica en el primer paso de un compás. Un patrón nuevo sustituye al que espera.
// estado: 0 libre · 1 escribiendo (interfaz) · 2 listo · 3 aplicando (audio)
template <class D> struct PatternQueue {
    D data {};
    std::atomic<int> state { 0 }, applied { 0 };
    void push(const D& d) {
        for (;;) { int e = state.load(); if (e == 3 || e == 1) { std::this_thread::yield(); continue; } if (state.compare_exchange_weak(e, 1)) break; }
        data = d; state = 2;
    }
    template <class F> bool pop(F&& apply) {
        int e = 2; if (!state.compare_exchange_strong(e, 3)) return false;
        apply(data); state = 0; ++applied; return true;
    }
    bool pending() const { return state.load() == 2; }
};
}
