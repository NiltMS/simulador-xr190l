(function () {
  let componenteSeleccionado = null;

  function getComponentes() {
    return window.COMPONENTES_XR190L || {};
  }

  function mostrarTooltip(id, x, y) {
    const comp = getComponentes()[id];
    const tooltip = document.getElementById("tooltipComp");
    if (!comp || !tooltip) return;

    document.getElementById("ttNombre").textContent = `${comp.nombre} (${comp.codigo})`;
    document.getElementById("ttResumen").textContent = comp.resumen;
    tooltip.style.left = `${Math.min(window.innerWidth - 285, x + 14)}px`;
    tooltip.style.top = `${Math.min(window.innerHeight - 85, y + 14)}px`;
    tooltip.classList.remove("oculto");
  }

  function ocultarTooltip() {
    const tooltip = document.getElementById("tooltipComp");
    if (tooltip) tooltip.classList.add("oculto");
  }

  function mostrarFichaComponente(id) {
    const comp = getComponentes()[id];
    if (!comp) return;
    componenteSeleccionado = id;

    document.querySelectorAll(".hotspot").forEach((b) => {
      b.classList.toggle("seleccionado", b.dataset.comp === id);
    });

    document.getElementById("fichaBadge").textContent = comp.codigo;
    document.getElementById("fichaNombre").textContent = comp.nombre;
    document.getElementById("fichaManual").textContent = comp.manual;
    document.getElementById("fichaPrueba").textContent = comp.prueba;
    document.getElementById("fichaForos").textContent = comp.foros;

    const btnMM = document.getElementById("btnEnviarMultimetro");
    if (btnMM) {
      btnMM.classList.remove("oculto");
      btnMM.dataset.mmTarget = comp.multimetroId || "EOT";
    }
  }

  function inicializarMapa() {
    const lienzo = document.getElementById("lienzoMoto");
    if (!lienzo) return;

    lienzo.addEventListener("mouseover", (e) => {
      const btn = e.target.closest(".hotspot");
      if (!btn) return;
      mostrarTooltip(btn.dataset.comp, e.clientX, e.clientY);
    });

    lienzo.addEventListener("mousemove", (e) => {
      const btn = e.target.closest(".hotspot");
      if (!btn) {
        ocultarTooltip();
        return;
      }
      mostrarTooltip(btn.dataset.comp, e.clientX, e.clientY);
    });

    lienzo.addEventListener("mouseout", (e) => {
      const btn = e.target.closest(".hotspot");
      if (!btn) return;
      ocultarTooltip();
    });

    lienzo.addEventListener("click", (e) => {
      const btn = e.target.closest(".hotspot");
      if (!btn) return;
      const compId = btn.dataset.comp;
      mostrarFichaComponente(compId);

      // Si el multímetro está activo, sincronizar el componente seleccionado
      if (window.MultimetroModulo && window.MultimetroModulo.estaActivo()) {
        const comp = getComponentes()[compId];
        if (comp && comp.multimetroId) {
          window.MultimetroModulo.seleccionarComponente(comp.multimetroId);
        }
      }
    });

    const btnMM = document.getElementById("btnEnviarMultimetro");
    if (btnMM) {
      btnMM.addEventListener("click", () => {
        const target = btnMM.dataset.mmTarget || "EOT";
        const tabMM = document.getElementById("tabMultimetro");
        if (tabMM) tabMM.click();
        if (window.MultimetroModulo) {
          window.MultimetroModulo.seleccionarComponente(target);
        }
      });
    }

    // Mostrar EOT por defecto para que el apartado ya luzca completo al entrar
    mostrarFichaComponente("EOT");
  }

  window.UIModulo = {
    inicializarMapa,
    mostrarFichaComponente,
    getComponenteSeleccionado: () => componenteSeleccionado
  };
})();
