#ifndef SENSORES_PGMFI_H
#define SENSORES_PGMFI_H

#include "Sensor.h"
#include <algorithm>
#include <cmath>

constexpr double RESISTENCIA_CIRCUITO_ABIERTO = 1e9;

// Sensor EOT (Aceite - Conector 2P: Y/Bu Pin A-24, G/W Pin A-4)
// Estándar manual: 2.5 - 2.8 kOhm a 20 °C
class SensorEOT : public Sensor {
public:
    SensorEOT() : Sensor("EOT", "A-24", "Y/Bu", 5.0) {}

    void actualizar(const EstadoFisicoMotor& estado, double /*dt_seg*/) override {
        if (!estado.llave_on) {
            voltajeSalida = 0.0;
            resistenciaInterna = 2700.0;
            return;
        }

        // Falla 2: Circuito abierto o conector suelto -> DTC 7-2 (señal ~5.0 V, resistencia OL)
        if (fallaActiva && idFallaActual == 2) {
            resistenciaInterna = RESISTENCIA_CIRCUITO_ABIERTO;
            voltajeSalida = 5.00;
            return;
        }

        // Curva NTC calibrada para dar ~2.65 kOhm a 20 °C y ~0.23 kOhm a 100 °C
        const double temp_k = estado.temperatura_aceite + 273.15;
        const double r_20c = 2650.0;
        const double t_20c_k = 20.0 + 273.15;
        const double beta = 3420.0;

        resistenciaInterna = r_20c * std::exp(beta * ((1.0 / temp_k) - (1.0 / t_20c_k)));

        // Divisor de tensión con pull-up de 2.2 kOhm a 5.0 V
        const double r_pullup = 2200.0;
        voltajeSalida = estado.tension_bateria >= 5.0
            ? voltajeAlimentacion * (resistenciaInterna / (resistenciaInterna + r_pullup))
            : 0.0;
    }

    double medirResistencia() const override {
        return resistenciaInterna;
    }
};

// Sensor TP (Mariposa - Conector 5P: Y Pin A-5, alimentado Y/R 5V Pin A-6, masa G/W Pin A-4)
class SensorTPS : public Sensor {
public:
    SensorTPS() : Sensor("TPS", "A-5", "Y", 5.0) {}

    void actualizar(const EstadoFisicoMotor& estado, double /*dt_seg*/) override {
        resistenciaInterna = 3200.0; // Resistencia nominal de pista de referencia

        if (!estado.llave_on) {
            voltajeSalida = 0.0;
            return;
        }

        const double pct = std::clamp(estado.apertura_acelerador_pct, 0.0, 100.0);

        // Falla 4: Desgaste/hueco en pista entre 30% y 42% -> caída a 0.0 V (DTC 8-1 intermitente)
        if (fallaActiva && idFallaActual == 4 && (pct >= 30.0 && pct <= 42.0)) {
            voltajeSalida = 0.00;
            resistenciaInterna = RESISTENCIA_CIRCUITO_ABIERTO;
            return;
        }

        // Rango típico: ~0.50 V cerrado (0%) hasta ~4.50 V abierto (100%)
        voltajeSalida = 0.50 + (pct / 100.0) * 4.00;
    }

    double medirResistencia() const override {
        return resistenciaInterna;
    }
};

// Sensor MAP (Presión admisión - Conector 5P: Lg/Y Pin A-27, VCC Y/R 5V, SG G/W)
// Manual: con contacto ON y motor parado debe estar entre 3.80 - 5.25 V (presión atmosférica)
class SensorMAP : public Sensor {
public:
    SensorMAP() : Sensor("MAP", "A-27", "Lg/Y", 5.0) {}

    void actualizar(const EstadoFisicoMotor& estado, double /*dt_seg*/) override {
        resistenciaInterna = 4500.0;

        if (!estado.llave_on) {
            voltajeSalida = 0.0;
            return;
        }

        // Falla 7: Fuga de vacío / falla MAP -> presión alta en admisión (~95 kPa) y señal elevada
        if (fallaActiva && idFallaActual == 7) {
            voltajeSalida = 4.85; // Dispara DTC 1-2 por alta tensión / fuga
            return;
        }

        const double kpa = std::clamp(estado.presion_admision_kpa, 20.0, 105.0);
        // Mapeo lineal de 20 kPa (~0.9 V) a 101.3 kPa (~4.35 V)
        voltajeSalida = 0.90 + ((kpa - 20.0) / (101.3 - 20.0)) * (4.35 - 0.90);
        voltajeSalida = std::clamp(voltajeSalida, 0.25, 4.95);
    }

    double medirResistencia() const override {
        return resistenciaInterna;
    }
};

// Sensor IAT (Temperatura aire admisión - Conector 5P: Gr/Bu Pin A-14, SG G/W)
class SensorIAT : public Sensor {
public:
    SensorIAT() : Sensor("IAT", "A-14", "Gr/Bu", 5.0) {}

