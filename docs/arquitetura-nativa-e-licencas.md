# Arquitetura nativa e licenças

Atualizado em 2026-12-20.

## Decisão

O Resolvex Music é proprietário e exclusivo de Willian Delboni. Por isso, o núcleo distribuído não deve depender de um framework que obrigue a abertura do código ou uma assinatura comercial sem aprovação expressa.

JUCE permanece uma referência técnica, mas não será incorporado à distribuição neste momento: seu uso em binários fechados distribuídos exige conformidade com a licença comercial, ou então com AGPLv3.

## Base permissiva escolhida

- **VST3 SDK 3.8+ — MIT:** host VST3 e integração de instrumentos/efeitos;
- **CLAP — MIT:** host moderno, automação e recursos por nota;
- **APIs nativas de áudio:** WASAPI no Windows e Core Audio no macOS;
- **ASIO:** somente com SDK/licença compatível e avisos preservados;
- **Audio Unit:** APIs e SDKs fornecidos pela Apple no macOS;
- **DSP próprio C++20:** mixer, grafo, compensação de latência, automação e render;
- bibliotecas adicionais somente após auditoria de licença e registro em `THIRD_PARTY_NOTICES`.

## Isolamento de plugins

O scanner visual atual apenas descobre arquivos. O host nativo será dividido em processos:

1. `resolvex-plugin-scanner`: abre um plugin por vez, extrai metadados e encerra;
2. `resolvex-plugin-worker`: executa plugins fora do processo principal quando necessário;
3. `resolvex-audio-engine`: mantém áudio, grafo e transporte;
4. interface Electron: recebe apenas estados e comandos, sem executar DLLs.

Timeout, lista de bloqueio, quarentena e último plugin carregado permitirão recuperar a sessão após falha. O áudio nunca dependerá da thread da interface.

## Condição de conclusão

“Suporte a plugins” só será considerado entregue quando um teste reproduzível carregar um VST3/CLAP real, processar buffers, restaurar estado, compensar latência e sobreviver à falha de um plugin isolado. A simples descoberta de arquivos não conta como host concluído.

## Marco compilado

Em 2026-12-20, o primeiro `Resolvex Audio Engine 0.1.0` foi compilado no Windows com C++20/Clang. O motor já executa mixagem offline, ganho, panorama equal-power, mute e solo. Quatro testes DSP passaram. Ainda não há dispositivo WASAPI nem carregamento de plugins neste marco.

Atualização: a ponte Electron ↔ motor usa protocolo JSON versionado. A enumeração nativa WASAPI encontrou duas entradas/saídas ativas no computador de desenvolvimento; a implementação equivalente Core Audio foi adicionada para a compilação macOS Universal. Streaming em tempo real ainda não está habilitado.
