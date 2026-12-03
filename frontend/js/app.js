(function () {
  const badgeConexion = document.getElementById("badgeConexion");
  const textoConexion = document.getElementById("textoConexion");

  const btnLlave = document.getElementById("btnLlave");
  const txtLlave = document.getElementById("txtLlave");
  const btnArranque = document.getElementById("btnArranque");
  const selectPreset = document.getElementById("selectPreset");
  const sliderAcelerador = document.getElementById("sliderAcelerador");
  const valorAcelerador = document.getElementById("valorAcelerador");
  const selectFalla = document.getElementById("selectFalla");
  const btnModoReto = document.getElementById("btnModoReto");
  const txtModoReto = document.getElementById("txtModoReto");

  const panelModoReto = document.getElementById("panelModoReto");
  const selectDiagnosticoReto = document.getElementById("selectDiagnosticoReto");
  const btnVerificarReto = document.getElementById("btnVerificarReto");
  const msgResultadoReto = document.getElementById("msgResultadoReto");

  const telVelocidad = document.getElementById("telVelocidad");
  const telMarcha = document.getElementById("telMarcha");
  const telDtc = document.getElementById("telDtc");
  const indicadorMil = document.getElementById("indicadorMil");
  const txtMilEstado = document.getElementById("txtMilEstado");

  const tabOsc = document.getElementById("tabOsciloscopio");
  const tabMM = document.getElementById("tabMultimetro");
  const contInst = document.getElementById("contenidoInstrumento");

  let llaveOn = true;
  let modoRetoActivo = false;
  let patronMilActual = "OFF";
  let timerMil = null;

  function detenerMil() {
    if (timerMil) {
      clearTimeout(timerMil);
      timerMil = null;
    }
    indicadorMil.classList.remove("encendida");
    txtMilEstado.textContent = "OFF";
  }

  function animarMil(patron) {
    detenerMil();
    if (!patron || patron === "OFF") return;

    const [largos, cortos] = patron.split("-").map((x) => parseInt(x, 10) || 0);
    const seq = [];
    for (let i = 0; i < largos; i++) seq.push(1300);
    for (let i = 0; i < cortos; i++) seq.push(300);
    if (!seq.length) return;

    let idx = 0;
    function tick() {
      if (patronMilActual !== patron) return;
      if (idx >= seq.length) {
        indicadorMil.classList.remove("encendida");
        txtMilEstado.textContent = "PAUSA";
        idx = 0;
        timerMil = setTimeout(tick, 2600);
        return;
      }
      const dur = seq[idx];
      indicadorMil.classList.add("encendida");
      txtMilEstado.textContent = dur >= 1000 ? "LARGO" : "CORTO";
      timerMil = setTimeout(() => {
        indicadorMil.classList.remove("encendida");
        idx += 1;
        timerMil = setTimeout(tick, 400);
      }, dur);
    }
    tick();
  }

  function actualizarAlertasFalla(diag) {
    const banner = document.getElementById("bannerFalla");
    const ids = ["cardRpm", "cardEot", "cardTps", "cardMap", "cardBomba", "cardInj", "cardBat", "cardO2"];

    ids.forEach((id) => {
      const el = document.getElementById(id);
      if (!el) return;
      el.classList.remove("afectada");
      const nota = el.querySelector(".nota-falla");
      if (nota) nota.textContent = "";
    });

    const fallaId = diag ? diag.falla_inyectada_id : 0;
    const info = (window.FALLAS_XR190L || {})[fallaId];

    if (!info || (diag && diag.modo_reto_activo)) {
      if (banner) banner.classList.add("oculto");
      return;
    }

    if (banner) {
      document.getElementById("bannerFallaNombre").textContent = info.nombre;
      document.getElementById("bannerFallaDtc").textContent = info.dtc;
      document.getElementById("bannerFallaDesc").textContent = info.explicacion;
      banner.classList.remove("oculto");
    }

    Object.entries(info.afectados).forEach(([cardId, texto]) => {
      const card = document.getElementById(cardId);
      if (!card) return;
      card.classList.add("afectada");
      const nota = card.querySelector(".nota-falla");
      if (nota) nota.textContent = texto;
    });
  }

  function pintarEstado(data) {
    if (!data || !data.vehiculo) return;
    window.ULTIMO_ESTADO_XR190L = data;

    badgeConexion.classList.remove("offline");
    textoConexion.textContent = "LIVE";

    const v = data.vehiculo;
    const s = data.sensores;
    const a = data.actuadores;
    const d = data.diagnostico;
    const o = data.osciloscopio;

    llaveOn = Boolean(v.llave_contacto);
    txtLlave.textContent = llaveOn ? "Llave: ON" : "Llave: OFF";
    btnLlave.classList.toggle("active", llaveOn);

    if (document.activeElement !== selectPreset) {
      selectPreset.value = v.preset_actual;
    }

    if (document.activeElement !== sliderAcelerador) {
      const pct = Math.round(s.tps.apertura_pct);
      sliderAcelerador.value = pct;
      valorAcelerador.textContent = `${pct}%`;
    }

    telVelocidad.textContent = `${v.velocidad_kmh.toFixed(1)} km/h`;
    telMarcha.textContent = v.marcha_engranada === 0 ? "N" : `${v.marcha_engranada}ª`;
    telDtc.textContent = d.modo_reto_activo ? "OCULTO" : d.dtc_codigo;

    document.getElementById("valRpm").textContent = `${v.rpm} RPM`;
    document.getElementById("volRpm").textContent = `${o.ckp_hz.toFixed(1)} Hz · ${o.ckp_vpp.toFixed(2)} Vpp`;

    document.getElementById("valEot").textContent = `${s.eot.temperatura_c.toFixed(1)} °C`;
    document.getElementById("volEot").textContent = `Pin ${s.eot.pin} (${s.eot.color}) · ${s.eot.voltaje_v.toFixed(2)} V`;

    document.getElementById("valTps").textContent = `${s.tps.apertura_pct.toFixed(1)} %`;
    document.getElementById("volTps").textContent = `Pin ${s.tps.pin} (${s.tps.color}) · ${s.tps.voltaje_v.toFixed(2)} V`;

    document.getElementById("valMap").textContent = `${s.map.presion_kpa.toFixed(1)} kPa`;
    document.getElementById("volMap").textContent = `Pin ${s.map.pin} (${s.map.color}) · ${s.map.voltaje_v.toFixed(2)} V`;

    document.getElementById("valBomba").textContent = `${a.presion_combustible_kpa.toFixed(1)} kPa`;
    document.getElementById("volBomba").textContent = `${a.presion_combustible_psi.toFixed(1)} PSI · Cebado ${a.bomba_cebado_activa ? "ON" : "OFF"}`;

    document.getElementById("valInj").textContent = `${a.inyector_pulso_ms.toFixed(2)} ms`;
    document.getElementById("volInj").textContent = `Duty ${a.inyector_duty_pct.toFixed(1)}% · IACV ${a.iacv_pasos} pasos`;

    document.getElementById("valBat").textContent = `${v.voltaje_bateria.toFixed(2)} V`;
    document.getElementById("volBat").textContent = v.voltaje_bateria < 12.3 ? "ALERTA: Carga baja (<12.3 V)" : "YTX7L-BS · Regulación OK";

    document.getElementById("valO2").textContent = `${s.o2.potencial_mv.toFixed(0)} mV`;
    document.getElementById("volO2").textContent = `${s.o2.modo} · Pin ${s.o2.pin} (${s.o2.color})`;

    const nuevoMil = d.mil_activo ? d.mil_patron_destellos : "OFF";
    if (nuevoMil !== patronMilActual) {
      patronMilActual = nuevoMil;
      if (nuevoMil === "OFF") detenerMil();
      else animarMil(nuevoMil);
    }

    actualizarAlertasFalla(d);

    if (data.resultado_reto) {
      msgResultadoReto.textContent = data.resultado_reto.mensaje;
      msgResultadoReto.classList.remove("oculto", "ok", "err");
      msgResultadoReto.classList.add(data.resultado_reto.acierto ? "ok" : "err");
    }
  }

  async function sondear() {
    if (!window.ApiXR190L) return;
    try {
      const estado = await window.ApiXR190L.obtenerEstado();
      pintarEstado(estado);
    } catch (_) {
      badgeConexion.classList.add("offline");
      textoConexion.textContent = "OFFLINE";
    }
  }

  async function enviar(payload) {
    if (!window.ApiXR190L) return;
    try {
      const estado = await window.ApiXR190L.enviarComando(payload);
      pintarEstado(estado);
    } catch (_) {
      badgeConexion.classList.add("offline");
      textoConexion.textContent = "OFFLINE";
    }
  }

  function inicializarEventos() {
    btnLlave.addEventListener("click", () => enviar({ llave: !llaveOn }));
    btnArranque.addEventListener("click", () => enviar({ arranque: true }));

    selectPreset.addEventListener("change", (e) => {
      enviar({ preset: e.target.value });
    });

    sliderAcelerador.addEventListener("input", (e) => {
      const val = Number(e.target.value);
      valorAcelerador.textContent = `${val}%`;
      enviar({ acelerador_manual: val });
    });

    selectFalla.addEventListener("change", (e) => {
      enviar({ falla_id: Number(e.target.value) });
    });

    btnModoReto.addEventListener("click", () => {
      modoRetoActivo = !modoRetoActivo;
      btnModoReto.classList.toggle("active", modoRetoActivo);
      txtModoReto.textContent = modoRetoActivo ? "Salir del reto" : "Modo reto";
      panelModoReto.classList.toggle("oculto", !modoRetoActivo);
      selectFalla.disabled = modoRetoActivo;
      msgResultadoReto.classList.add("oculto");
      if (modoRetoActivo) selectFalla.value = "0";
      enviar({ modo_reto: modoRetoActivo });
    });

    btnVerificarReto.addEventListener("click", () => {
      enviar({ diagnostico_propuesto: Number(selectDiagnosticoReto.value) });
    });

    tabOsc.addEventListener("click", () => {
      tabOsc.classList.add("active");
      tabMM.classList.remove("active");
      if (window.MultimetroModulo) window.MultimetroModulo.desmontar();
      if (window.OsciloscopioModulo) window.OsciloscopioModulo.montar(contInst);
    });

    tabMM.addEventListener("click", () => {
      tabMM.classList.add("active");
      tabOsc.classList.remove("active");
      if (window.OsciloscopioModulo) window.OsciloscopioModulo.desmontar();
      if (window.MultimetroModulo) window.MultimetroModulo.montar(contInst);
    });
  }

  document.addEventListener("DOMContentLoaded", () => {
    if (window.UIModulo) window.UIModulo.inicializarMapa();
    inicializarEventos();
    if (window.MultimetroModulo) window.MultimetroModulo.montar(contInst);

    sondear();
    setInterval(sondear, 150);
  });
})();
