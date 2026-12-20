const $ = (selector, root = document) => root.querySelector(selector);
const $$ = (selector, root = document) => [...root.querySelectorAll(selector)];

const state = {
  playing: false,
  recording: false,
  currentTime: 0,
  duration: 222.18,
  zoom: 1,
  audio: null,
  audioUrl: null,
  audioContext: null,
  metronomeTimer: null,
  recorder: null,
  recordingChunks: [],
  tracks: [
    { name: "Música original", kind: "REFERÊNCIA", color: "#7d67ff", icon: "♫", phase: 1.2 },
    { name: "Voz", kind: "SEPARADO POR IA", color: "#ff5a9d", icon: "●", phase: 2.6 },
    { name: "Guitarra", kind: "SEPARADO POR IA", color: "#29d5c9", icon: "ϟ", phase: 3.3 },
    { name: "Baixo", kind: "SEPARADO POR IA", color: "#ff9d4d", icon: "⌁", phase: 4.5 },
    { name: "Bateria", kind: "SEPARADO POR IA", color: "#a675ff", icon: "✣", phase: 5.4 }
  ]
};

const toast = (message) => {
  const el = $("#toast");
  el.textContent = message;
  el.classList.add("show");
  clearTimeout(toast.timer);
  toast.timer = setTimeout(() => el.classList.remove("show"), 2800);
};

const formatTime = (value) => {
  const mins = Math.floor(value / 60).toString().padStart(2, "0");
  const secs = Math.floor(value % 60).toString().padStart(2, "0");
  const ms = Math.floor((value % 1) * 1000).toString().padStart(3, "0");
  return `${mins}:${secs}.${ms}`;
};

const drawWave = (canvas, color, phase = 1) => {
  const ratio = window.devicePixelRatio || 1;
  const width = canvas.clientWidth * ratio;
  const height = canvas.clientHeight * ratio;
  canvas.width = width;
  canvas.height = height;
  const ctx = canvas.getContext("2d");
  ctx.strokeStyle = color;
  ctx.globalAlpha = .8;
  ctx.lineWidth = ratio;
  const middle = height / 2;
  for (let x = 0; x < width; x += 2 * ratio) {
    const envelope = .25 + .75 * Math.abs(Math.sin(x / (70 * ratio) + phase));
    const noise = Math.sin(x / (3.9 * ratio) + phase) * Math.sin(x / (17 * ratio) + phase * 2);
    const amp = Math.max(2 * ratio, Math.abs(noise) * middle * .75 * envelope);
    ctx.beginPath();
    ctx.moveTo(x, middle - amp);
    ctx.lineTo(x, middle + amp);
    ctx.stroke();
  }
};

const renderRuler = () => {
  $("#ruler").innerHTML = Array.from({ length: 12 }, (_, i) => `<span>${String(i * 20).padStart(2,"0")}:00</span>`).join("");
};

const renderTracks = () => {
  const parent = $("#tracks");
  parent.querySelectorAll(".track").forEach(el => el.remove());
  state.tracks.forEach((track) => {
    const row = document.createElement("div");
    row.className = "track";
    row.style.setProperty("--track-color", track.color);
    row.innerHTML = `<div class="track-controls"><span class="track-icon">${track.icon}</span><span class="track-info"><strong>${track.name}</strong><small>${track.kind}</small></span><span class="track-buttons"><button title="Silenciar">M</button><button title="Solo">S</button></span><span class="track-meter"><i></i></span></div><div class="wave-lane"><div class="clip"><span class="clip-label">${track.name}</span><canvas></canvas></div></div>`;
    parent.appendChild(row);
    drawWave($("canvas", row), track.color, track.phase);
    $$(".track-buttons button", row).forEach(button => button.addEventListener("click", () => button.classList.toggle("active")));
  });
};

const updateTransport = () => {
  $("#currentTime").textContent = formatTime(state.currentTime);
  $("#duration").textContent = formatTime(state.duration);
  const position = Math.min(1, state.currentTime / state.duration);
  const tracksWidth = $("#tracks").clientWidth;
  $("#playhead").style.left = `${178 + position * Math.max(0, tracksWidth - 178)}px`;
  $("#playPause").textContent = state.playing ? "Ⅱ" : "▶";
};

const ensureContext = () => state.audioContext ||= new AudioContext();

