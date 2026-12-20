# Resolvex Music

Base funcional e visual do estúdio musical multiplataforma para Windows e macOS.

**Desenvolvido por Willian Delboni.**

**Software proprietário de Willian Delboni. Todos os direitos reservados.** A disponibilização desta beta para testes não autoriza cópia, redistribuição, modificação ou criação de produtos derivados.

> Beta para testes. A reprodução, o metrônomo e a gravação já funcionam; separação por IA, NAM/IR e Tone Match ainda estão em desenvolvimento.

## Baixar a versão beta

Os instaladores verificados para Windows, macOS Apple Silicon e macOS Intel estão em [Releases](https://github.com/Willian-Delboni/resolvex-music/releases/latest). Esta beta ainda não possui assinatura digital: no Windows, o SmartScreen pode pedir **Mais informações**; no macOS, use botão direito → **Abrir** na primeira execução.

## Rodar agora

Requer apenas Node.js 18 ou superior:

```powershell
node server.mjs
```

Abra `http://127.0.0.1:4173` no navegador. Em Windows ou macOS, a interface também pode ser instalada como PWA pelo navegador.

No Windows, também é possível dar dois cliques em `iniciar-windows.cmd`. No macOS, use `iniciar-macos.command`. Para uma prévia visual sem servidor, abra `index.html` diretamente; recursos que exigem permissão de áudio funcionam melhor pelo servidor local.

## O que já funciona nesta entrega

- interface responsiva do estúdio;
- importação e reprodução de arquivos de áudio;
- transporte, relógio, zoom e organização de faixas;
- metrônomo real com BPM configurável;
- gravação pela entrada de áudio, com download local da tomada;
- mute/solo visual, criação de faixa e nome do projeto persistente;
- fluxos desenhados para separação por IA, Tone Match, configuração e exportação.

## Próximo núcleo nativo

Para baixa latência e distribuição profissional, a interface será ligada a um núcleo C++/JUCE compartilhado entre Windows e macOS:

- Windows: ASIO/WASAPI e instalador assinado;
- macOS: Core Audio, app universal e notarização;
- Demucs/MDX para stems locais;
- NeuralAmpModelerCore e convolução de IR;
- FFmpeg/libsndfile para importação e renderização;
- armazenamento não destrutivo de clipes, automações e histórico.

## Builds

O fluxo `.github/workflows/release.yml` testa o aplicativo no Windows e no macOS antes de gerar e publicar os instaladores beta. O instalador Windows local também é instalado e reaberto por um teste automatizado antes da entrega.

Detalhes em `docs/contexto_geral.md` e `docs/estado-atual.md`.
