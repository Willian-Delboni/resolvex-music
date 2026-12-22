#include "resolvex/audio_engine.hpp"

#include <iostream>

int main() {
    const resolvex::AudioEngine engine;
    std::cout << R"({"engine":"Resolvex Audio Engine","version":"0.1.0","status":"ready","audio":"offline-mixer"})" << '\n';
    return 0;
}
