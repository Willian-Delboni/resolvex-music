# Resolvex Music — estado atual

Atualizado em 2026-12-22.

## Entregue

- conceito de produto e identidade visual inicial;
- primeira interface executável sem dependências externas;
- importação/reprodução de áudio;
- metrônomo configurável;
- gravação local pela entrada do sistema;
- sessão multifaixa demonstrável;
- fluxos de separação, Tone Match, exportação e áudio preparados na interface;
- documentação da arquitetura para Windows e macOS.
- aplicativo Electron e instalador NSIS para Windows;
- testes automatizados de interface, transporte, metrônomo e gravação;
- teste de instalação limpa e reabertura do executável Windows;
- workflow macOS/Windows com teste do aplicativo empacotado;
- instalador beta público para Windows x64;
- release `v0.1.0-beta.1` publicada no GitHub;
- site público implantado em `https://resolvex-music.vercel.app/`.
- auditoria funcional do REAPER 7.80 e matriz de paridade documentadas;
- reprodução multifaixa com mixer por faixa (volume, panorama, mute e solo);
- armamento e exclusão de faixas, seek pela timeline e atalhos principais;
- histórico real de desfazer/refazer;
- salvamento e abertura de projeto `.resolvex`, incluindo áudio incorporado;
- teste automatizado ampliado para mixer e histórico.
- central de plugins com descoberta segura de VST3/CLAP no Windows e VST3/CLAP/AU no macOS;
- scanner inicial apenas cataloga arquivos e nunca executa o plugin durante esta fase.
- toolchain CMake + LLVM/MinGW UCRT instalada para desenvolvimento nativo;
- primeiro núcleo C++20 compilável em `native/`, independente da interface Electron;
- mixagem DSP offline com ganho, panorama equal-power, mute e solo;
- quatro testes nativos de DSP aprovados e executável do motor validado no Windows.
- ponte IPC entre Electron e o motor C++ com protocolo versionado e diagnóstico de saúde;
- descoberta nativa de entradas e saídas: WASAPI no Windows e implementação Core Audio para macOS;
- teste WASAPI aprovado neste computador com 2 dispositivos ativos;
- motor e DLLs de runtime incluídos no pacote Windows;
- workflow preparado para compilar e testar o núcleo no Windows e gerar binário Universal no macOS (Intel + Apple Silicon).
- sondagem real do dispositivo padrão: taxa de amostragem, canais, buffer e latência estimada;
- tela de configuração conectada aos dados nativos do WASAPI/Core Audio;
- testes automatizados cobrem a abertura da configuração nativa de áudio.
- CI do Windows aprovou compilação e testes nativos, aplicação Electron e geração do instalador;
- CI do macOS fixada em executor Intel explícito, mantendo a geração Universal (Intel + Apple Silicon), após o GitHub retirar a configuração automática anterior;
- validação oficial aprovada em Windows e macOS: núcleo, testes Electron, geração dos pacotes, abertura do aplicativo empacotado e envio dos artefatos;
- buffer circular SPSC em C++20 para o futuro callback de tempo real, sem bloqueios nem alocações durante leitura/escrita;
- cinco testes do buffer cobrem capacidade, falta de dados, retorno circular e limpeza, somados aos quatro testes DSP;
- ponte de callback em tempo real com silêncio de proteção e telemetria atômica de underruns, overruns e quadros descartados;
- treze verificações nativas aprovadas localmente: quatro DSP, cinco do buffer e quatro do callback.
- saída física silenciosa ligada ao WASAPI e preparada para Core Audio, usando o callback real do dispositivo;
- teste físico local aprovado em 48 kHz estéreo: 28 callbacks, 13.440 quadros, zero underruns e zero overruns;
- diagnóstico de estabilidade exposto na configuração de áudio da interface Electron.

## Limites desta versão

- a separação por IA ainda não executa um modelo real;
- NAM e IR ainda não processam áudio;
- edição avançada de clipes, carregamento/processamento de plugins e renderização final ainda não estão ligados ao núcleo nativo;
- os instaladores beta ainda não têm assinatura digital nem notarização da Apple;
- os pacotes macOS aprovados na CI ainda não foram publicados em uma nova release, pois o callback de áudio em tempo real continua em desenvolvimento.

## Próxima etapa recomendada

Transformar a sonda física em um fluxo persistente de entrada e saída, com seleção de dispositivo e tamanhos de buffer. Em seguida criar processos isolados e o host com VST3 SDK 3.8+ e CLAP (MIT), além de AU no macOS, e integrar a convolução de IR. Depois entram NAM, edição profissional, MIDI, separação por IA, detecção de BPM e Tone Match.
