process.env.PORT = "4181";
const { handleRequest, server } = await import("../server.mjs");

try {
  let status = 0;
  let html = "";
  await handleRequest(
    { url: "/", headers: { host: "127.0.0.1:4181" } },
    {
      writeHead(code) { status = code; },
      end(body) { html = body.toString(); }
    }
  );
  if (status !== 200) throw new Error(`HTTP ${status}`);
  if (!html.includes("Resolvex Music")) throw new Error("Título não encontrado");
  if (!html.includes("Willian Delboni")) throw new Error("Crédito do desenvolvedor não encontrado");
  console.log("Smoke test aprovado: interface e crédito carregados.");
} finally {
  await new Promise(resolve => server.close(resolve));
}
