#include "SimuladorXR190L.h"
#include <algorithm>
#include <cmath>
#include <sstream>

namespace {
    // Relaciones de transmisión Honda XR190L (Manual 00X65-K79A-001)
    constexpr double RED_PRIMARIA = 3.136;
    constexpr double RED_FINAL = 3.000;
    constexpr double CIRCUNFERENCIA_RUEDA_M = 1.979; // Neumático trasero 110/90-17

    double relacionMarcha(int marcha) {
        switch (marcha) {
            case 1: return 2.785;
            case 2: return 1.789;
            case 3: return 1.368;
            case 4: return 1.090;
            case 5: return 0.928;
            default: return 0.0; // Neutro (0)
        }
    }

    double calcularRpmDesdeVelocidad(double kmh, int marcha) {
        if (marcha < 1 || marcha > 5 || kmh <= 0.1) return 0.0;
        const double m_por_min = (kmh * 1000.0) / 60.0;
        const double rpm_rueda = m_por_min / CIRCUNFERENCIA_RUEDA_M;
        return rpm_rueda * relacionMarcha(marcha) * RED_PRIMARIA * RED_FINAL;
    }

    double calcularVelocidadDesdeRpm(double rpm, int marcha) {
        if (marcha < 1 || marcha > 5 || rpm <= 1.0) return 0.0;
        const double rpm_rueda = rpm / (relacionMarcha(marcha) * RED_PRIMARIA * RED_FINAL);
        const double m_por_min = rpm_rueda * CIRCUNFERENCIA_RUEDA_M;
        return (m_por_min * 60.0) / 1000.0;
    }
}

SimuladorXR190L::SimuladorXR190L()
    : presetActual(PresetConduccion::FRIO_ARRANQUE),
      presionCombustibleKPa(294.0),
      tiempoCebadoRestante(0.0),
      tiempoArranqueRestante(0.0),
      tiempoSimuladoSeg(0.0),
      marchaEngranada(0),
      velocidadKmh(0.0),
      fallaActivaId(0),
      codigoDTC("0-0"),
      milActivo(false),
      patronDestellosMIL("OFF"),
      modoRetoActivo(false),
      fallaOcultaId(0),
      rng(std::random_device{}()) {

    sensores.push_back(std::make_unique<SensorEOT>());
    sensores.push_back(std::make_unique<SensorTPS>());
    sensores.push_back(std::make_unique<SensorMAP>());
    sensores.push_back(std::make_unique<SensorIAT>());
    sensores.push_back(std::make_unique<SensorO2>());
    sensores.push_back(std::make_unique<SensorCKP>());
    sensores.push_back(std::make_unique<SensorBAS>());

    // Estado inicial: llave ON, motor en frío listo para arranque o calentamiento
    estado.llave_on = true;
    estado.motor_encendido = true;
    estado.tension_bateria = 14.1;
    aplicarPresetInterno(PresetConduccion::FRIO_ARRANQUE);
    cicloReloj(0.1);
}

Sensor* SimuladorXR190L::buscarSensor(const std::string& nombre) {
    for (auto& s : sensores) {
        if (s->getNombre() == nombre) return s.get();
    }
    return nullptr;
}

const Sensor* SimuladorXR190L::buscarSensor(const std::string& nombre) const {
    for (const auto& s : sensores) {
        if (s->getNombre() == nombre) return s.get();
    }
    return nullptr;
}

std::string SimuladorXR190L::presetToString(PresetConduccion preset) {
    switch (preset) {
        case PresetConduccion::FRIO_ARRANQUE: return "FRIO_ARRANQUE";
        case PresetConduccion::CRUCERO_60:    return "CRUCERO_60";
        case PresetConduccion::CARRETERA_110: return "CARRETERA_110";
        default:                              return "MANUAL";
    }
}

PresetConduccion SimuladorXR190L::stringToPreset(const std::string& texto) {
    if (texto == "FRIO_ARRANQUE" || texto == "FRIO") return PresetConduccion::FRIO_ARRANQUE;
    if (texto == "CRUCERO_60" || texto == "60")       return PresetConduccion::CRUCERO_60;
    if (texto == "CARRETERA_110" || texto == "110")   return PresetConduccion::CARRETERA_110;
    return PresetConduccion::MANUAL;
}

