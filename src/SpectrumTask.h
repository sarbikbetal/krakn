#pragma once

// Continuously captures microphone audio, computes a 256-sample FFT, and
// publishes normalized frequency magnitudes for SpectrumPage to render.
namespace SpectrumTask {
void start();
void resume();
void pause();
}  // namespace SpectrumTask
