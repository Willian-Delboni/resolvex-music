const { contextBridge } = require("electron");

contextBridge.exposeInMainWorld("resolvexDesktop", Object.freeze({
  platform: process.platform,
  version: "0.1.0"
}));
