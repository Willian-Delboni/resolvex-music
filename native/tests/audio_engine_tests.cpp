#include "resolvex/audio_engine.hpp"
#include "resolvex/audio_devices.hpp"

#include <cmath>
#include <iostream>
#include <vector>

namespace {
bool near(const float a, const float b) { return std::abs(a - b) < 0.0001F; }
int fail(const char* message) { std::cerr << message << '\n'; return 1; }
}

int main() {
    if (std::string { resolvex::AudioDeviceService::backendName() }.empty()) return fail("backend de áudio ausente");
    const resolvex::AudioDeviceService deviceService;
    const auto devices = deviceService.listActiveDevices();
    const auto probe = deviceService.probeDefaultOutput();
    if (probe.available && (probe.sampleRate == 0 || probe.channels == 0 || probe.bufferFrames == 0 || probe.estimatedLatencyMs <= 0.0)) return fail("sondagem do dispositivo padrão inválida");
    const resolvex::AudioEngine engine;
    const std::vector<float> signal { 1.0F, 0.5F, -1.0F };

    std::vector<resolvex::TrackInput> center { { {}, signal } };
    const auto centered = engine.process(center, signal.size());
    if (!near(centered.left[0], 0.7071067F) || !near(centered.right[0], 0.7071067F)) return fail("equal-power pan central falhou");

    std::vector<resolvex::TrackInput> right { { { 0.5F, 1.0F, false, false }, signal } };
    const auto panned = engine.process(right, signal.size());
    if (!near(panned.left[0], 0.0F) || !near(panned.right[0], 0.5F)) return fail("panorama direito falhou");

    std::vector<resolvex::TrackInput> solo {
        { { 1.0F, 0.0F, false, false }, signal },
        { { 1.0F, 0.0F, false, true }, signal }
    };
    const auto soloed = engine.process(solo, signal.size());
    if (!near(soloed.left[0], 0.7071067F)) return fail("lógica de solo falhou");

    solo[1].state.mute = true;
    const auto muted = engine.process(solo, signal.size());
    if (!near(muted.left[0], 0.0F) || !near(muted.right[0], 0.0F)) return fail("mute prioritário falhou");

    std::cout << "Resolvex Audio Engine: 4 testes DSP aprovados; backend " << deviceService.backendName() << "; " << devices.size() << " dispositivos ativos; probe " << (probe.available ? "aprovado" : "indisponível") << ".\n";
    return 0;
}