const metronomeTick = () => {
  if (!$("#metronome").classList.contains("active") || !state.playing) return;
  const context = ensureContext();
  const osc = context.createOscillator();
  const gain = context.createGain();
  osc.frequency.value = 1046;
  gain.gain.setValueAtTime(.08, context.currentTime);
  gain.gain.exponentialRampToValueAtTime(.001, context.currentTime + .045);
  osc.connect(gain).connect(context.destination);
  osc.start(); osc.stop(context.currentTime + .05);
};

const scheduleMetronome = () => {
  clearInterval(state.metronomeTimer);
  const bpm = Math.max(40, Math.min(240, Number($("#bpm").value) || 96));
  state.metronomeTimer = setInterval(metronomeTick, 60000 / bpm);
};

const play = async () => {
  state.playing = !state.playing;
  if (state.audio) {
    if (state.playing) { state.audio.currentTime = state.currentTime; await state.audio.play(); }
    else state.audio.pause();
  }
  if (state.playing) { state.lastFrame = performance.now(); scheduleMetronome(); requestAnimationFrame(loop); }
  else clearInterval(state.metronomeTimer);
  updateTransport();
};

const loop = (time) => {
  if (!state.playing) return;
  if (state.audio) state.currentTime = state.audio.currentTime;
  else state.currentTime += (time - state.lastFrame) / 1000;
  state.lastFrame = time;
  if (state.currentTime >= state.duration) stop();
  updateTransport();
  requestAnimationFrame(loop);
};

const stop = () => {
  state.playing = false;
  state.currentTime = 0;
  if (state.audio) { state.audio.pause(); state.audio.currentTime = 0; }
  clearInterval(state.metronomeTimer);
  updateTransport();
};

const modal = (title, text, items = [], action = "Entendi") => {
  $("#modalContent").innerHTML = `<div class="modal-body"><p class="eyebrow">RESOLVEX MUSIC</p><h2>${title}</h2><p>${text}</p>${items.length ? `<div class="feature-list">${items.map(item => `<div><b>✓</b> ${item}</div>`).join("")}</div>` : ""}<button class="modal-action" value="ok">${action}</button></div>`;
  $("#modal").showModal();
};

const importAudio = (file) => {
  if (!file) return;
  if (state.audioUrl) URL.revokeObjectURL(state.audioUrl);
  state.audioUrl = URL.createObjectURL(file);
  state.audio = new Audio(state.audioUrl);
  state.audio.addEventListener("loadedmetadata", () => {
    state.duration = state.audio.duration;
    state.tracks[0].name = file.name.replace(/\.[^.]+$/, "");
    renderTracks(); updateTransport();
    toast("Música importada. Pronta para estudar e gravar.");
  });
};

const toggleRecording = async () => {
  if (state.recording) {
    state.recorder?.stop();
    state.recording = false;
    $("#record").classList.remove("active");
    $("#record").textContent = "●";
    return;
  }
  try {
    const stream = await navigator.mediaDevices.getUserMedia({ audio: { echoCancellation: false, noiseSuppression: false, autoGainControl: false } });
    state.recordingChunks = [];
    state.recorder = new MediaRecorder(stream);
    state.recorder.ondataavailable = event => event.data.size && state.recordingChunks.push(event.data);
    state.recorder.onstop = () => {
      const blob = new Blob(state.recordingChunks, { type: state.recorder.mimeType });
      const url = URL.createObjectURL(blob);
      state.tracks.push({ name: `Gravação ${state.tracks.length - 4}`, kind: "SUA GRAVAÇÃO", color: "#38d996", icon: "●", phase: Math.random() * 8, audioUrl: url });
      renderTracks();
      stream.getTracks().forEach(track => track.stop());
      toast("Gravação adicionada ao projeto.");
    };
    state.recorder.start();
    state.recording = true;
    $("#record").classList.add("active");
    $("#record").textContent = "■";
    toast("Gravando entrada limpa (DI)…");
  } catch {
    modal("Acesso à entrada de áudio", "Para gravar, permita o acesso ao microfone ou à sua interface de áudio nas configurações do sistema.");
  }
};

