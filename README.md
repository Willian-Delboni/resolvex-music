# Resolvex Music

Base funcional e visual do estúdio musical multiplataforma para Windows e macOS.

**Desenvolvido por Willian Delboni.**

**Software proprietário de Willian Delboni. Todos os direitos reservados.** A disponibilização desta beta para testes não autoriza cópia, redistribuição, modificação ou criação de produtos derivados.

> Beta para testes. A reprodução, o metrônomo e a gravação já funcionam; separação por IA, NAM/IR e Tone Match ainda estão em desenvolvimento.

## Baixar a versão beta

O instalador beta publicado para Windows está em [Releases](https://github.com/Willian-Delboni/resolvex-music/releases/latest). Os novos pacotes macOS Intel e Apple Silicon já passaram pela CI, mas serão publicados em uma próxima beta após a conclusão de mais etapas do núcleo de áudio. A beta ainda não possui assinatura digital; no Windows, o SmartScreen pode pedir **Mais informações**.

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

## Núcleo nativo em desenvolvimento

O aplicativo já possui um núcleo próprio em C++20 conectado à interface por IPC. A evolução planejada inclui:

- Windows: streaming WASAPI de baixa latência e suporte ASIO futuro;
- macOS: Core Audio, app universal e notarização;
- host isolado para VST3/CLAP e Audio Units no macOS;
- Demucs/MDX para stems locais;
- NeuralAmpModelerCore e convolução de IR;
- FFmpeg/libsndfile para importação e renderização;
- armazenamento não destrutivo de clipes, automações e histórico.

## Builds

O fluxo `.github/workflows/release.yml` compila o núcleo, testa o aplicativo e gera pacotes no Windows e no macOS. A publicação só ocorre quando o fluxo é iniciado manualmente e as duas plataformas são aprovadas. O aplicativo Windows empacotado também é aberto por um teste automatizado antes da entrega.

Detalhes em `docs/contexto_geral.md` e `docs/estado-atual.md`.