std::string SimuladorXR190L::escaparJson(const std::string& texto) {
    std::string out;
    for (char c : texto) {
        if (c == '"') out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else out += c;
    }
    return out;
}

void SimuladorXR190L::aplicarPresetInterno(PresetConduccion preset) {
    presetActual = preset;

    if (preset == PresetConduccion::FRIO_ARRANQUE) {
        marchaEngranada = 0;
        velocidadKmh = 0.0;
        estado.marcha = 0;
        estado.velocidad_kmh = 0.0;
        estado.apertura_acelerador_pct = 0.0;
        estado.temperatura_aceite = 24.0;
        estado.temperatura_aire = 20.0;
        estado.rpm = 1800.0;
        estado.motor_encendido = estado.llave_on;
    } else if (preset == PresetConduccion::CRUCERO_60) {
        marchaEngranada = 4;
        velocidadKmh = 60.0;
        estado.marcha = 4;
        estado.velocidad_kmh = 60.0;
        estado.apertura_acelerador_pct = 28.0;
        estado.temperatura_aceite = 90.0;
        estado.temperatura_aire = 25.0;
        estado.rpm = calcularRpmDesdeVelocidad(60.0, 4); // ~5182 RPM
        estado.motor_encendido = estado.llave_on;
    } else if (preset == PresetConduccion::CARRETERA_110) {
        marchaEngranada = 5;
        velocidadKmh = 110.0;
        estado.marcha = 5;
        estado.velocidad_kmh = 110.0;
        estado.apertura_acelerador_pct = 95.0;
        estado.temperatura_aceite = 110.0;
        estado.temperatura_aire = 28.0;
        estado.rpm = calcularRpmDesdeVelocidad(110.0, 5); // ~8089 RPM
        estado.motor_encendido = estado.llave_on;
    } else {
        presetActual = PresetConduccion::MANUAL;
    }
}

void SimuladorXR190L::setLlave(bool encendida) {
    const bool cambioAOn = (!estado.llave_on && encendida);
    estado.llave_on = encendida;

    if (!encendida) {
        estado.motor_encendido = false;
        estado.arranque_activo = false;
        estado.cebado_bomba_activo = false;
        tiempoCebadoRestante = 0.0;
        tiempoArranqueRestante = 0.0;
        estado.rpm = 0.0;
        velocidadKmh = 0.0;
        estado.velocidad_kmh = 0.0;
        presionCombustibleKPa = 0.0;
        estado.tension_bateria = (fallaActivaId == 5) ? 11.4 : 12.8;
    } else if (cambioAOn) {
        // Cebado de bomba de 2.0 segundos al pasar llave a ON
        tiempoCebadoRestante = 2.0;
        estado.cebado_bomba_activo = true;
        presionCombustibleKPa = 294.0;
        estado.tension_bateria = (fallaActivaId == 5) ? 11.5 : 12.7;
    }
}

void SimuladorXR190L::activarArranque() {
    if (!estado.llave_on) return;
    tiempoArranqueRestante = 1.2;
    estado.arranque_activo = true;
    tiempoCebadoRestante = 2.0;
    estado.cebado_bomba_activo = true;
}

void SimuladorXR190L::seleccionarPreset(PresetConduccion preset) {
    if (!estado.llave_on) {
        setLlave(true);
    }
    aplicarPresetInterno(preset);
}

void SimuladorXR190L::setAceleradorManual(double porcentaje) {
    presetActual = PresetConduccion::MANUAL;
    estado.apertura_acelerador_pct = std::clamp(porcentaje, 0.0, 100.0);

    if (marchaEngranada == 0) {
        marchaEngranada = 1;
        estado.marcha = 1;
    }

    const double rpm_objetivo = 1400.0 + (estado.apertura_acelerador_pct / 100.0) * 6700.0;
    estado.rpm = rpm_objetivo;
    velocidadKmh = calcularVelocidadDesdeRpm(estado.rpm, marchaEngranada);
    estado.velocidad_kmh = velocidadKmh;
}

void SimuladorXR190L::inyectarFalla(int idFalla) {
    fallaActivaId = std::clamp(idFalla, 0, 10);
    for (auto& s : sensores) {
        s->inyectarFalla(fallaActivaId);
    }

    if (fallaActivaId == 5) {
        estado.tension_bateria = 11.4;
    } else if (estado.llave_on && !estado.motor_encendido) {
        estado.tension_bateria = 12.8;
    }
}

