(function () {
  let canalActivo = "CKP";
  let congelado = false;
  let fase = 0;
  let animId = null;

  function dibujarRejilla(ctx, w, h) {
    ctx.fillStyle = "#030712";
    ctx.fillRect(0, 0, w, h);

    ctx.strokeStyle = "rgba(51, 65, 85, 0.45)";
    ctx.lineWidth = 1;
    for (let i = 1; i < 10; i++) {
      const x = (w / 10) * i;
      ctx.beginPath();
      ctx.moveTo(x, 0);
      ctx.lineTo(x, h);
      ctx.stroke();
    }
    for (let j = 1; j < 6; j++) {
      const y = (h / 6) * j;
      ctx.beginPath();
      ctx.moveTo(0, y);
      ctx.lineTo(w, y);
      ctx.stroke();
    }
  }

  function renderFrame() {
    const canvas = document.getElementById("canvasOsciloscopio");
    if (!canvas) return;
    const ctx = canvas.getContext("2d");
    const w = canvas.width;
    const h = canvas.height;

    const est = window.ULTIMO_ESTADO_XR190L;
    const osc = est && est.osciloscopio ? est.osciloscopio : {
      ckp_hz: 0, ckp_vpp: 0, inj_ancho_ms: 0, inj_vpp: 12.8, tps_v: 0.5, o2_mv: 450
    };

    if (!congelado) fase += 0.05;
    dibujarRejilla(ctx, w, h);

    ctx.lineWidth = 2.2;
    ctx.beginPath();
    let label = "";

    if (canalActivo === "CKP") {
      ctx.strokeStyle = "#22d3ee";
      const freq = Math.min(18, Math.max(0, osc.ckp_hz / 14));
      const amp = Math.min(h * 0.4, (osc.ckp_vpp / 5.2) * (h * 0.38));
      label = `CH1 CKP · ${osc.ckp_hz.toFixed(1)} Hz · ${osc.ckp_vpp.toFixed(2)} Vpp`;
      for (let x = 0; x < w; x++) {
        const t = (x / w) * Math.PI * 2 * freq + fase;
        const c = ((t / (Math.PI * 2)) % 1 + 1) % 1;
        const val = c > 0.88 ? 0 : Math.sin(t) * amp;
        const y = h * 0.5 - val;
        if (x === 0) ctx.moveTo(x, y);
        else ctx.lineTo(x, y);
      }
    } else if (canalActivo === "INJ") {
      ctx.strokeStyle = "#f59e0b";
      const duty = Math.min(0.85, Math.max(0, osc.inj_ancho_ms / 18.0));
      label = `CH2 Inyector PWM · ${osc.inj_ancho_ms.toFixed(2)} ms · Vbat ${osc.inj_vpp.toFixed(1)} V`;
      for (let x = 0; x < w; x++) {
        const f = (((x / w) * 4 + fase * 0.4) % 1 + 1) % 1;
        let v = osc.inj_vpp;
        if (osc.inj_ancho_ms > 0.05) {
          if (f < duty) v = 0.2;
          else if (f < duty + 0.03) v = osc.inj_vpp * 1.45;
        }
        const y = h * 0.85 - (v / 22.0) * (h * 0.72);
        if (x === 0) ctx.moveTo(x, y);
        else ctx.lineTo(x, y);
      }
    } else if (canalActivo === "TPS") {
      ctx.strokeStyle = "#10b981";
      label = `CH3 Sensor TP (Pin A-5) · ${osc.tps_v.toFixed(2)} V DC`;
      const y = h * 0.88 - (osc.tps_v / 5.0) * (h * 0.76);
      ctx.moveTo(0, y);
      ctx.lineTo(w, y);
    } else {
      ctx.strokeStyle = "#a855f7";
      label = `CH4 Sonda O2 (Pin A-3) · ${osc.o2_mv.toFixed(0)} mV`;
      const y = h * 0.88 - (osc.o2_mv / 1000.0) * (h * 0.76);
      ctx.moveTo(0, y);
      ctx.lineTo(w, y);
    }

    ctx.stroke();
    ctx.fillStyle = "#e2e8f0";
    ctx.font = "12px monospace";
    ctx.fillText(label, 10, 18);

    animId = requestAnimationFrame(renderFrame);
  }

  function montar(contenedor) {
    desmontar();
    contenedor.innerHTML = `
      <div class="osc-toolbar">
        <div class="osc-channels">
          <button type="button" class="btn-osc ${canalActivo === "CKP" ? "activa" : ""}" data-canal="CKP">CH1: CKP</button>
          <button type="button" class="btn-osc ${canalActivo === "INJ" ? "activa" : ""}" data-canal="INJ">CH2: Inyector</button>
          <button type="button" class="btn-osc ${canalActivo === "TPS" ? "activa" : ""}" data-canal="TPS">CH3: TPS</button>
          <button type="button" class="btn-osc ${canalActivo === "O2" ? "activa" : ""}" data-canal="O2">CH4: O2</button>
        </div>
        <button type="button" id="btnFreezeOsc" class="btn-osc">${congelado ? "HOLD" : "Run / Hold"}</button>
      </div>
      <canvas id="canvasOsciloscopio" width="540" height="145"></canvas>
    `;

    const botones = Array.from(contenedor.querySelectorAll(".btn-osc[data-canal]"));
    botones.forEach((b) => {
      b.addEventListener("click", () => {
        canalActivo = b.dataset.canal;
        botones.forEach((x) => x.classList.toggle("activa", x === b));
      });
    });

    const btnFreeze = document.getElementById("btnFreezeOsc");
    if (btnFreeze) {
      btnFreeze.addEventListener("click", () => {
        congelado = !congelado;
        btnFreeze.textContent = congelado ? "HOLD" : "Run / Hold";
      });
    }

    renderFrame();
  }

  function desmontar() {
    if (animId) {
      cancelAnimationFrame(animId);
      animId = null;
    }
  }

  window.OsciloscopioModulo = { montar, desmontar };
})();
