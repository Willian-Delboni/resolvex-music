const { contextBridge, ipcRenderer } = require("electron");

contextBridge.exposeInMainWorld("resolvexDesktop", Object.freeze({
  platform: process.platform,
  version: "0.1.0",
  saveProject: payload => ipcRenderer.invoke("project:save", payload),
  openProject: () => ipcRenderer.invoke("project:open"),
  scanPlugins: () => ipcRenderer.invoke("plugins:scan"),
  nativeEngineStatus: () => ipcRenderer.invoke("engine:status"),
  nativeAudioDevices: () => ipcRenderer.invoke("engine:devices"),
  nativeAudioProbe: () => ipcRenderer.invoke("engine:audio-probe"),
  nativeStreamProbe: () => ipcRenderer.invoke("engine:stream-probe")
}));