void SimuladorXR190L::iniciarModoReto() {
    modoRetoActivo = true;
    std::uniform_int_distribution<int> dist(1, 10);
    fallaOcultaId = dist(rng);
    inyectarFalla(fallaOcultaId);
}

void SimuladorXR190L::cancelarModoReto() {
    modoRetoActivo = false;
    fallaOcultaId = 0;
    inyectarFalla(0);
}

std::string SimuladorXR190L::evaluarDiagnosticoReto(int idFallaPropuesta) {
    const int fallaReal = modoRetoActivo ? fallaOcultaId : fallaActivaId;
    const bool acerto = (idFallaPropuesta == fallaReal);

    std::ostringstream oss;
    oss << "{\"modo_reto_activo\":" << (modoRetoActivo ? "true" : "false") << ","
        << "\"falla_propuesta\":" << idFallaPropuesta << ","
        << "\"falla_real\":" << fallaReal << ","
        << "\"acierto\":" << (acerto ? "true" : "false") << ","
        << "\"mensaje\":\"" << (acerto
            ? "Diagnostico correcto: identificaste la falla real usando los datos y mediciones."
            : "Diagnostico incorrecto: revisa las mediciones del multimetro, osciloscopio y el codigo MIL.")
        << "\"}";
    return oss.str();
}

