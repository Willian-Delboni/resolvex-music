const { app, BrowserWindow, dialog, ipcMain, session, shell } = require("electron");
const fs = require("node:fs/promises");
const path = require("node:path");

const pluginRoots = () => process.platform === "darwin" ? [
  "/Library/Audio/Plug-Ins/VST3", path.join(app.getPath("home"), "Library/Audio/Plug-Ins/VST3"),
  "/Library/Audio/Plug-Ins/Components", path.join(app.getPath("home"), "Library/Audio/Plug-Ins/Components"),
  "/Library/Audio/Plug-Ins/CLAP", path.join(app.getPath("home"), "Library/Audio/Plug-Ins/CLAP")
] : [
  path.join(process.env.CommonProgramFiles || "C:\\Program Files\\Common Files", "VST3"),
  path.join(process.env.CommonProgramFiles || "C:\\Program Files\\Common Files", "CLAP"),
  path.join(process.env.LOCALAPPDATA || app.getPath("home"), "Programs/Common/VST3"),
  path.join(process.env.LOCALAPPDATA || app.getPath("home"), "Programs/Common/CLAP")
];

const pluginFormat = filePath => {
  const extension = path.extname(filePath).toLowerCase();
  return extension === ".vst3" ? "VST3" : extension === ".clap" ? "CLAP" : extension === ".component" ? "AU" : null;
};

async function scanPluginDirectory(root, results, depth = 0) {
  if (depth > 8) return;
  let entries;
  try { entries = await fs.readdir(root, { withFileTypes: true }); } catch { return; }
  for (const entry of entries) {
    const filePath = path.join(root, entry.name);
    const format = pluginFormat(filePath);
    if (format) {
      results.push({ name: path.basename(entry.name, path.extname(entry.name)), format, path: filePath, bundle: entry.isDirectory() });
      continue;
    }
    if (entry.isDirectory() && !entry.isSymbolicLink()) await scanPluginDirectory(filePath, results, depth + 1);
  }
}

async function scanPlugins() {
  const roots = pluginRoots(), plugins = [];
  for (const root of roots) await scanPluginDirectory(root, plugins);
  const unique = [...new Map(plugins.map(plugin => [`${plugin.format}:${plugin.path.toLowerCase()}`, plugin])).values()]
    .sort((a, b) => a.name.localeCompare(b.name));
  return { roots, plugins: unique, scannedAt: new Date().toISOString(), mode: "discovery-only" };
}

const isTrustedLocalUrl = (url) => url.startsWith("file://");

function createWindow() {
  const window = new BrowserWindow({
    width: 1440,
    height: 900,
    minWidth: 1080,
    minHeight: 700,
    backgroundColor: "#080b12",
    title: "Resolvex Music",
    autoHideMenuBar: true,
    webPreferences: {
      preload: path.join(__dirname, "electron-preload.cjs"),
      contextIsolation: true,
      nodeIntegration: false,
      sandbox: true
    }
  });

  window.webContents.setWindowOpenHandler(({ url }) => {
    if (url.startsWith("https://")) shell.openExternal(url);
    return { action: "deny" };
  });
  window.webContents.on("will-navigate", (event, url) => {
    if (!isTrustedLocalUrl(url)) event.preventDefault();
  });
  window.loadFile("index.html");
}

app.whenReady().then(() => {
  ipcMain.handle("project:save", async (_event, payload) => {
    const result = await dialog.showSaveDialog({
      title: "Salvar projeto Resolvex Music",
      defaultPath: `${payload?.name || "Projeto"}.resolvex`,
      filters: [{ name: "Projeto Resolvex Music", extensions: ["resolvex"] }]
    });
    if (result.canceled || !result.filePath) return { canceled: true };
    await fs.writeFile(result.filePath, payload.contents, "utf8");
    return { canceled: false, filePath: result.filePath };
  });
  ipcMain.handle("project:open", async () => {
    const result = await dialog.showOpenDialog({
      title: "Abrir projeto Resolvex Music",
      properties: ["openFile"],
      filters: [{ name: "Projeto Resolvex Music", extensions: ["resolvex", "json"] }]
    });
    if (result.canceled || !result.filePaths[0]) return { canceled: true };
    return { canceled: false, filePath: result.filePaths[0], contents: await fs.readFile(result.filePaths[0], "utf8") };
  });
  ipcMain.handle("plugins:scan", scanPlugins);
  session.defaultSession.setPermissionCheckHandler((_webContents, permission) => permission === "media");
  session.defaultSession.setPermissionRequestHandler((_webContents, permission, callback) => callback(permission === "media"));
  createWindow();
  app.on("activate", () => {
    if (BrowserWindow.getAllWindows().length === 0) createWindow();
  });
});

app.on("window-all-closed", () => {
  if (process.platform !== "darwin") app.quit();
});
