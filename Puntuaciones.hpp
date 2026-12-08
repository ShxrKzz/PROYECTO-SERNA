// ============================================================================
// Puntuaciones.hpp
// Manejo de archivo de texto con las puntuaciones: alias;puntos;fecha
// Un mismo jugador acumula puntos. El reporte sale ordenado de mayor a menor.
// ============================================================================
#pragma once
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <ctime>

struct RegistroPuntuacion {
    std::string alias;
    int puntos;
    std::string fecha;   // fecha de la ultima actualizacion (AAAA-MM-DD)
};

class GestorPuntuaciones {
private:
    std::string rutaArchivo;
    std::vector<RegistroPuntuacion> registros;

    int buscarIndice(const std::string& alias) const {
        for (size_t i = 0; i < registros.size(); i++)
            if (registros[i].alias == alias) return (int)i;
        return -1;
    }

public:
    explicit GestorPuntuaciones(const std::string& ruta) : rutaArchivo(ruta) {}

    static std::string fechaActual() {
        std::time_t ahora = std::time(nullptr);
        std::tm* t = std::localtime(&ahora);
        char buffer[16];
        std::strftime(buffer, sizeof(buffer), "%Y-%m-%d", t);
        return std::string(buffer);
    }

    // Lee el archivo (si no existe, empieza vacio). Ignora lineas mal formadas.
    void cargar() {
        registros.clear();
        std::ifstream archivo(rutaArchivo);
        std::string linea;
        while (std::getline(archivo, linea)) {
            std::stringstream ss(linea);
            std::string alias, puntosTxt, fecha;
            if (!std::getline(ss, alias, ';')) continue;
            if (!std::getline(ss, puntosTxt, ';')) continue;
            std::getline(ss, fecha, ';');
            try {
                registros.push_back({alias, std::stoi(puntosTxt), fecha});
            } catch (...) { /* linea danada: se omite */ }
        }
    }

    // Escribe todos los registros. false si no se pudo abrir el archivo.
    bool guardar() const {
        std::ofstream archivo(rutaArchivo, std::ios::trunc);
        if (!archivo.is_open()) return false;
        for (const RegistroPuntuacion& r : registros)
            archivo << r.alias << ';' << r.puntos << ';' << r.fecha << '\n';
        return true;
    }

    // Suma puntos al jugador (lo crea si no existe) y guarda el archivo.
    void sumarPuntos(const std::string& alias, int puntos) {
        int i = buscarIndice(alias);
        if (i < 0) registros.push_back({alias, puntos, fechaActual()});
        else {
            registros[i].puntos += puntos;
            registros[i].fecha = fechaActual();
        }
        guardar();
    }

    int puntosDe(const std::string& alias) const {
        int i = buscarIndice(alias);
        return i < 0 ? 0 : registros[i].puntos;
    }

    // Copia ordenada de mayor a menor puntuacion (ordenamiento por insercion).
    std::vector<RegistroPuntuacion> reporteOrdenado() const {
        std::vector<RegistroPuntuacion> copia = registros;
        for (size_t i = 1; i < copia.size(); i++) {
            RegistroPuntuacion clave = copia[i];
            int j = (int)i - 1;
            while (j >= 0 && copia[j].puntos < clave.puntos) {
                copia[j + 1] = copia[j];
                j--;
            }
            copia[j + 1] = clave;
        }
        return copia;
    }
};
