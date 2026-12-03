(function () {
  let activo = false;
  let compSel = "EOT";
  let modoSel = "VDC";
  let timer = null;

  function pitidoContinuidad() {
    try {
      const AudioCtx = window.AudioContext || window.webkitAudioContext;
      const ctx = new AudioCtx();
      const osc = ctx.createOscillator();
      const gain = ctx.createGain();
      osc.type = "sine";
      osc.frequency.value = 2100;
      gain.gain.value = 0.04;
      osc.connect(gain);
      gain.connect(ctx.destination);
      osc.start();
      setTimeout(() => {
        osc.stop();
        ctx.close();
      }, 90);
    } catch (_) {}
  }

  async function medir() {
    if (!activo || !window.ApiXR190L) return;
    const readout = document.getElementById("mmReadout");
    const probes = document.getElementById("mmProbes");
    if (!readout || !probes) return;

    try {
      const res = await window.ApiXR190L.medirComponente(compSel, modoSel);
      if (res.sobrecarga_ol) {
        readout.textContent = "O.L (Abierto)";
        readout.style.color = "#ef4444";
      } else if (res.modo === "CONTINUIDAD") {
        readout.textContent = res.continuidad_acustica ? `BEEP · ${res.valor_medido.toFixed(1)} Ω` : "NO CONT.";
        readout.style.color = res.continuidad_acustica ? "#10b981" : "#94a3b8";
        if (res.continuidad_acustica) pitidoContinuidad();
      } else {
        readout.textContent = `${res.valor_medido.toFixed(2)} ${res.unidad}`;
        readout.style.color = "#22d3ee";
      }
      probes.innerHTML = `<strong>Puntas de prueba</strong>${res.terminales_prueba}`;
    } catch (_) {
      readout.textContent = "SIN C++";
      readout.style.color = "#ef4444";
    }
  }

  function montar(contenedor) {
    desmontar();
    activo = true;

    contenedor.innerHTML = `
      <div class="mm-toolbar">
        <label class="mm-select-box">
          Sensor:
          <select id="selCompMM" class="ctrl-select">
            <option value="EOT">Sensor EOT (Aceite)</option>
            <option value="TPS">Sensor TP (Mariposa)</option>
            <option value="MAP">Sensor MAP (Admisión)</option>
            <option value="IAT">Sensor IAT (Aire)</option>
            <option value="INJ">Inyector Combustible</option>
            <option value="O2">Sonda O2 (Lambda)</option>
            <option value="IACV">Válvula IACV</option>
            <option value="CKP">Sensor CKP</option>
            <option value="BAS">Sensor BAS (Inclinación)</option>
            <option value="BAT">Batería 12V</option>
          </select>
        </label>

        <label class="mm-select-box">
          Modo:
          <select id="selModoMM" class="ctrl-select">
            <option value="VDC">Voltios (VDC)</option>
            <option value="OHM">Resistencia (Ω)</option>
            <option value="CONTINUIDAD">Continuidad</option>
          </select>
        </label>
      </div>

      <div class="mm-display-row">
        <div id="mmReadout" class="mm-readout">0.00 V</div>
        <div id="mmProbes" class="mm-probes"><strong>Puntas de prueba</strong>Pin A-24 (Y/Bu) vs Masa</div>
        <button id="btnMedirMM" class="btn-medir" type="button">⚡ Medir ahora</button>
      </div>
    `;

    const selComp = document.getElementById("selCompMM");
    const selModo = document.getElementById("selModoMM");
    selComp.value = compSel;
    selModo.value = modoSel;

    selComp.addEventListener("change", (e) => {
      compSel = e.target.value;
      medir();
    });
    selModo.addEventListener("change", (e) => {
      modoSel = e.target.value;
      medir();
    });
    document.getElementById("btnMedirMM").addEventListener("click", medir);

    medir();
    timer = setInterval(medir, 700);
  }

  function desmontar() {
    activo = false;
    if (timer) {
      clearInterval(timer);
      timer = null;
    }
  }

  function seleccionarComponente(id) {
    compSel = id;
    const selComp = document.getElementById("selCompMM");
    if (selComp) selComp.value = id;
    medir();
  }

  window.MultimetroModulo = {
    montar,
    desmontar,
    estaActivo: () => activo,
    seleccionarComponente
  };
})();
