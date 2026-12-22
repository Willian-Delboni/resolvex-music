# Resolvex Music — estado atual

Atualizado em 2026-12-20.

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
- instaladores públicos para Windows x64, macOS Intel e macOS Apple Silicon;
- release `v0.1.0-beta.1` publicada no GitHub;
- site público implantado em `https://resolvex-music.vercel.app/`.
- auditoria funcional do REAPER 7.80 e matriz de paridade documentadas;
- reprodução multifaixa com mixer por faixa (volume, panorama, mute e solo);
- armamento e exclusão de faixas, seek pela timeline e atalhos principais;
- histórico real de desfazer/refazer;
- salvamento e abertura de projeto `.resolvex`, incluindo áudio incorporado;
- teste automatizado ampliado para mixer e histórico.

## Limites desta versão

- a separação por IA ainda não executa um modelo real;
- NAM e IR ainda não processam áudio;
- edição avançada de clipes, host de plugins e renderização final ainda não estão ligados ao núcleo nativo;
- os instaladores beta ainda não têm assinatura digital nem notarização da Apple.

## Próxima etapa recomendada

Criar o esqueleto C++/JUCE e conectar dispositivos ASIO/WASAPI/Core Audio. Em seguida implementar o host VST3/CLAP/AU com scanner isolado e integrar a convolução de IR. Depois entram NAM, edição profissional, MIDI, separação por IA, detecção de BPM e Tone Match.
