# Auditoria REAPER e plano da DAW Resolvex Music

Atualizado em 2026-12-20. Referência local examinada: REAPER 7.80 (Windows x64). Catálogo conferido também com a documentação oficial 7.x.

## Regra do projeto

O Resolvex Music terá identidade, código e experiência próprios. O REAPER serve como referência de cobertura funcional, não como código, desenho ou marca a copiar. “Paridade” significa que cada fluxo profissional precisa ter uma solução equivalente ou superior, devidamente implementada e testada.

## Matriz completa de capacidades

### 1. Motor, dispositivos e sessão

- ASIO, WASAPI e Core Audio; taxa, profundidade, buffer, latência e compensação;
- projetos, abas de projetos, templates, autosave, recuperação e mídia ausente;
- áudio interno de 64 bits, multiprocessamento, freeze e render em segundo plano;
- grade, snap, andamento, compasso, mapas de tempo, marcadores, regiões e timecode;
- formatos de importação/exportação, metadados, batch converter e filas de render.

### 2. Gravação

- áudio e MIDI multifaixa, armamento, monitoramento, entrada mono/estéreo/multicanal;
- overdub, replace, punch in/out, pré-rolagem, contagem, loop recording e takes;
- gravação da entrada, da saída processada, de buses e MIDI;
- lanes, comping, playlists, caminhos múltiplos de gravação e gravação retroativa;
- proteção contra clipping, arquivos interrompidos e recuperação após falha.

### 3. Edição de áudio e itens

- selecionar, mover, copiar, cortar, dividir, juntar, agrupar, bloquear e ripple edit;
- fades, crossfades, slip edit, stretch markers, warp, quantização e correção de tempo;
- takes, take FX, envelopes por take, normalização, ganho, polaridade e canais;
- edição não destrutiva, glue/consolidate, render/freeze e edição por região;
- spectral editing, pitch shift/correction, transientes e ARA quando disponível.

### 4. MIDI e instrumentos

- piano roll, partitura, lista de eventos, editor inline e edição de múltiplos itens;
- gravação normal/step/overdub, quantização, humanização, arpejo e transposição;
- CC, pitch bend, aftertouch, program change, MPE, SysEx e bancos;
- roteamento por canais/buses, hardware MIDI, instrumentos virtuais e mapas de bateria.

### 5. Mixer e roteamento

- volume, pan, width, mute, solo, arm, polaridade, medidores e gain staging;
- tracks universais, folders, buses, sends/receives, hardware I/O e sidechain;
- roteamento multicanal, surround/spatial, matrix de roteamento e feedback controlado;
- grupos, VCA, controle de visibilidade, layouts e monitoramento/control room.

### 6. Plugins e processamento — prioridade do produto

- host VST2/VST3, CLAP e formatos nativos por sistema (AU no macOS); instrumentos e efeitos;
- busca, favoritos, categorias, coleções, presets, cadeias, templates e quick-add;
- automação de parâmetros, MIDI learn, oversampling, wet/dry, bypass e delta solo;
- compensação de latência, bridging/sandbox de plugins e recuperação de crash;
- FX por track, input, take, item, monitor e master; containers e processamento paralelo;
- plugins Resolvex próprios: EQ, compressor, gate, limiter, saturação, delay, reverb, afinador, analisadores e medição de loudness;
- NAM, IR loader/convolução, cadeia de guitarra/baixo e Tone Match assistido;
- scanner de plugins seguro, quarentena e relatório de incompatibilidade.

### 7. Automação e controle

- envelopes de volume, pan, mute, sends e qualquer parâmetro de plugin;
- modos trim/read, read, touch, latch, latch preview e write;
- automation items, pooling, modulação por LFO/áudio/MIDI e macros;
- atalhos configuráveis, actions, mouse modifiers, control surfaces, OSC e scripts.

### 8. Vídeo, sincronismo e extensibilidade

- vídeo na timeline, áudio para imagem, timecode, LTC/MTC/MIDI Clock e render de vídeo;
- macros, ações encadeadas, scripts e API de extensões com permissões;
- temas/layouts, toolbars e áreas de trabalho configuráveis;
- acessibilidade, internacionalização e telemetria opcional/local.

### 9. Diferenciais Resolvex

- separação local por IA com stems na própria sessão;
- detecção automática de BPM/compasso e grade sugerida;
- fluxo guiado “importe → separe → escolha timbre → grave → edite → exporte”;
- modo Essencial para iniciantes e modo Pro completo;
- Tone Match com comparação A/B, confiança da análise e DI sempre preservada;
- configuração automática segura e diagnósticos em linguagem simples.

## Sequência de implementação

1. **Fundação DAW:** projeto, histórico, transporte, faixas, mixer, gravação e salvamento.
2. **Núcleo nativo:** C++20 proprietário, WASAPI/Core Audio, timeline/clipes e render WAV; ASIO após auditoria do SDK.
3. **Host de plugins:** VST3/CLAP/AU, scanner isolado, cadeias, presets e PDC.
4. **Edição profissional:** split, trim, fades, crossfades, takes, comping, ripple e warp.
5. **MIDI:** gravação, piano roll, CC/MPE, instrumentos e hardware.
6. **Roteamento/automação:** buses, sends, sidechain, folders, VCA, envelopes e macros.
7. **Guitarra e IA:** IR, NAM, Tone Match, BPM e separação de stems.
8. **Master/render/vídeo/extensões:** loudness, filas, batch, vídeo, scripts e superfícies.

Cada etapa exige testes unitários, integração, sessão longa, instalação limpa no Windows e macOS e projetos de regressão. A matriz será mantida até todos os itens estarem implementados; nenhum placeholder será contado como recurso entregue.