void SimuladorXR190L::actualizarDinamicaMotor(double dt_seg) {
    tiempoSimuladoSeg += dt_seg;

    if (tiempoCebadoRestante > 0.0) {
        tiempoCebadoRestante = std::max(0.0, tiempoCebadoRestante - dt_seg);
        estado.cebado_bomba_activo = (tiempoCebadoRestante > 0.0);
    }

    if (!estado.llave_on) {
        estado.rpm = 0.0;
        velocidadKmh = 0.0;
        estado.velocidad_kmh = 0.0;
        presionCombustibleKPa = 0.0;
        return;
    }

    // Fallas críticas que impiden o cortan el funcionamiento del motor:
    // Falla 8: Inyector abierto (DTC 12-1) -> motor no arranca / se detiene
    // Falla 10: Sensor BAS activado / corto (DTC 54-1) -> corte de seguridad
    const bool bloqueoPorInyector = (fallaActivaId == 8);
    const bool bloqueoPorBAS = (fallaActivaId == 10);

    if (tiempoArranqueRestante > 0.0) {
        tiempoArranqueRestante = std::max(0.0, tiempoArranqueRestante - dt_seg);
        estado.arranque_activo = (tiempoArranqueRestante > 0.0);
        estado.tension_bateria = (fallaActivaId == 5) ? 10.1 : 10.8;
        presionCombustibleKPa = bloqueoPorBAS ? 0.0 : 294.0;

        if (bloqueoPorInyector || bloqueoPorBAS) {
            estado.motor_encendido = false;
            estado.rpm = estado.arranque_activo ? 320.0 : 0.0;
            return;
        }

        if (!estado.arranque_activo) {
            estado.motor_encendido = true;
        }
    }

    if (bloqueoPorInyector || bloqueoPorBAS) {
        estado.motor_encendido = false;
        estado.rpm = 0.0;
        velocidadKmh = 0.0;
        estado.velocidad_kmh = 0.0;
        presionCombustibleKPa = 0.0;
        estado.tension_bateria = (fallaActivaId == 5) ? 11.3 : 12.6;
        return;
    }

    if (!estado.motor_encendido) {
        estado.rpm = 0.0;
        velocidadKmh = 0.0;
        estado.velocidad_kmh = 0.0;
        presionCombustibleKPa = estado.cebado_bomba_activo ? 294.0 : 0.0;
        estado.tension_bateria = (fallaActivaId == 5) ? 11.4 : 12.7;
        return;
    }

    // Calentamiento progresivo en modo FRIO_ARRANQUE o MANUAL
    if (presetActual == PresetConduccion::FRIO_ARRANQUE) {
        marchaEngranada = 0;
        velocidadKmh = 0.0;
        estado.marcha = 0;
        estado.velocidad_kmh = 0.0;
        estado.apertura_acelerador_pct = 0.0;

        // Sube suavemente de 24 °C hacia 88 °C
        if (estado.temperatura_aceite < 88.0) {
            estado.temperatura_aceite = std::min(88.0, estado.temperatura_aceite + dt_seg * 0.65);
        }

        const double progresoCalor = std::clamp((estado.temperatura_aceite - 24.0) / (88.0 - 24.0), 0.0, 1.0);
        double rpm_base = 1800.0 - progresoCalor * 400.0; // 1800 -> 1400 RPM

        // Falla 6: IACV abierta -> ralentí inestable o apagado en frío
        if (fallaActivaId == 6) {
            rpm_base = 850.0 + 350.0 * std::sin(tiempoSimuladoSeg * 4.5);
        }
        // Falla 7: Fuga de vacío / MAP -> ralentí inestable
        if (fallaActivaId == 7) {
            rpm_base += 280.0 * std::sin(tiempoSimuladoSeg * 3.2);
        }

        estado.rpm = std::max(0.0, rpm_base);
    } else if (presetActual == PresetConduccion::CRUCERO_60) {
        marchaEngranada = 4;
        velocidadKmh = 60.0;
        estado.marcha = 4;
        estado.velocidad_kmh = 60.0;
        estado.apertura_acelerador_pct = 28.0;
        estado.temperatura_aceite = 90.0;
        estado.rpm = calcularRpmDesdeVelocidad(60.0, 4); // ~5182 RPM

        // Falla 4: Hueco en pista TPS entre 30% y 42% (simulación de tirones al pisar/oscilar)
        if (fallaActivaId == 4) {
            const double oscilacion = 35.0 + 8.0 * std::sin(tiempoSimuladoSeg * 5.0);
            estado.apertura_acelerador_pct = oscilacion;
            if (oscilacion >= 30.0 && oscilacion <= 42.0) {
                estado.rpm *= 0.72;
            }
        }
    } else if (presetActual == PresetConduccion::CARRETERA_110) {
        marchaEngranada = 5;
        velocidadKmh = 110.0;
        estado.marcha = 5;
        estado.velocidad_kmh = 110.0;
        estado.apertura_acelerador_pct = 95.0;
        estado.temperatura_aceite = 110.0;
        estado.rpm = calcularRpmDesdeVelocidad(110.0, 5); // ~8089 RPM

        // Falla 1: Filtro/bomba deficiente en alta carga -> caída de presión y rateo en altas RPM
        if (fallaActivaId == 1) {
            presionCombustibleKPa = 152.0;
            const bool rateo = (std::sin(tiempoSimuladoSeg * 9.0) > 0.25);
            if (rateo) {
                estado.rpm = 4350.0;
                velocidadKmh = calcularVelocidadDesdeRpm(estado.rpm, 5);
                estado.velocidad_kmh = velocidadKmh;
            }
        }

        // Falla 5: Sistema de carga deficiente -> tensión baja (<12 V) y fallos en altas RPM
        if (fallaActivaId == 5 && std::cos(tiempoSimuladoSeg * 7.0) > 0.35) {
            estado.rpm = 5100.0;
            velocidadKmh = calcularVelocidadDesdeRpm(estado.rpm, 5);
            estado.velocidad_kmh = velocidadKmh;
        }
    } else {
        // Modo MANUAL
        if (estado.temperatura_aceite < 92.0) {
            estado.temperatura_aceite = std::min(92.0, estado.temperatura_aceite + dt_seg * 0.4);
        }
        if (fallaActivaId == 4 && estado.apertura_acelerador_pct >= 30.0 && estado.apertura_acelerador_pct <= 42.0) {
            estado.rpm *= 0.75;
        }
        if (marchaEngranada >= 1 && marchaEngranada <= 5) {
            velocidadKmh = calcularVelocidadDesdeRpm(estado.rpm, marchaEngranada);
            estado.velocidad_kmh = velocidadKmh;
        }
    }

    // Falla 9: Sensor CKP pierde señal en caliente (> 85 °C) -> motor se apaga (0 RPM)
    if (fallaActivaId == 9 && estado.temperatura_aceite > 85.0) {
        estado.rpm = 0.0;
        velocidadKmh = 0.0;
        estado.velocidad_kmh = 0.0;
        estado.motor_encendido = false;
    }

    // Presión de combustible nominal (294 kPa) salvo Falla 1 en alta carga
    if (!(fallaActivaId == 1 && presetActual == PresetConduccion::CARRETERA_110)) {
        presionCombustibleKPa = 294.0;
    }

    // Presión de admisión (MAP) según apertura del acelerador y Falla 7
    if (fallaActivaId == 7) {
        estado.presion_admision_kpa = 94.0;
    } else {
        const double vacio_base = 38.0; // kPa en ralentí cerrado
        estado.presion_admision_kpa = vacio_base + (estado.apertura_acelerador_pct / 100.0) * 58.0;
    }

    // Tensión de batería / sistema de carga
    if (fallaActivaId == 5) {
        estado.tension_bateria = 11.4;
    } else {
        estado.tension_bateria = (estado.rpm > 1800.0) ? 14.25 : 13.85;
    }
}

