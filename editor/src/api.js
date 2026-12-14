let base = "";
let ready = null;

function packOrigin() {
  const scripts = document.getElementsByTagName("script");
  for (let i = 0; i < scripts.length; i++) {
    const src = scripts[i].src || "";
    if (src.indexOf("ardunodes-editor") >= 0) {
      try {
        const url = new URL(src, location.href);
        if (url.origin !== location.origin) return url.origin;
      } catch (_) {}
    }
  }
  return "";
}

export function apiUrl(path) {
  return base + path;
}

export function api(path, opts) {
  return fetch(base + path, opts);
}

export function readyApi() {
  if (ready) return ready;
  ready = (async function () {
    const pack = packOrigin();
    if (!pack) {
      base = "";
      return "";
    }
    try {
      const r = await fetch(pack + "/api/health", { cache: "no-store" });
      if (r.ok) {
        const body = await r.json().catch(() => ({}));
        if (body && body.gateway) {
          base = pack;
          return pack;
        }
      }
    } catch (_) {}
    base = "";
    return "";
  })();
  return ready;
}

export function openStatusStream(onStatus) {
  const url = base + "/api/stream";
  let es = null;
  let fallback = null;
  function poll() {
    api("/api/status").then(function (r) { return r.json(); }).then(onStatus).catch(function () {});
  }
  try {
    if (window.EventSource) es = new EventSource(url);
  } catch (_) {
    es = null;
  }
  if (!es) {
    poll();
    fallback = setInterval(poll, 1500);
    return function () { clearInterval(fallback); };
  }
  es.onmessage = function (e) {
    try { onStatus(JSON.parse(e.data)); } catch (_) {}
  };
  es.onerror = function () {
    if (!fallback) fallback = setInterval(poll, 2000);
  };
  es.onopen = function () {
    if (fallback) {
      clearInterval(fallback);
      fallback = null;
    }
  };
  return function () {
    es.close();
    if (fallback) clearInterval(fallback);
  };
}
