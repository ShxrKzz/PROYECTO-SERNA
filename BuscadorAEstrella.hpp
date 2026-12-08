// ============================================================================
// BuscadorAEstrella.hpp
// Algoritmo A* sobre el arbol de estados del 8-puzzle.
//   f(n) = g(n) + h(n)
// Usa: ColaPrioridad (lista abierta), tabla hash (mejor g conocido),
//      vector (arbol de busqueda con enlace al padre) y Pila (reconstruir ruta).
// ============================================================================
#pragma once
#include "Estado.hpp"
#include "Heuristica.hpp"
#include "Estructuras.hpp"
#include <unordered_map>
#include <vector>

// Nodo del arbol de busqueda.
struct NodoBusqueda {
    Estado estado;
    int g;        // costo real: movimientos desde el inicio
    int h;        // heuristica
    int padre;    // indice del padre en el arbol (-1 = raiz)
};

// Elemento de la cola de prioridad: gana el menor f; en empate, el menor h.
struct ElementoCola {
    int f, h, indice;
    bool operator<(const ElementoCola& otro) const {
        if (f != otro.f) return f < otro.f;
        return h < otro.h;
    }
};

// Resultado de una busqueda.
struct ResultadoBusqueda {
    bool metaAlcanzada = false;       // true si la traza termina en la meta
    std::vector<Estado> traza;        // estados desde el inicio hasta el nodo elegido
    int nodosExpandidos = 0;
    int nodosGenerados = 0;
};

class BuscadorAEstrella {
private:
    const Heuristica& heuristica;

    // Reconstruye la ruta raiz -> nodo usando una pila (se recorre hacia el padre).
    std::vector<Estado> reconstruirRuta(const std::vector<NodoBusqueda>& arbol, int indice) const {
        Pila<Estado> pila;
        for (int i = indice; i != -1; i = arbol[i].padre) pila.apilar(arbol[i].estado);
        std::vector<Estado> ruta;
        Estado e;
        while (pila.desapilar(e)) ruta.push_back(e);
        return ruta;
    }

public:
    explicit BuscadorAEstrella(const Heuristica& h) : heuristica(h) {}

    // Busca la solucion desde 'inicio' hacia la meta de la heuristica.
    // limiteExpansiones = 0 -> busqueda completa (solucion optima).
    // limiteExpansiones > 0 -> el arbol se controla: si se agota el limite, la ruta
    //   regresada llega al nodo alcanzable con menor f (el "mas cercano a la meta").
    ResultadoBusqueda buscar(const Estado& inicio, int limiteExpansiones = 0) const {
        ResultadoBusqueda resultado;
        const Estado& meta = heuristica.obtenerMeta();

        // Si no hay forma matematica de llegar, no se busca.
        if (!inicio.esAlcanzableDesde(meta)) return resultado;

        std::vector<NodoBusqueda> arbol;
        ColaPrioridad<ElementoCola> abierta;
        std::unordered_map<uint64_t, int> mejorG;   // estado -> menor g encontrado

        int hInicial = heuristica.calcular(inicio);
        arbol.push_back({inicio, 0, hInicial, -1});
        abierta.insertar({hInicial, hInicial, 0});
        mejorG[inicio.codificar()] = 0;
        resultado.nodosGenerados = 1;

        ElementoCola actual;
        while (abierta.extraerMinimo(actual)) {
            const NodoBusqueda nodo = arbol[actual.indice];

            // Entrada obsoleta: ya se encontro un camino mas corto a este estado.
            if (nodo.g > mejorG[nodo.estado.codificar()]) continue;

            // Se llego a la meta.
            if (nodo.estado == meta) {
                resultado.metaAlcanzada = true;
                resultado.traza = reconstruirRuta(arbol, actual.indice);
                return resultado;
            }

            // Limite de arbol alcanzado: se devuelve el mejor nodo conocido.
            if (limiteExpansiones > 0 && resultado.nodosExpandidos >= limiteExpansiones) {
                resultado.traza = reconstruirRuta(arbol, actual.indice);
                return resultado;
            }

            resultado.nodosExpandidos++;

            // Expansion: un sucesor por cada movimiento legal del vacio.
            for (int posFicha : nodo.estado.vecinosDelVacio()) {
                Estado sucesor = nodo.estado;
                sucesor.moverFicha(posFicha);

                int g = nodo.g + 1;
                uint64_t clave = sucesor.codificar();
                auto it = mejorG.find(clave);
                if (it != mejorG.end() && it->second <= g) continue;

                mejorG[clave] = g;
                int h = heuristica.calcular(sucesor);
                arbol.push_back({sucesor, g, h, actual.indice});
                abierta.insertar({g + h, h, (int)arbol.size() - 1});
                resultado.nodosGenerados++;
            }
        }
        return resultado;   // Lista abierta vacia: no hay solucion.
    }

    // Celda (0..8) de la ficha que conviene mover primero, o -1 si no hay jugada.
    // Tras el primer paso el vacio queda donde estaba la ficha movida.
    static int celdaSugerida(const ResultadoBusqueda& r) {
        if (r.traza.size() < 2) return -1;
        return r.traza[1].posicionVacio();
    }
};
