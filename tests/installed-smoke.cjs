const { _electron: electron } = require("playwright");

(async () => {
  const executablePath = process.env.RESOLVEX_EXECUTABLE;
  if (!executablePath) throw new Error("Defina RESOLVEX_EXECUTABLE");
  const app = await electron.launch({ executablePath });
  try {
    const page = await app.firstWindow();
    await page.waitForLoadState("domcontentloaded");
    if ((await page.title()) !== "Resolvex Music") throw new Error("Título incorreto no aplicativo instalado");
    await page.getByText("Desenvolvido por Willian Delboni").waitFor();
    if ((await page.locator(".track").count()) !== 5) throw new Error("Sessão inicial incompleta");
    await page.locator("#playPause").click();
    await page.waitForTimeout(300);
    await page.locator("#stop").click();
    console.log("Instalação aprovada: aplicativo instalado abriu e respondeu aos controles.");
  } finally {
    await app.close();
  }
})().catch(error => {
  console.error(error);
  process.exitCode = 1;
});
