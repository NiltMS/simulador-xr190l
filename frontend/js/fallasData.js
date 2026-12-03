window.FALLAS_XR190L = {
  1: {
    nombre: "Falla 1: Bomba de combustible débil / filtro obstruido en altas RPM",
    dtc: "Sin DTC (Falla hidráulica)",
    explicacion:
      "El tamiz interno está obstruido o la bomba pierde caudal bajo alta exigencia (5ª marcha a 110 km/h). La presión cae bajo 294 kPa, el conducto respiradero Honda aspira aire como aviso y la mezcla se empobrece causando tirones y pérdida de RPM.",
    afectados: {
      cardBomba: "Presión cae bajo 294 kPa al exigir caudal en altas RPM.",
      cardO2: "Señal cae a mezcla pobre (<150 mV) por falta de gasolina.",
      cardRpm: "El motor ratea y pierde revoluciones en carretera."
    }
  },
  2: {
    nombre: "Falla 2: Sensor EOT en circuito abierto (cable roto o conector suelto)",
    dtc: "DTC 7-2 · MIL 7 cortos",
    explicacion:
      "Al abrirse el circuito del termistor NTC, la ECM lee 5.00 V constantes e interpreta motor congelado (-20 °C). Como medida fail-safe alarga el pulso de inyección en exceso, provocando humo negro, alto consumo y ahogo en caliente.",
    afectados: {
      cardEot: "Voltaje clavado en 5.00 V (resistencia O.L / circuito abierto).",
      cardInj: "Pulso alargado artificialmente por falsa lectura de motor frío.",
      cardO2: "Mezcla rica saturada (>850 mV) por exceso de combustible."
    }
  },
  3: {
    nombre: "Falla 3: Sensor de oxígeno (O2) contaminado o congelado",
    dtc: "DTC 21-1 · MIL 2 largos + 1 corto",
    explicacion:
      "La sonda Lambda queda congelada en ~450 mV y deja de oscilar. La ECM pierde retroalimentación en velocidad de crucero y entra en bucle abierto permanente (Open Loop), perdiendo eficiencia y aumentando el consumo.",
    afectados: {
      cardO2: "Señal congelada en ~450 mV; no oscila en bucle cerrado.",
      cardInj: "Inyección en bucle abierto fijo sin corrección fina de mezcla."
    }
  },
  4: {
    nombre: "Falla 4: Desgaste o 'hueco' en pista del sensor TP (30% – 42%)",
    dtc: "DTC 8-1 · MIL 8 cortos",
    explicacion:
      "La pista resistiva del acelerador está gastada en la zona de crucero. Al pasar entre 30% y 42% de acelerador, la señal cae a 0.00 V y la ECM cree que soltaste el gas, cortando la inyección y generando tirones bruscos.",
    afectados: {
      cardTps: "Caída brusca a 0.00 V al cruzar entre 30% y 42% de apertura.",
      cardRpm: "Tirones y caídas súbitas de RPM en velocidad de crucero.",
      cardInj: "Cortes intermitentes de pulso por lectura falsa de mariposa cerrada."
    }
  },
  5: {
    nombre: "Falla 5: Sistema de carga deficiente / batería baja (<12 V)",
    dtc: "Sin DTC directo",
    explicacion:
      "El regulador o estator no recarga la batería y el sistema opera bajo 12 V. El solenoide del inyector responde más lento y la bobina pierde pico de voltaje en altas RPM, causando fallos de chispa.",
    afectados: {
      cardBat: "Tensión bajo 12.3 V en operación; alternador no carga.",
      cardRpm: "Fallos de encendido y pérdida de potencia en altas RPM.",
      cardInj: "Bajo voltaje degrada el tiempo de apertura del inyector."
    }
  },
  6: {
    nombre: "Falla 6: Válvula IACV con bobina abierta o atascada",
    dtc: "DTC 29-1 · MIL 2 largos + 9 cortos",
    explicacion:
      "Una bobina del motor paso a paso está abierta (fuera de 110–150 Ω). La ECM pierde control del aire en ralentí, provocando oscilaciones fuertes en frío o que la moto se apague al soltar el acelerador.",
    afectados: {
      cardRpm: "Ralentí oscilante e inestable; tendencia a apagarse en frío.",
      cardInj: "Pasos IACV bloqueados; mezcla de ralentí descompensada."
    }
  },
  7: {
    nombre: "Falla 7: Fuga de vacío en admisión / señal MAP alta",
    dtc: "DTC 1-2 · MIL 1 corto",
    explicacion:
      "Entra aire no medido por el aislador de admisión o el sensor MAP falla marcando ~94 kPa (4.85 V) incluso en ralentí. La ECM calcula erróneamente alta carga del motor y sobreinyecta combustible a bajas RPM.",
    afectados: {
      cardMap: "Presión y voltaje anormalmente altos en ralentí (~4.85 V).",
      cardRpm: "Ralentí irregular y ahogo en baja por mezcla incorrecta.",
      cardInj: "Pulso excesivo al calcular falsa carga elevada."
    }
  },
  8: {
    nombre: "Falla 8: Inyector de combustible en circuito abierto",
    dtc: "DTC 12-1 · MIL 1 largo + 2 cortos",
    explicacion:
      "Bobinado del inyector abierto (O.L, fuera de 11–13 Ω) o cable P/Bl cortado. Por seguridad Honda, la ECM desactiva inyector, bomba y encendido; el arranque gira pero el motor no enciende.",
    afectados: {
      cardInj: "Pulso en 0.00 ms y resistencia O.L; corte de seguridad ECM.",
      cardBomba: "Bomba desactivada por protección ante DTC 12-1.",
      cardRpm: "Motor detenido (0 RPM); imposibilidad de arranque."
    }
  },
  9: {
    nombre: "Falla 9: Pérdida de señal del sensor CKP en caliente (>85 °C)",
    dtc: "Sin DTC (Pérdida de giro)",
    explicacion:
      "La bobina captadora del CKP se abre al dilatarse con el calor y su pico cae debajo de 0.7 V. Sin pulsos de cigüeñal, la ECM asume motor detenido y corta inmediatamente chispa e inyección.",
    afectados: {
      cardRpm: "Señal CKP cae a 0 Hz / 0 RPM; apagado súbito en caliente.",
      cardInj: "Sin pulsos de inyección al perder sincronización CKP."
    }
  },
  10: {
    nombre: "Falla 10: Sensor de inclinación (BAS) activado o en cortocircuito",
    dtc: "DTC 54-1 · MIL 5 largos + 4 cortos",
    explicacion:
      "La señal del pin A-26 cae a ~0.20 V (simulando caída >60°). La ECM activa el corte de emergencia desconectando bomba de combustible, inyector y encendido.",
    afectados: {
      cardBomba: "Bomba cortada por seguridad (0.0 kPa).",
      cardInj: "Inyección bloqueada en 0.00 ms por protección de caída.",
      cardRpm: "Motor apagado (0 RPM) hasta restablecer señal BAS."
    }
  }
};
