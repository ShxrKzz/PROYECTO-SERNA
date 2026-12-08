// ============================================================================
// Estructuras.hpp
// Estructuras de datos propias del proyecto (implementadas desde cero):
//   - Pila<T>            : pila con lista enlazada simple (historial / reconstruccion de rutas)
//   - ColaPrioridad<T>   : monticulo binario minimo (lista abierta de A*)
// ============================================================================
#pragma once
#include <vector>
#include <utility>

// ---------------------------------------------------------------------------
// Pila (LIFO) implementada con nodos enlazados.
// ---------------------------------------------------------------------------
template <typename T>
class Pila {
private:
    struct Nodo {
        T dato;
        Nodo* siguiente;
    };
    Nodo* cima;      // Nodo superior de la pila
    int tamanio;     // Numero de elementos almacenados

public:
    Pila() : cima(nullptr), tamanio(0) {}
    ~Pila() { vaciar(); }
    Pila(const Pila&) = delete;             // Evita copias que dupliquen punteros
    Pila& operator=(const Pila&) = delete;

    // Agrega un elemento en la cima.
    void apilar(const T& dato) {
        cima = new Nodo{dato, cima};
        tamanio++;
    }

    // Quita el elemento de la cima y lo regresa en 'salida'. false si esta vacia.
    bool desapilar(T& salida) {
        if (cima == nullptr) return false;
        Nodo* temporal = cima;
        salida = temporal->dato;
        cima = temporal->siguiente;
        delete temporal;
        tamanio--;
        return true;
    }

    bool estaVacia() const { return cima == nullptr; }
    int obtenerTamanio() const { return tamanio; }

    // Libera todos los nodos.
    void vaciar() {
        while (cima != nullptr) {
            Nodo* temporal = cima;
            cima = cima->siguiente;
            delete temporal;
        }
        tamanio = 0;
    }
};

// ---------------------------------------------------------------------------
// Cola de prioridad (monticulo minimo). T debe definir operator<.
// El elemento "menor" sale primero.
// ---------------------------------------------------------------------------
template <typename T>
class ColaPrioridad {
private:
    std::vector<T> monticulo;

    // Sube el elemento i hasta restablecer la propiedad del monticulo.
    void subir(int i) {
        while (i > 0) {
            int padre = (i - 1) / 2;
            if (monticulo[i] < monticulo[padre]) {
                std::swap(monticulo[i], monticulo[padre]);
                i = padre;
            } else break;
        }
    }

    // Baja el elemento i hasta restablecer la propiedad del monticulo.
    void bajar(int i) {
        int n = (int)monticulo.size();
        while (true) {
            int izq = 2 * i + 1, der = izq + 1, menor = i;
            if (izq < n && monticulo[izq] < monticulo[menor]) menor = izq;
            if (der < n && monticulo[der] < monticulo[menor]) menor = der;
            if (menor == i) break;
            std::swap(monticulo[i], monticulo[menor]);
            i = menor;
        }
    }

public:
    // Inserta un elemento. Complejidad O(log n).
    void insertar(const T& elemento) {
        monticulo.push_back(elemento);
        subir((int)monticulo.size() - 1);
    }

    // Extrae el menor elemento. false si esta vacia. Complejidad O(log n).
    bool extraerMinimo(T& salida) {
        if (monticulo.empty()) return false;
        salida = monticulo[0];
        monticulo[0] = monticulo.back();
        monticulo.pop_back();
        if (!monticulo.empty()) bajar(0);
        return true;
    }

    bool estaVacia() const { return monticulo.empty(); }
    int obtenerTamanio() const { return (int)monticulo.size(); }
};
