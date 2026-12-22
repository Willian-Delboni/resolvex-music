# Resolvex Music — contexto geral

## Visão durável

Resolvex Music é um estúdio intuitivo para instrumentistas, distribuído para Windows e macOS. A proposta é oferecer uma experiência própria, clara, guiada e extensível.

Crédito oficial do produto: **Desenvolvido por Willian Delboni**.

Fluxo principal: **importar → separar → escolher referência → preparar timbre → gravar/editar → exportar**.

## Requisitos definidos por Will

- separar os instrumentos da música, cada um em sua faixa;
- detectar e oferecer metrônomo automático;
- gravar e editar áudio;
- carregar IRs e modelos NAM do usuário;
- gravar o instrumento do usuário e aproximar seu timbre ao do ídolo presente na música;
- oferecer versões para Windows e macOS;
- manter a hospedagem e o download públicos atuais sem alterações durante o desenvolvimento; atualizar a Vercel e a release somente depois da conclusão e da validação integral do software;
- produto mais intuitivo e com identidade própria.
- alcançar cobertura funcional completa de uma DAW profissional, usando o REAPER apenas como referência de escopo;
- priorizar um host robusto de plugins VST3/CLAP/AU e plugins próprios de alta qualidade;
- implementar por fases sem remover itens da matriz de paridade até que estejam funcionando e testados.

## Arquitetura-alvo

| Camada | Solução | Motivo |
|---|---|---|
| Áudio em tempo real | C++20 + APIs nativas | WASAPI/Core Audio, controle da latência e propriedade integral do núcleo |
| Host de plugins | VST3 SDK 3.8+ + CLAP | Padrões MIT compatíveis com o produto proprietário; AU via APIs Apple |
| Separação local | Demucs/MDX via processo isolado | Modelos maduros e execução sem enviar música do usuário |
| Amplificação | NeuralAmpModelerCore | Compatibilidade com arquivos `.nam` |
| Gabinete | convolução FFT | Compatibilidade com IRs WAV e monitoramento eficiente |
| Análise de tempo | onset/beat tracking | BPM, grade e metrônomo automáticos |
| Projeto | SQLite + arquivos de áudio | edição não destrutiva, salvamento incremental e recuperação |
| Interface | camada web compartilhada + ponte nativa | iteração visual rápida sem comprometer o motor de áudio |

JUCE não será incorporado aos binários distribuídos sem uma decisão específica de licenciamento. O produto continuará usando dependências permissivas e avisos de terceiros documentados.

## Princípios de experiência

1. Um fluxo orientado por tarefas, em vez de dezenas de controles simultâneos.
2. Modo simples por padrão; ajustes avançados aparecem sob demanda.
3. Gravação DI sempre preservada; NAM/IR ficam como monitoramento e processamento não destrutivo.
4. Arquivos e IA locais por padrão.
5. Estados claros: analisando, separando, gravando, salvo e exportando.
6. Ações críticas reversíveis por histórico.
7. Modo Essencial por padrão e modo Pro completo, sem esconder capacidade profissional.

## Tone Match

“Copiar o timbre” será apresentado de forma tecnicamente honesta como aproximação assistida:

1. o usuário marca um trecho de referência na stem isolada;
2. grava uma execução DI comparável;
3. o sistema extrai envelope espectral, ganho, dinâmica e características temporais;
4. busca/classifica modelos NAM e IRs compatíveis;
5. monta uma cadeia sugerida e oferece intensidade A/B;
6. preserva controles manuais e informa quando a fonte não permite uma correspondência confiável.

Não se promete clonagem exata: instrumento, captadores, execução e cadeia original influenciam o resultado.
