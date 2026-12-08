// ============================================================================
// Heuristica.hpp
// Jerarquia de heuristicas para A* (herencia + polimorfismo).
//   Heuristica (abstracta)
//     |-- HeuristicaManhattan   <- la que pide el proyecto
// ============================================================================
#pragma once
#include "Estado.hpp"
#include <cstdlib>

class Heuristica {
protected:
    Estado metaEstado;
    int posicionMeta[Estado::CELDAS];   // posicionMeta[ficha] = celda donde debe quedar

public:
    explicit Heuristica(const Estado& meta) : metaEstado(meta) {
        for (int i = 0; i < Estado::CELDAS; i++) posicionMeta[meta.obtener(i)] = i;
    }
    virtual ~Heuristica() {}

    // Estimacion h(n) del costo restante desde 'estado' hasta la meta.
    virtual int calcular(const Estado& estado) const = 0;
    virtual const char* nombre() const = 0;

    const Estado& obtenerMeta() const { return metaEstado; }
};

// h(n) = suma de |dfila| + |dcolumna| de cada ficha (sin contar el vacio).
class HeuristicaManhattan : public Heuristica {
public:
    explicit HeuristicaManhattan(const Estado& meta) : Heuristica(meta) {}

    int calcular(const Estado& estado) const override {
        int total = 0;
        for (int pos = 0; pos < Estado::CELDAS; pos++) {
            int ficha = estado.obtener(pos);
            if (ficha == 0) continue;
            int destino = posicionMeta[ficha];
            total += std::abs(Estado::filaDe(pos) - Estado::filaDe(destino))
                   + std::abs(Estado::columnaDe(pos) - Estado::columnaDe(destino));
        }
        return total;
    }
    const char* nombre() const override { return "Distancia Manhattan"; }
};
