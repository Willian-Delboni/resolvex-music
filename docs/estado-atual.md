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
- workflow macOS/Windows para builds de release;
- site público estático preparado para a Vercel.

## Limites desta versão

- a separação por IA ainda não executa um modelo real;
- NAM e IR ainda não processam áudio;
- edição de clipes e renderização final ainda não estão ligadas ao núcleo nativo;
- a versão atual roda localmente no navegador/PWA; os instaladores nativos são a etapa seguinte.

## Próxima etapa recomendada

Criar o esqueleto C++/JUCE, conectar dispositivos de áudio, implementar projeto/salvamento e integrar primeiro a convolução de IR. Depois entram NAM, separação por IA, detecção de BPM e Tone Match.
