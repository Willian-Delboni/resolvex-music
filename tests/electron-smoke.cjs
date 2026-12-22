const { _electron: electron } = require("playwright");
const path = require("node:path");

(async () => {
  const errors = [];
  const app = await electron.launch({ args: [path.resolve(__dirname, "..")] });
  try {
    const page = await app.firstWindow();
    page.on("pageerror", error => errors.push(error.message));
    await page.waitForLoadState("domcontentloaded");

    if ((await page.title()) !== "Resolvex Music") throw new Error("Título da janela incorreto");
    await page.getByText("Desenvolvido por Willian Delboni").waitFor();
    const initialTracks = await page.locator(".track").count();
    if (initialTracks !== 5) throw new Error(`Esperava 5 faixas; encontrou ${initialTracks}`);
    const nativeStatus = await page.evaluate(() => window.resolvexDesktop.nativeEngineStatus());
    if (nativeStatus.available) {
      await page.locator("#nativeEngineStatus").getByText(/Motor C\+\+ 0\.1\.0/).waitFor();
      if (await page.locator("#nativeEngineStatus").getAttribute("data-protocol") !== "1") throw new Error("Protocolo do motor nativo incompatível");
      const devices = await page.evaluate(() => window.resolvexDesktop.nativeAudioDevices());
      if (!devices.available || !Array.isArray(devices.devices)) throw new Error("Enumeração de áudio nativo falhou");
      const probe = await page.evaluate(() => window.resolvexDesktop.nativeAudioProbe());
      if (!probe.available && probe.backend !== "WASAPI" && probe.backend !== "Core Audio") throw new Error("Sondagem do dispositivo padrão inválida");
      const stream = await page.evaluate(() => window.resolvexDesktop.nativeStreamProbe());
      if (stream.started && (stream.callbacks < 1 || stream.renderedFrames < 1)) throw new Error("Callback físico não processou áudio");
      await page.locator("#audioSetup").click();
      await page.locator("#modal").getByText(/WASAPI|Core Audio/).waitFor();
      await page.locator("#modal").getByText(/Teste em tempo real/).waitFor();
      await page.locator(".modal-close").click();
    } else {
      console.warn(`Motor nativo bloqueado pelo ambiente: ${nativeStatus.error}`);
    }

    await page.locator('[data-view="plugins"]').click();
    await page.locator("#scanPlugins").click();
    await page.locator("#pluginStatus").getByText(/Varredura segura concluída/).waitFor();
    if (!/^\d+$/.test(await page.locator("#pluginTotal").innerText())) throw new Error("Catálogo de plugins inválido");
    await page.locator('[data-view="studio"]').click();

    await page.locator("#addTrack").click();
    if ((await page.locator(".track").count()) !== 6) throw new Error("Criação de faixa falhou");

    const lastTrack = page.locator(".track").last();
    await lastTrack.locator('[data-a="mute"]').click();
    if (!(await lastTrack.locator('[data-a="mute"]').evaluate(element => element.classList.contains("active")))) throw new Error("Mute da faixa falhou");
    await lastTrack.locator('[data-m="gain"]').fill("0.75");
    await page.locator("#undo").click();
    if ((await page.locator(".track").count()) !== 6) throw new Error("Histórico de desfazer corrompeu a sessão");

    await page.locator("#metronome").click();
    if (await page.locator("#metronome").getAttribute("aria-pressed") !== "false") throw new Error("Metrônomo não alternou");

    await page.locator("#playPause").click();
    await page.waitForTimeout(350);
    if ((await page.locator("#currentTime").innerText()) === "00:00.000") throw new Error("Transporte não avançou");
    await page.locator("#stop").click();

    await page.evaluate(() => {
      navigator.mediaDevices.getUserMedia = async () => {
        const audioContext = new AudioContext();
        const destination = audioContext.createMediaStreamDestination();
        const oscillator = audioContext.createOscillator();
        const gain = audioContext.createGain();
        gain.gain.value = 0.02;
        oscillator.connect(gain).connect(destination);
        oscillator.start();
        window.__resolvexTestAudio = { audioContext, oscillator };
        return destination.stream;
      };
    });
    await page.locator("#record").click();
    await page.waitForTimeout(250);
    if (!(await page.locator("#record").evaluate(element => element.classList.contains("active")))) throw new Error("Gravação não iniciou");
    await page.locator("#record").click();
    await page.waitForTimeout(350);
    if ((await page.locator(".track").count()) !== 7) throw new Error("Faixa gravada não foi criada");

    if (errors.length) throw new Error(`Erros na página: ${errors.join(" | ")}`);
    console.log("Electron smoke test aprovado: plugins, faixas, mixer, histórico, metrônomo, transporte e gravação.");
  } finally {
    await app.close();
  }
})().catch(error => {
  console.error(error);
  process.exitCode = 1;
});
