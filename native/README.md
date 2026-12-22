# Resolvex Audio Engine

Núcleo C++20 proprietário do Resolvex Music. A primeira etapa implementa mixagem offline determinística, ganho, panorama equal-power, mute e solo sem depender da interface Electron.

O host VST3/CLAP e os dispositivos WASAPI/Core Audio serão adicionados em processos isolados. A pasta `build/` é gerada e não deve ser versionada.

```powershell
cmake -S native -B native/build -G Ninja
cmake --build native/build
ctest --test-dir native/build --output-on-failure
```
