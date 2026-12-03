window.COMPONENTES_XR190L = {
  ECM: {
    codigo: "ECM · CONECTOR 33P",
    multimetroId: "BAT",
    nombre: "Módulo de Control del Motor (ECM / PGM-FI)",
    resumen: "Unidad de control que gestiona inyección, encendido, IACV, bomba y códigos MIL.",
    manual:
      "Conector 33P bajo la tapa lateral izquierda. Alimentación 12V por Bl/R y masa en A-1/A-2 (G). Distribuye referencia regulada de 5.0 V por Y/R (Pin A-6) y tierra de sensores SG por G/W (Pin A-4).",
    prueba:
      "Con llave en ON: verificar tensión de batería en línea Bl/R y salida exacta de 4.75 – 5.25 V entre Y/R (+) y G/W (-). Confirmar continuidad a masa en pines de tierra PG1/PG2.",
    foros:
      "DTC 33-2 (3 largos + 3 cortos): falla de EEPROM. En talleres rara vez se quema el ECM por sí solo; casi siempre los fallos atribuidos al ECM se deben a sulfatación en el conector 33P, batería en mal estado o masas flojas."
  },
  TPS_MAP_IAT: {
    codigo: "CONECTOR 5P · CUERPO 30 MM",
    multimetroId: "TPS",
    nombre: "Unidad de Sensores (TP, MAP e IAT)",
    resumen: "Módulo integrado en el cuerpo de aceleración GQ1QA: posición de mariposa, vacío y temperatura de aire.",
    manual:
      "Alimentación común 5V por Y/R (A-6) y masa G/W (A-4). Señales: TP por cable Y (A-5), MAP por Lg/Y (A-27) e IAT por Gr/Bu (A-14).",
    prueba:
      "Llave ON: Y/R a G/W = 4.75–5.25 V. TP (Y a G/W): ~0.50 V cerrado subiendo suave y linealmente hasta ~4.50 V abierto. MAP (Lg/Y a G/W) con motor apagado: 3.80 – 5.25 V.",
    foros:
      "Muy común en XR190L con alto kilometraje: desgaste de pista TP cerca del 30%–40% causando tirones en crucero (DTC 8-1). Tras limpiar el cuerpo de aceleración, siempre reiniciar el TP puenteando el conector 2P EOT (Y/Bu - G/W) menos de 10 s."
  },
  EOT: {
    codigo: "PIN A-24 · CONECTOR 2P",
    multimetroId: "EOT",
    nombre: "Sensor de Temperatura de Aceite del Motor (EOT)",
    resumen: "Termistor NTC en el cilindro (motor enfriado por aire) para regular mezcla en frío y caliente.",
    manual:
      "Conector 2P gris: Pin 1 señal TO cable Y/Bu (ECM A-24) y Pin 2 masa SG cable G/W (ECM A-4). Par de apriete: 15 N·m. Al subir la temperatura baja su resistencia y su voltaje.",
    prueba:
      "Desconectar sensor con motor frío (20 °C) y medir resistencia entre sus terminales: estándar de fábrica 2.5 – 2.8 kΩ. Con motor caliente (~90 °C) el voltaje cae por debajo de 0.8 V.",
    foros:
      "DTC 7-2 (7 parpadeos cortos) por cable Y/Bu partido o conector flojo: la moto enciende bien en frío pero al calentar se ahoga, gasta mucha gasolina y ennegrece la bujía por exceso de inyección."
  },
  INJ: {
    codigo: "PIN A-16 · CONECTOR 2P",
    multimetroId: "INJ",
    nombre: "Inyector de Combustible",
    resumen: "Solenoide de inyección presurizado a 294 kPa (42.6 PSI) controlado a masa por la ECM.",
    manual:
      "Conector 2P: cable Bl/R trae +12 V de alimentación tras relé y cable P/Bl va al Pin A-16 (INJ) de la ECM, que conmuta a masa en milisegundos.",
    prueba:
      "Conector desconectado a ~24 °C: medir resistencia entre terminales A y B del inyector. Estándar del manual: 11 – 13 Ω. Con llave ON verificar 12 V en Bl/R.",
    foros:
      "DTC 12-1 (1 largo + 2 cortos) bloquea bomba y encendido por seguridad. En talleres es frecuente encontrar microfiltro del inyector obstruido por gasolina sucia, causando pérdida de potencia sin disparar DTC."
  },
  IACV: {
    codigo: "CONECTOR 4P · A-20/21/31/32",
    multimetroId: "IACV",
    nombre: "Válvula de Control de Aire de Ralentí (IACV)",
    resumen: "Motor paso a paso que regula el paso de aire en ralentí (1,400 ± 100 RPM) y arranque en frío.",
    manual:
      "Conector 4P: Bobina 1 en Br/W (A-21) y Br/Bl (A-32); Bobina 2 en Bu/W (A-20) y Bu/Bl (A-31). Ajusta automáticamente el ralentí acelerado en frío.",
    prueba:
      "Conector 4P desconectado (25 °C): resistencia entre A–D y B–C debe estar entre 110 – 150 Ω, y sin continuidad (O.L) entre A–B ni C–D.",
    foros:
      "Falla clásica en XR190L: acumulación de carbón en el asiento de la válvula deslizante provocando ralentí acelerado, inestable o que la moto se apague al soltar el acelerador (DTC 29-1 si la bobina abre)."
  },
  O2: {
    codigo: "PIN A-3 · CONECTOR 2P",
    multimetroId: "O2",
    nombre: "Sensor de Oxígeno (Sonda Lambda)",
    resumen: "Sensor en el colector de escape que corrige la mezcla en bucle cerrado.",
    manual:
      "Cable de señal Bl/W conectado al Pin A-3 del ECM. Par de apriete: 25 N·m. Opera en bucle cerrado cuando el motor supera ~60 °C, oscilando entre ~100 mV (pobre) y ~900 mV (rica).",
    prueba:
      "Con motor caliente en ralentí o crucero, observar oscilación constante entre 0.1 V y 0.9 V con multímetro de alta impedancia u osciloscopio.",
    foros:
      "DTC 21-1 (2 largos + 1 corto). En foros suele fallar por contaminación de aceite quemado, gasolina de mala calidad o cable Bl/W quemado contra el escape."
  },
  CKP: {
    codigo: "PINES A-12 / A-23 · 2P",
    multimetroId: "CKP",
    nombre: "Sensor de Posición del Cigüeñal (CKP)",
    resumen: "Captador inductivo en el volante magnético que informa RPM y sincronización.",
    manual:
      "Cables Bu/Y (PCP, Pin A-12) y W/Y (PCM, Pin A-23). Sin su señal alterna, la ECM no dispara chispa ni pulsos de inyección.",
    prueba:
      "Medir resistencia de bobina (100 – 130 Ω). Con adaptador de pico de tensión al dar arranque: mínimo 0.7 V pico según manual.",
    foros:
      "Falla típica de taller: la moto funciona bien en frío, pero al calentarse (>85 °C) el CKP se abre internamente, la moto se apaga de golpe sin DTC y vuelve a prender tras enfriarse 15 minutos."
  },
  BOBINA: {
    codigo: "PIN A-11 (IGPLS) · BUJÍA",
    multimetroId: "BAT",
    nombre: "Bobina de Encendido y Bujía NGK CPR8EA-9",
    resumen: "Genera el alto voltaje para la chispa con avance de 8° APMS en ralentí.",
    manual:
      "Recibe +12 V por Bl/R y pulso de disparo desde la ECM por P/Bu (Pin A-11). Bujía especificada: NGK CPR8EA-9 con luz de electrodos de 0.80 – 0.90 mm.",
    prueba:
      "Con adaptador de pico de tensión en primario (P/Bu a masa) accionando el arranque: mínimo 100 V pico. Revisar resistencia de capuchón (~5 kΩ).",
    foros:
      "Capuchón de bujía con humedad o resistencia abierta y bujías con electrodo gastado provocan tirones fuertes bajo lluvia o en altas revoluciones (5ª marcha)."
  },
  BAT: {
    codigo: "YTX7L-BS · 12V 6Ah",
    multimetroId: "BAT",
    nombre: "Batería y Sistema de Carga (Alternador / Regulador)",
    resumen: "Energía de arranque y estabilización de 14.0 – 14.6 V en operación.",
    manual:
      "Batería YTX7L-BS (12V 6Ah), fusible principal 15A y secundarios 10A x 2. Alternador monofásico de 0.165 kW a 5,000 RPM con bobina de carga de 0.2 – 1.2 Ω (20 °C).",
    prueba:
      "Reposo (20 °C): ≥ 12.8 V cargada; < 12.3 V requiere carga. En marcha a 5,000 RPM debe regular entre 14.0 y 14.6 V.",
    foros:
      "Regulador/rectificador dañado o bornes sulfatados hacen caer la tensión bajo 12 V; en motos EFI esto descompensa el tiempo muerto del inyector y causa fallos de encendido en alta."
  },
  BAS: {
    codigo: "PIN A-26 · CONECTOR 3P",
    multimetroId: "BAS",
    nombre: "Sensor de Ángulo del Bastidor (BAS)",
    resumen: "Sensor de inclinación de seguridad que corta motor y bomba ante una caída.",
    manual:
      "Conector 3P: Y/R (+5 V VCC), G/W (tierra SG) y señal BANK por R/Bu al Pin A-26 del ECM. Par de apriete: 5.8 N·m.",
    prueba:
      "Con llave ON en posición vertical normal: señal R/Bu entre 3.70 – 4.40 V. Inclinado >60° cae a 0.40 – 1.40 V.",
    foros:
      "DTC 54-1 (5 largos + 4 cortos). En foros ocurre tras caídas o por instalar el sensor al revés después de desarmar el frente: la moto da arranque pero no enciende."
  },
  BOMBA: {
    codigo: "CONECTOR 5P · 294 kPa",
    multimetroId: "BAT",
    nombre: "Unidad de Bomba y Filtro de Combustible",
    resumen: "Presuriza el riel a 294 kPa (42.6 PSI) con cebado de 2 s y aviso de filtro obstruido.",
    manual:
      "Presión estándar en ralentí: 294 kPa. Caudal mínimo: 58.6 cm³ cada 10 s a 12 V. Al dar llave ON ceba exactamente 2 segundos. Incluye conducto respiradero superior de aviso de obstrucción.",
    prueba:
      "Conectar manómetro en línea rápida (estándar 294 kPa). Si la aguja vibra u oscila en ralentí o cae al acelerar, reemplazar el filtro interno.",
    foros:
      "Una de las fallas más consultadas en foros de XR190L: el filtro interno se tapa y al bajar de medio tanque la moto ratea y se ahoga a más de 80 km/h (función de aviso del respiradero Honda)."
  }
};
