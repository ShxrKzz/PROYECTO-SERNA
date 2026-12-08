// ============================================================================
// Niveles.hpp
// Nivel (abstracta) -> NivelClasico, NivelDesafio   (herencia + polimorfismo)
//
// NIVEL 1 "Clasico": meta 1-8 en orden, sin limite de tiempo, pistas ilimitadas.
// NIVEL 2 "Desafio": meta en espiral (como en la version con espiral del juego),
//                    tablero muy revuelto, 180 s de limite y solo 3 pistas.
// ============================================================================
#pragma once
#include "Estado.hpp"
#include <string>
#include <algorithm>

class Nivel {
public:
    virtual ~Nivel() {}
    virtual std::string nombre() const = 0;
    virtual std::string reglas() const = 0;
    virtual Estado meta() const = 0;
    virtual int movimientosDeMezcla() const = 0;
    virtual int limiteSegundos() const = 0;     // 0 = sin limite
    virtual int limitePistas() const = 0;       // -1 = ilimitadas
    // Puntos obtenidos al ganar. Cada nivel decide su formula.
    virtual int calcularPuntos(int movimientos, int segundos, int pistas) const = 0;
};

class NivelClasico : public Nivel {
public:
    std::string nombre() const override { return "Nivel 1: Clasico"; }
    std::string reglas() const override {
        return "Ordena 1-8 (vacio al final). Sin limite de tiempo, pistas ilimitadas.";
    }
    Estado meta() const override { return Estado(); }
    int movimientosDeMezcla() const override { return 25; }
    int limiteSegundos() const override { return 0; }
    int limitePistas() const override { return -1; }
    int calcularPuntos(int movimientos, int segundos, int pistas) const override {
        // Base 100, resta 1 por movimiento, 0.5 por segundo y 20 por pista.
        return std::max(10, 100 - movimientos - segundos / 2 - pistas * 20);
    }
};

class NivelDesafio : public Nivel {
public:
    std::string nombre() const override { return "Nivel 2: Desafio"; }
    std::string reglas() const override {
        return "Meta en espiral, 180 s de limite y maximo 3 pistas.";
    }
    Estado meta() const override {
        // 1 2 3 / 8 _ 4 / 7 6 5
        return Estado(std::array<int, Estado::CELDAS>{1, 2, 3, 8, 0, 4, 7, 6, 5});
    }
    int movimientosDeMezcla() const override { return 70; }
    int limiteSegundos() const override { return 180; }
    int limitePistas() const override { return 3; }
    int calcularPuntos(int movimientos, int segundos, int pistas) const override {
        // Base 250, premia el tiempo sobrante, resta movimientos y pistas (30 c/u).
        int restante = limiteSegundos() - segundos;
        return std::max(20, 250 - movimientos + restante / 2 - pistas * 30);
    }
};
