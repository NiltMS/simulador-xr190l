#include <iostream>
#include <string>
#include <sstream>
#include <mutex>
#include <chrono>
#include <thread>
#include <atomic>
#include "httplib.h"
#include "SimuladorXR190L.h"

namespace {
    // Extractor ligero de campos numéricos/booleanos/strings sin librerías externas
    bool extraerBool(const std::string& body, const std::string& clave, bool& outVal) {
        const std::string token = "\"" + clave + "\"";
        const auto pos = body.find(token);
        if (pos == std::string::npos) return false;
        const auto colon = body.find(':', pos + token.size());
        if (colon == std::string::npos) return false;
        const std::string rest = body.substr(colon + 1, 16);
        if (rest.find("true") != std::string::npos) { outVal = true; return true; }
        if (rest.find("false") != std::string::npos) { outVal = false; return true; }
        return false;
    }

    bool extraerDouble(const std::string& body, const std::string& clave, double& outVal) {
        const std::string token = "\"" + clave + "\"";
        const auto pos = body.find(token);
        if (pos == std::string::npos) return false;
        const auto colon = body.find(':', pos + token.size());
        if (colon == std::string::npos) return false;
        try {
            outVal = std::stod(body.substr(colon + 1));
            return true;
        } catch (...) {
            return false;
        }
    }

    bool extraerString(const std::string& body, const std::string& clave, std::string& outVal) {
        const std::string token = "\"" + clave + "\"";
        const auto pos = body.find(token);
        if (pos == std::string::npos) return false;
        const auto colon = body.find(':', pos + token.size());
        if (colon == std::string::npos) return false;
        const auto q1 = body.find('"', colon + 1);
        if (q1 == std::string::npos) return false;
        const auto q2 = body.find('"', q1 + 1);
        if (q2 == std::string::npos) return false;
        outVal = body.substr(q1 + 1, q2 - q1 - 1);
        return true;
    }

    PresetConduccion parsePreset(const std::string& p) {
        if (p == "FRIO_ARRANQUE" || p == "FRIO") return PresetConduccion::FRIO_ARRANQUE;
        if (p == "CRUCERO_60" || p == "60")       return PresetConduccion::CRUCERO_60;
        if (p == "CARRETERA_110" || p == "110")   return PresetConduccion::CARRETERA_110;
        return PresetConduccion::MANUAL;
    }
}

int main() {
    SimuladorXR190L simulador;
    std::mutex mtx;
    std::atomic<bool> ejecutando{true};

    // Hilo de simulación física a 10 Hz (cada 100 ms)
    std::thread hiloSimulacion([&]() {
        while (ejecutando.load()) {
            {
                std::lock_guard<std::mutex> lock(mtx);
                simulador.cicloReloj(0.1);
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    });

    httplib::Server svr;

    svr.set_default_headers({
        {"Access-Control-Allow-Origin", "*"},
        {"Access-Control-Allow-Methods", "GET, POST, OPTIONS"},
        {"Access-Control-Allow-Headers", "Content-Type"}
    });

    svr.Options(".*", [](const httplib::Request&, httplib::Response& res) {
        res.status = 204;
    });

    svr.Get("/api/estado", [&](const httplib::Request&, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(mtx);
        res.set_content(simulador.exportarEstadoJSON(), "application/json");
    });

    svr.Get("/api/medir", [&](const httplib::Request& req, httplib::Response& res) {
        const std::string comp = req.has_param("componente") ? req.get_param_value("componente") : "EOT";
        const std::string modo = req.has_param("modo") ? req.get_param_value("modo") : "VDC";

        ResultadoMedicion m;
        {
            std::lock_guard<std::mutex> lock(mtx);
            m = simulador.medirConMultimetro(comp, modo);
        }

        std::ostringstream oss;
        oss << "{"
            << "\"componente\":\"" << comp << "\","
            << "\"modo\":\"" << modo << "\","
            << "\"valor_medido\":" << m.valorMedido << ","
            << "\"unidad\":\"" << m.unidad << "\","
            << "\"sobrecarga_ol\":" << (m.sobrecargaOL ? "true" : "false") << ","
            << "\"continuidad_acustica\":" << (m.continuidadAcustica ? "true" : "false") << ","
            << "\"terminales_prueba\":\"" << m.terminalesPrueba << "\""
            << "}";
        res.set_content(oss.str(), "application/json");
    });

    svr.Post("/api/comando", [&](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(mtx);
        std::string extraJson;

        bool bVal = false;
        double dVal = 0.0;
        std::string sVal;

        if (req.has_param("llave")) {
            simulador.setLlave(req.get_param_value("llave") == "1" || req.get_param_value("llave") == "true");
        } else if (extraerBool(req.body, "llave", bVal)) {
            simulador.setLlave(bVal);
        }

        if (req.has_param("arranque") && (req.get_param_value("arranque") == "1" || req.get_param_value("arranque") == "true")) {
            simulador.activarArranque();
        } else if (extraerBool(req.body, "arranque", bVal) && bVal) {
            simulador.activarArranque();
        }

        if (req.has_param("preset")) {
            simulador.seleccionarPreset(parsePreset(req.get_param_value("preset")));
        } else if (extraerString(req.body, "preset", sVal)) {
            simulador.seleccionarPreset(parsePreset(sVal));
        }

        if (req.has_param("tps")) {
            simulador.setAceleradorManual(std::stod(req.get_param_value("tps")));
        } else if (extraerDouble(req.body, "acelerador_manual", dVal)) {
            simulador.setAceleradorManual(dVal);
        }

        if (req.has_param("falla_id")) {
            simulador.inyectarFalla(std::stoi(req.get_param_value("falla_id")));
        } else if (extraerDouble(req.body, "falla_id", dVal)) {
            simulador.inyectarFalla(static_cast<int>(dVal));
        }

        if (extraerBool(req.body, "modo_reto", bVal)) {
            if (bVal) simulador.iniciarModoReto();
            else simulador.cancelarModoReto();
        }

        if (extraerDouble(req.body, "diagnostico_propuesto", dVal)) {
            extraJson = simulador.evaluarDiagnosticoReto(static_cast<int>(dVal));
        }

        simulador.cicloReloj(0.05);
        res.set_content(simulador.exportarEstadoJSON(extraJson), "application/json");
    });

    std::cout << "[Fase 2] Simulador Honda XR190L (POO + 3 Estados + 10 Fallas) en http://localhost:8080\n";
    svr.listen("0.0.0.0", 8080);

    ejecutando.store(false);
    if (hiloSimulacion.joinable()) {
        hiloSimulacion.join();
    }
    return 0;
}