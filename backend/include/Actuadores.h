#ifndef ACTUADORES_H
#define ACTUADORES_H

#include <string>
#include <algorithm>
#include <cmath>
#include "SensoresPGMFI.h"

class InyectorCombustible {
private:
    double resistenciaOhm;   // Estándar manual: 11 - 13 Ohm a 24 °C
    double anchoPulsoMs;    // Milisegundos
    double cicloTrabajoPct; // Duty cycle %
    bool corteSeguridad;

public:
    InyectorCombustible()
        : resistenciaOhm(12.0), anchoPulsoMs(3.60), cicloTrabajoPct(5.4), corteSeguridad(false) {}

    void actualizar(double rpm, double temp_eot, double tps_pct, double presion_kpa,
                    bool motor_encendido, bool falla_inyector_12_1, bool falla_bas_54_1) {
        corteSeguridad = falla_inyector_12_1 || falla_bas_54_1;
        resistenciaOhm = falla_inyector_12_1 ? RESISTENCIA_CIRCUITO_ABIERTO : 12.0;

        if (!motor_encendido || corteSeguridad || rpm <= 1.0) {
            anchoPulsoMs = 0.0;
            cicloTrabajoPct = 0.0;
            return;
        }

        // Base de pulso en ms ajustada por carga (TPS) y temperatura (enriquecimiento en frío)
        double factor_frio = (temp_eot < 60.0) ? (1.0 + ((60.0 - temp_eot) / 60.0) * 0.45) : 1.0;
        double factor_carga = 1.0 + (tps_pct / 100.0) * 1.45;
        double compensacion_presion = (presion_kpa > 50.0) ? (294.0 / presion_kpa) : 1.4;
        compensacion_presion = std::clamp(compensacion_presion, 0.85, 1.50);

        anchoPulsoMs = 2.15 * factor_frio * factor_carga * compensacion_presion;
        anchoPulsoMs = std::clamp(anchoPulsoMs, 1.20, 9.50);

        // En motor 4T, hay un ciclo de inyección cada 2 vueltas del cigüeñal -> periodo_ms = 120000.0 / rpm
        const double periodo_ms = 120000.0 / rpm;
        cicloTrabajoPct = std::clamp((anchoPulsoMs / periodo_ms) * 100.0, 0.0, 85.0);
    }

    double getResistenciaOhm() const { return resistenciaOhm; }
    double getAnchoPulsoMs() const { return anchoPulsoMs; }
    double getCicloTrabajoPct() const { return cicloTrabajoPct; }
    bool isCorteSeguridad() const { return corteSeguridad; }
};

class ValvulaIACV {
private:
    double resistenciaBobinaOhm; // Estándar manual: 110 - 150 Ohm a 25 °C
    int pasosPosicion;            // 0 a 120 pasos

public:
    ValvulaIACV() : resistenciaBobinaOhm(130.0), pasosPosicion(65) {}

    void actualizar(double temp_eot, double tps_pct, bool falla_iacv_29_1) {
        if (falla_iacv_29_1) {
            resistenciaBobinaOhm = RESISTENCIA_CIRCUITO_ABIERTO;
            // Posición congelada si el bobinado está abierto
            return;
        }

        resistenciaBobinaOhm = 130.0;

        if (tps_pct > 5.0) {
            pasosPosicion = 10; // Mariposa abierta: se reduce bypass de ralentí
            return;
        }

        // Más pasos cuando el motor está frío para sostener el ralentí acelerado
        const double factor_frio = std::clamp((85.0 - temp_eot) / 65.0, 0.0, 1.0);
        pasosPosicion = static_cast<int>(std::round(35.0 + factor_frio * 55.0));
    }

    double getResistenciaOhm() const { return resistenciaBobinaOhm; }
    int getPasos() const { return pasosPosicion; }
};

#endif