$("#playPause").addEventListener("click", play);
$("#stop").addEventListener("click", stop);
$("#toStart").addEventListener("click", () => { state.currentTime = 0; if (state.audio) state.audio.currentTime = 0; updateTransport(); });
$("#record").addEventListener("click", toggleRecording);
$("#startRecording").addEventListener("click", toggleRecording);
$("#importAudio").addEventListener("click", () => $("#audioFile").click());
$("#audioFile").addEventListener("change", event => importAudio(event.target.files[0]));
$("#metronome").addEventListener("click", (event) => { event.currentTarget.classList.toggle("active"); event.currentTarget.setAttribute("aria-pressed", event.currentTarget.classList.contains("active")); scheduleMetronome(); });
$("#countIn").addEventListener("click", event => { event.currentTarget.classList.toggle("active"); toast(event.currentTarget.classList.contains("active") ? "Contagem de 1 compasso ativada." : "Contagem desativada."); });
$("#bpm").addEventListener("change", scheduleMetronome);
$("#zoomIn").addEventListener("click", () => { state.zoom = Math.min(2, state.zoom + .15); $(".tracks").style.width = `${state.zoom * 100}%`; toast(`Zoom ${Math.round(state.zoom * 100)}%`); });
$("#zoomOut").addEventListener("click", () => { state.zoom = Math.max(1, state.zoom - .15); $(".tracks").style.width = `${state.zoom * 100}%`; toast(`Zoom ${Math.round(state.zoom * 100)}%`); });
$("#addTrack").addEventListener("click", () => { state.tracks.push({ name:"Nova faixa", kind:"ÁUDIO", color:"#4e9cff", icon:"＋", phase:Math.random()*8 }); renderTracks(); toast("Nova faixa criada."); });
$("#newProject").addEventListener("click", () => { stop(); $("#projectName").value = "Projeto sem título"; toast("Novo projeto criado."); });
$("#projectName").addEventListener("change", event => { localStorage.setItem("resolvex-project-name", event.target.value); toast("Nome do projeto salvo."); });
$("#audioSetup").addEventListener("click", () => modal("Configuração de áudio", "Na versão desktop, esta tela permitirá escolher driver ASIO/Core Audio, entrada, saída, buffer e taxa de amostragem.", ["Windows: ASIO e WASAPI", "macOS: Core Audio", "Monitoramento de baixa latência"]));
$("#toneMatch").addEventListener("click", () => modal("Tone Match", "O fluxo de referência já está desenhado. O motor nativo analisará espectro, dinâmica e características do timbre isolado para sugerir uma combinação NAM + IR.", ["Escolha a faixa e o trecho do ídolo", "Grave sua entrada limpa", "Compare e ajuste a intensidade"], "Escolher referência"));
$("#separateAction").addEventListener("click", () => modal("Separação inteligente", "O Resolvex preparará stems independentes localmente, preservando seus arquivos e permitindo mutar, solar e exportar cada instrumento.", ["Voz", "Bateria", "Baixo", "Guitarra", "Teclado e outros"], "Selecionar música"));
$("#exportProject").addEventListener("click", () => modal("Exportar projeto", "Escolha o que será entregue quando o motor de renderização estiver conectado.", ["Mix completo em WAV/MP3", "Faixas separadas", "Gravação DI limpa", "Projeto editável"]));
$("#undo").addEventListener("click", () => toast("Nada para desfazer."));
$("#redo").addEventListener("click", () => toast("Nada para refazer."));
$$('.nav-item').forEach(item => item.addEventListener('click', () => { $$('.nav-item').forEach(i=>i.classList.remove('active')); item.classList.add('active'); if(item.dataset.view !== 'studio') modal(item.textContent.trim(), 'Este módulo está previsto na arquitetura do Resolvex Music e será conectado ao núcleo nativo nas próximas etapas.'); }));
$(".mobile-menu").addEventListener("click", () => $(".sidebar").classList.toggle("open"));

window.addEventListener("resize", () => $$("canvas").forEach((canvas, index) => drawWave(canvas, state.tracks[index]?.color || "#7d67ff", state.tracks[index]?.phase || 1)));
if (location.protocol.startsWith("http") && "serviceWorker" in navigator) navigator.serviceWorker.register("service-worker.js");
$("#projectName").value = localStorage.getItem("resolvex-project-name") || "Minha sessão";
renderRuler(); renderTracks(); updateTransport();
