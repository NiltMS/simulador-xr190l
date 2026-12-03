#ifndef SENSOR_H
#define SENSOR_H

#include <string>

struct EstadoFisicoMotor {
    double rpm = 0.0;
    double temperatura_aceite = 25.0;      // °C (Sensor EOT, motor enfriado por aire)
    double temperatura_aire = 22.0;        // °C (Sensor IAT)
    double apertura_acelerador_pct = 0.0;  // 0.0% a 100.0% (Sensor TP)
    double presion_admision_kpa = 101.3;   // kPa (Sensor MAP)
    double tension_bateria = 12.8;         // V (Batería YTX7L-BS / sistema de carga)
    int marcha = 0;                        // 0 = Neutro, 1..5 = Marchas
    double velocidad_kmh = 0.0;
    bool llave_on = false;
    bool arranque_activo = false;
    bool motor_encendido = false;
    bool cebado_bomba_activo = false;
};

class Sensor {
protected:
    std::string nombre;
    std::string pinECM;
    std::string colorCable;
    double voltajeAlimentacion;
    double voltajeSalida;
    double resistenciaInterna; // En Ohmios (1e9 indica circuito abierto / OL)
    bool fallaActiva;
    int idFallaActual;

public:
    Sensor(std::string nom, std::string pin, std::string color, double vcc)
        : nombre(std::move(nom)),
          pinECM(std::move(pin)),
          colorCable(std::move(color)),
          voltajeAlimentacion(vcc),
          voltajeSalida(0.0),
          resistenciaInterna(0.0),
          fallaActiva(false),
          idFallaActual(0) {}

    virtual ~Sensor() = default;

    virtual void actualizar(const EstadoFisicoMotor& estado, double dt_seg) = 0;
    virtual double medirResistencia() const = 0;

    virtual double getVoltajeSalida() const { return voltajeSalida; }
    std::string getNombre() const { return nombre; }
    std::string getPinECM() const { return pinECM; }
    std::string getColorCable() const { return colorCable; }

    void inyectarFalla(int idFalla) {
        idFallaActual = idFalla;
        fallaActiva = (idFalla != 0);
    }

    int getIdFalla() const { return idFallaActual; }
};

#endif