void SimuladorXR190L::evaluarDiagnosticoYMil() {
    codigoDTC = "0-0";
    patronDestellosMIL = "OFF";
    milActivo = false;

    if (!estado.llave_on) return;

    // Si está en Modo Reto, no exponemos el DTC directo si el usuario debe diagnosticar
    // o bien mostramos MIL encendido si hay código real según manual:
    switch (fallaActivaId) {
        case 2: // Falla 2: Sensor EOT circuito abierto -> DTC 7-2 (7 cortos)
            codigoDTC = "7-2";
            patronDestellosMIL = "0-7";
            milActivo = true;
            break;
        case 3: // Falla 3: Sensor O2 degradado -> DTC 21-1 (2 largos + 1 corto)
            codigoDTC = "21-1";
            patronDestellosMIL = "2-1";
            milActivo = true;
            break;
        case 4: // Falla 4: TPS con hueco en pista -> DTC 8-1 (8 cortos)
            codigoDTC = "8-1";
            patronDestellosMIL = "0-8";
            milActivo = true;
            break;
        case 6: // Falla 6: IACV bobina abierta -> DTC 29-1 (2 largos + 9 cortos)
            codigoDTC = "29-1";
            patronDestellosMIL = "2-9";
            milActivo = true;
            break;
        case 7: // Falla 7: MAP / fuga vacío -> DTC 1-2 (1 corto)
            codigoDTC = "1-2";
            patronDestellosMIL = "0-1";
            milActivo = true;
            break;
        case 8: // Falla 8: Inyector abierto -> DTC 12-1 (1 largo + 2 cortos)
            codigoDTC = "12-1";
            patronDestellosMIL = "1-2";
            milActivo = true;
            break;
        case 10: // Falla 10: Sensor BAS en corto -> DTC 54-1 (5 largos + 4 cortos)
            codigoDTC = "54-1";
            patronDestellosMIL = "5-4";
            milActivo = true;
            break;
        default:
            // Fallas 1, 5 y 9 no generan DTC directo de sensor PGM-FI en este modelo
            codigoDTC = "0-0";
            patronDestellosMIL = "OFF";
            milActivo = false;
            break;
    }
}

void SimuladorXR190L::cicloReloj(double dt_seg) {
    actualizarDinamicaMotor(dt_seg);

    for (auto& s : sensores) {
        s->actualizar(estado, dt_seg);
    }

    iacv.actualizar(estado.temperatura_aceite, estado.apertura_acelerador_pct, fallaActivaId == 6);
    inyector.actualizar(
        estado.rpm,
        estado.temperatura_aceite,
        estado.apertura_acelerador_pct,
        presionCombustibleKPa,
        estado.motor_encendido,
        fallaActivaId == 8,
        fallaActivaId == 10
    );

    evaluarDiagnosticoYMil();
}