    void actualizar(const EstadoFisicoMotor& estado, double /*dt_seg*/) override {
        const double temp_k = estado.temperatura_aire + 273.15;
        const double r_20c = 2700.0;
        const double t_20c_k = 20.0 + 273.15;
        const double beta = 3380.0;

        resistenciaInterna = r_20c * std::exp(beta * ((1.0 / temp_k) - (1.0 / t_20c_k)));

        if (!estado.llave_on) {
            voltajeSalida = 0.0;
            return;
        }

        const double r_pullup = 2200.0;
        voltajeSalida = voltajeAlimentacion * (resistenciaInterna / (resistenciaInterna + r_pullup));
    }

    double medirResistencia() const override {
        return resistenciaInterna;
    }
};

// Sensor O2 (Sonda Lambda - Conector 2P: Bl/W Pin A-3)
class SensorO2 : public Sensor {
private:
    double faseSegundos;

public:
    SensorO2() : Sensor("O2", "A-3", "Bl/W", 0.0), faseSegundos(0.0) {}

    void actualizar(const EstadoFisicoMotor& estado, double dt_seg) override {
        faseSegundos += dt_seg;

        if (!estado.llave_on || !estado.motor_encendido) {
            voltajeSalida = 0.0;
            return;
        }

        // Falla 3: Sensor O2 degradado/congelado -> DTC 21-1
        if (fallaActiva && idFallaActual == 3) {
            voltajeSalida = 0.450;
            return;
        }

        // Falla 1: Filtro/bomba deficiente en alta carga -> mezcla pobre sostenida (< 0.12 V)
        if (fallaActiva && idFallaActual == 1 && estado.rpm > 4500.0) {
            voltajeSalida = 0.095;
            return;
        }

        // Falla 2: Sensor EOT abierto (simula -20 °C) -> sobreenriquecimiento continuo (~0.89 V)
        if (fallaActiva && idFallaActual == 2) {
            voltajeSalida = 0.890;
            return;
        }

        // Bucle abierto mientras el motor no alcance temperatura de operación (< 60 °C)
        if (estado.temperatura_aceite < 60.0) {
            voltajeSalida = 0.450;
            return;
        }

        // Plena apertura / alta exigencia -> enriquecimiento de potencia (~0.88 V)
        if (estado.apertura_acelerador_pct > 85.0) {
            voltajeSalida = 0.880;
            return;
        }

        // Bucle cerrado: oscilación típica de mezcla rica/pobre (0.12 V a 0.85 V)
        const double onda = 0.485 + 0.365 * std::sin(2.0 * 3.14159265 * 1.25 * faseSegundos);
        voltajeSalida = std::clamp(onda, 0.08, 0.92);
    }

    double medirResistencia() const override {
        return RESISTENCIA_CIRCUITO_ABIERTO;
    }
};

// Sensor CKP (Cigüeñal - Bu/Y Pin A-12, W/Y Pin A-23)
// Manual: pico de tensión mínimo 0.7 V; resistencia captador ~100 - 130 Ohm
class SensorCKP : public Sensor {
private:
    double picoVoltaje;

public:
    SensorCKP() : Sensor("CKP", "A-12", "Bu/Y", 0.0), picoVoltaje(0.0) {}

    void actualizar(const EstadoFisicoMotor& estado, double /*dt_seg*/) override {
        resistenciaInterna = 115.0; // Dentro de 100 - 130 Ohm

        if (!estado.llave_on || estado.rpm <= 1.0) {
            voltajeSalida = 0.0;
            picoVoltaje = 0.0;
            return;
        }

        // Falla 9: Pérdida de señal CKP en caliente (temperatura > 85 °C)
        if (fallaActiva && idFallaActual == 9 && estado.temperatura_aceite > 85.0) {
            picoVoltaje = 0.05;
            voltajeSalida = 0.0;
            resistenciaInterna = RESISTENCIA_CIRCUITO_ABIERTO;
            return;
        }

        // Escala realista desde >= 0.7 V en arranque hasta ~4.8 V en altas RPM
        picoVoltaje = std::clamp(0.75 + (estado.rpm / 8100.0) * 4.05, 0.75, 5.20);
        voltajeSalida = picoVoltaje;
    }

    double medirResistencia() const override {
        return resistenciaInterna;
    }

    double getPicoVoltaje() const { return picoVoltaje; }
};

// Sensor BAS (Ángulo del bastidor - Conector 3P: Y/R VCC, R/Bu Pin A-26, G/W SG)
class SensorBAS : public Sensor {
public:
    SensorBAS() : Sensor("BAS", "A-26", "R/Bu", 5.0) {}

    void actualizar(const EstadoFisicoMotor& estado, double /*dt_seg*/) override {
        resistenciaInterna = 3000.0;

        if (!estado.llave_on) {
            voltajeSalida = 0.0;
            return;
        }

        // Falla 10: Cortocircuito / disparo por inclinación -> DTC 54-1
        if (fallaActiva && idFallaActual == 10) {
            voltajeSalida = 0.20;
            return;
        }

        // Posición vertical normal (~3.70 - 4.40 V)
        voltajeSalida = 4.10;
    }

    double medirResistencia() const override {
        return resistenciaInterna;
    }
};

#endif