#include "resolvex/audio_engine.hpp"
#include "resolvex/audio_devices.hpp"
#include "resolvex/audio_ring_buffer.hpp"
#include "resolvex/realtime_audio_pump.hpp"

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

    resolvex::AudioRingBuffer ring { 3, 2 };
    const std::vector<float> firstWrite { 1.0F, 2.0F, 3.0F, 4.0F };
    if (ring.write(firstWrite) != 2 || ring.availableToRead() != 2 || ring.availableToWrite() != 1) return fail("escrita no buffer circular falhou");
    std::vector<float> firstRead(2, 0.0F);
    if (ring.read(firstRead) != 1 || !near(firstRead[0], 1.0F) || !near(firstRead[1], 2.0F)) return fail("leitura do buffer circular falhou");
    const std::vector<float> wrappedWrite { 5.0F, 6.0F, 7.0F, 8.0F, 9.0F, 10.0F };
    if (ring.write(wrappedWrite) != 2 || ring.availableToRead() != 3) return fail("limite do buffer circular falhou");
    std::vector<float> wrappedRead(8, -1.0F);
    if (ring.read(wrappedRead) != 3 || !near(wrappedRead[0], 3.0F) || !near(wrappedRead[2], 5.0F) || !near(wrappedRead[4], 7.0F)) return fail("retorno circular falhou");
    ring.write(firstWrite);
    ring.clear();
    if (ring.availableToRead() != 0 || ring.availableToWrite() != 3) return fail("limpeza do buffer circular falhou");

    resolvex::RealtimeAudioPump pump { 2, 2 };
    const std::vector<float> pumpInput { 0.1F, 0.2F, 0.3F, 0.4F, 0.5F, 0.6F };
    if (pump.push(pumpInput) != 2) return fail("controle de overrun falhou");
    std::vector<float> pumpOutput(6, -1.0F);
    if (pump.render(pumpOutput) != 2 || !near(pumpOutput[0], 0.1F) || !near(pumpOutput[3], 0.4F) || !near(pumpOutput[4], 0.0F) || !near(pumpOutput[5], 0.0F)) return fail("callback com silêncio de proteção falhou");
    const auto pumpStats = pump.stats();
    if (pumpStats.callbackCount != 1 || pumpStats.renderedFrames != 3 || pumpStats.underrunCount != 1 || pumpStats.underrunFrames != 1 || pumpStats.overrunCount != 1 || pumpStats.droppedFrames != 1) return fail("telemetria do callback falhou");
    pump.reset();
    const auto resetStats = pump.stats();
    if (resetStats.callbackCount != 0 || resetStats.underrunCount != 0 || resetStats.overrunCount != 0) return fail("reset da telemetria falhou");

    std::cout << "Resolvex Audio Engine: 4 testes DSP, 5 do buffer e 4 do callback aprovados; backend " << deviceService.backendName() << "; " << devices.size() << " dispositivos ativos; probe " << (probe.available ? "aprovado" : "indisponível") << ".\n";
    return 0;
}