ResultadoMedicion SimuladorXR190L::medirConMultimetro(const std::string& componente, const std::string& modo) const {
    ResultadoMedicion res;
    res.componente = componente;
    res.modo = modo;

    if (componente == "BAT") {
        res.terminalesPrueba = "Bornes (+) Rojo y (-) Verde/Masa";
        res.unidad = "V";
        res.valorMedido = estado.tension_bateria;
        return res;
    }

    if (componente == "INJ") {
        res.terminalesPrueba = "Conector 2P Inyector (Bl/R y P/Bl)";
        if (modo == "VDC") {
            res.unidad = "V";
            res.valorMedido = estado.llave_on ? estado.tension_bateria : 0.0;
        } else if (modo == "CONTINUIDAD") {
            res.unidad = "CONT";
            const bool ok = (inyector.getResistenciaOhm() < 50.0);
            res.continuidadAcustica = ok;
            res.valorMedido = ok ? 0.2 : 0.0;
            res.sobrecargaOL = !ok;
        } else {
            res.unidad = "OHM";
            const double ohm = inyector.getResistenciaOhm();
            if (ohm >= RESISTENCIA_CIRCUITO_ABIERTO * 0.5) {
                res.sobrecargaOL = true;
                res.valorMedido = 0.0;
            } else {
                res.valorMedido = ohm;
            }
        }
        return res;
    }

    if (componente == "IACV") {
        res.terminalesPrueba = "Conector 4P IACV (Pares Br/W-Br/Bl y Bu/W-Bu/Bl)";
        res.unidad = "OHM";
        const double ohm = iacv.getResistenciaOhm();
        if (ohm >= RESISTENCIA_CIRCUITO_ABIERTO * 0.5) {
            res.sobrecargaOL = true;
            res.valorMedido = 0.0;
        } else {
            res.valorMedido = ohm;
        }
        return res;
    }

    const Sensor* s = buscarSensor(componente);
    if (!s) {
        res.terminalesPrueba = "Componente no reconocido";
        res.unidad = "ERR";
        return res;
    }

    res.terminalesPrueba = "Pin ECM " + s->getPinECM() + " (" + s->getColorCable() + ") vs Masa SG (G/W)";

    if (modo == "VDC") {
        res.unidad = (componente == "O2") ? "mV" : "V";
        res.valorMedido = (componente == "O2") ? (s->getVoltajeSalida() * 1000.0) : s->getVoltajeSalida();
    } else if (modo == "CONTINUIDAD") {
        res.unidad = "CONT";
        const double ohm = s->medirResistencia();
        const bool ok = (ohm < 50000.0);
        res.continuidadAcustica = ok;
        res.sobrecargaOL = !ok;
        res.valorMedido = ok ? ohm : 0.0;
    } else {
        res.unidad = "OHM";
        const double ohm = s->medirResistencia();
        if (ohm >= RESISTENCIA_CIRCUITO_ABIERTO * 0.5) {
            res.sobrecargaOL = true;
            res.valorMedido = 0.0;
        } else {
            res.valorMedido = ohm;
        }
    }

    return res;
}

std::string SimuladorXR190L::exportarEstadoJSON() const {
    return exportarEstadoJSON("");
}

