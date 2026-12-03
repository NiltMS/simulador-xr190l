(function () {
  const BASE_URL = "http://localhost:8080";

  async function obtenerEstado() {
    const resp = await fetch(`${BASE_URL}/api/estado`, {
      method: "GET",
      headers: { Accept: "application/json" }
    });
    if (!resp.ok) throw new Error(`HTTP ${resp.status}`);
    return await resp.json();
  }

  async function enviarComando(payload) {
    const resp = await fetch(`${BASE_URL}/api/comando`, {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(payload)
    });
    if (!resp.ok) throw new Error(`HTTP ${resp.status}`);
    return await resp.json();
  }

  async function medirComponente(componente, modo) {
    const params = new URLSearchParams({ componente, modo });
    const resp = await fetch(`${BASE_URL}/api/medir?${params.toString()}`, {
      method: "GET",
      headers: { Accept: "application/json" }
    });
    if (!resp.ok) throw new Error(`HTTP ${resp.status}`);
    return await resp.json();
  }

  window.ApiXR190L = {
    BASE_URL,
    obtenerEstado,
    enviarComando,
    medirComponente
  };
})();
