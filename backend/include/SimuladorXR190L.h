#ifndef SIMULADOR_XR190L_H
#define SIMULADOR_XR190L_H

#include <memory>
#include <string>
#include <vector>
#include <random>
#include "SensoresPGMFI.h"
#include "Actuadores.h"

enum class PresetConduccion {
    MANUAL,
    FRIO_ARRANQUE,
    CRUCERO_60,
    CARRETERA_110
};

struct ResultadoMedicion {
    std::string componente;
    std::string modo;
    double valorMedido = 0.0;
    std::string unidad;
    bool sobrecargaOL = false;
    bool continuidadAcustica = false;
    std::string terminalesPrueba;
};

class SimuladorXR190L {
private:
    EstadoFisicoMotor estado;
    PresetConduccion presetActual;

    std::vector<std::unique_ptr<Sensor>> sensores;
    InyectorCombustible inyector;
    ValvulaIACV iacv;

    // Variables hidráulicas, térmicas y eléctricas del sistema
    double presionCombustibleKPa;
    double tiempoCebadoRestante;
    double tiempoArranqueRestante;
    double tiempoSimuladoSeg;
    int marchaEngranada;
    double velocidadKmh;

    // Diagnóstico DTC y MIL
    int fallaActivaId;
    std::string codigoDTC;
    bool milActivo;
    std::string patronDestellosMIL;

    // Modo Reto (falla oculta)
    bool modoRetoActivo;
    int fallaOcultaId;
    std::mt19937 rng;

    Sensor* buscarSensor(const std::string& nombre);
    const Sensor* buscarSensor(const std::string& nombre) const;

    void aplicarPresetInterno(PresetConduccion preset);
    void actualizarDinamicaMotor(double dt_seg);
    void evaluarDiagnosticoYMil();
    static std::string presetToString(PresetConduccion preset);
    static PresetConduccion stringToPreset(const std::string& texto);
    static std::string escaparJson(const std::string& texto);

public:
    SimuladorXR190L();

    void cicloReloj(double dt_seg = 0.1);
    void setLlave(bool encendida);
    void activarArranque();
    void seleccionarPreset(PresetConduccion preset);
    void setAceleradorManual(double porcentaje);
    void inyectarFalla(int idFalla);

    void iniciarModoReto();
    void cancelarModoReto();
    std::string evaluarDiagnosticoReto(int idFallaPropuesta);

    ResultadoMedicion medirConMultimetro(const std::string& componente, const std::string& modo) const;
    std::string exportarEstadoJSON() const;
    std::string exportarEstadoJSON(const std::string& extraJson) const;
};

#endif