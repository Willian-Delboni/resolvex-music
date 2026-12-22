const cacheName = "resolvex-music-v2";
const assets = ["/", "/index.html", "/styles.css", "/enhancements.css", "/app.js", "/manifest.webmanifest", "/assets/icon.svg"];
self.addEventListener("install", event => event.waitUntil(caches.open(cacheName).then(cache => cache.addAll(assets))));
self.addEventListener("fetch", event => event.respondWith(caches.match(event.request).then(response => response || fetch(event.request))));