std::string SimuladorXR190L::exportarEstadoJSON(const std::string& extraJson) const {
    const Sensor* sEot = buscarSensor("EOT");
    const Sensor* sTps = buscarSensor("TPS");
    const Sensor* sMap = buscarSensor("MAP");
    const Sensor* sIat = buscarSensor("IAT");
    const Sensor* sO2  = buscarSensor("O2");
    const Sensor* sCkp = buscarSensor("CKP");
    const Sensor* sBas = buscarSensor("BAS");

    const double vEot = sEot ? sEot->getVoltajeSalida() : 0.0;
    const double vTps = sTps ? sTps->getVoltajeSalida() : 0.0;
    const double vMap = sMap ? sMap->getVoltajeSalida() : 0.0;
    const double vIat = sIat ? sIat->getVoltajeSalida() : 0.0;
    const double vO2  = sO2  ? sO2->getVoltajeSalida()  : 0.0;
    const double vBas = sBas ? sBas->getVoltajeSalida() : 0.0;

    const double ckpHz  = (estado.rpm / 60.0) * 2.0;
    const double ckpVpp = (estado.rpm > 1.0)
        ? ((fallaActivaId == 9 && estado.temperatura_aceite > 85.0) ? 0.05 : std::clamp(0.75 + (estado.rpm / 8100.0) * 4.05, 0.75, 5.20))
        : 0.0;
    const double injFreqHz = (estado.rpm > 1.0) ? (estado.rpm / 120.0) : 0.0;
    const double psi = presionCombustibleKPa * 0.145038;

    std::string modoO2 = "OPEN_LOOP";
    if (fallaActivaId == 3) modoO2 = "FAULT_OPEN_LOOP";
    else if (estado.temperatura_aceite >= 60.0 && estado.apertura_acelerador_pct <= 85.0) modoO2 = "CLOSED_LOOP";
    else if (estado.apertura_acelerador_pct > 85.0) modoO2 = "WOT_ENRICHMENT";

    std::ostringstream oss;
    oss << "{"
        << "\"vehiculo\":{"
            << "\"llave_contacto\":" << (estado.llave_on ? "true" : "false") << ","
            << "\"arranque_activo\":" << (estado.arranque_activo ? "true" : "false") << ","
            << "\"motor_encendido\":" << (estado.motor_encendido ? "true" : "false") << ","
            << "\"preset_actual\":\"" << presetToString(presetActual) << "\","
            << "\"marcha_engranada\":" << marchaEngranada << ","
            << "\"velocidad_kmh\":" << velocidadKmh << ","
            << "\"rpm\":" << static_cast<int>(std::round(estado.rpm)) << ","
            << "\"voltaje_bateria\":" << estado.tension_bateria
        << "},"
        << "\"sensores\":{"
            << "\"eot\":{\"temperatura_c\":" << estado.temperatura_aceite << ",\"voltaje_v\":" << vEot << ",\"pin\":\"A-24\",\"color\":\"Y/Bu\"},"
            << "\"tps\":{\"apertura_pct\":" << estado.apertura_acelerador_pct << ",\"voltaje_v\":" << vTps << ",\"pin\":\"A-5\",\"color\":\"Y\"},"
            << "\"map\":{\"presion_kpa\":" << estado.presion_admision_kpa << ",\"voltaje_v\":" << vMap << ",\"pin\":\"A-27\",\"color\":\"Lg/Y\"},"
            << "\"iat\":{\"temperatura_c\":" << estado.temperatura_aire << ",\"voltaje_v\":" << vIat << ",\"pin\":\"A-14\",\"color\":\"Gr/Bu\"},"
            << "\"o2\":{\"potencial_mv\":" << (vO2 * 1000.0) << ",\"modo\":\"" << modoO2 << "\",\"pin\":\"A-3\",\"color\":\"Bl/W\"},"
            << "\"bas\":{\"angulo_grados\":" << ((fallaActivaId == 10) ? 65.0 : 0.0) << ",\"voltaje_v\":" << vBas << ",\"pin\":\"A-26\",\"color\":\"R/Bu\"}"
        << "},"
        << "\"actuadores\":{"
            << "\"presion_combustible_kpa\":" << presionCombustibleKPa << ","
            << "\"presion_combustible_psi\":" << psi << ","
            << "\"inyector_pulso_ms\":" << inyector.getAnchoPulsoMs() << ","
            << "\"inyector_duty_pct\":" << inyector.getCicloTrabajoPct() << ","
            << "\"iacv_pasos\":" << iacv.getPasos() << ","
            << "\"bomba_cebado_activa\":" << (estado.cebado_bomba_activo ? "true" : "false")
        << "},"
        << "\"diagnostico\":{"
            << "\"falla_inyectada_id\":" << (modoRetoActivo ? 0 : fallaActivaId) << ","
            << "\"dtc_codigo\":\"" << escaparJson(codigoDTC) << "\","
            << "\"mil_activo\":" << (milActivo ? "true" : "false") << ","
            << "\"mil_patron_destellos\":\"" << escaparJson(patronDestellosMIL) << "\","
            << "\"modo_reto_activo\":" << (modoRetoActivo ? "true" : "false")
        << "},"
        << "\"osciloscopio\":{"
            << "\"ckp_hz\":" << ckpHz << ","
            << "\"ckp_vpp\":" << ckpVpp << ","
            << "\"ckp_offset_v\":0.0,"
            << "\"inj_frecuencia_hz\":" << injFreqHz << ","
            << "\"inj_ancho_ms\":" << inyector.getAnchoPulsoMs() << ","
            << "\"inj_vpp\":" << estado.tension_bateria << ","
            << "\"tps_v\":" << vTps << ","
            << "\"o2_mv\":" << (vO2 * 1000.0)
        << "}";

    if (!extraJson.empty()) {
        oss << ",\"resultado_reto\":" << extraJson;
    }

    oss << "}";
    return oss.str();
}