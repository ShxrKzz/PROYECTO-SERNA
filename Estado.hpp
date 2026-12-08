// ============================================================================
// Estado.hpp
// Representa una configuracion del tablero del 8-puzzle (3x3).
// El valor 0 representa el espacio vacio.
// ============================================================================
#pragma once
#include <array>
#include <vector>
#include <cstdint>
#include <cstdlib>

class Estado {
public:
    static const int LADO = 3;
    static const int CELDAS = 9;

private:
    std::array<int, CELDAS> celdas;  // celdas[pos] = ficha (0 = vacio), pos = fila*3 + columna

public:
    // Crea el estado clasico: 1 2 3 / 4 5 6 / 7 8 _
    Estado() {
        for (int i = 0; i < CELDAS; i++) celdas[i] = (i + 1) % CELDAS;
    }

    explicit Estado(const std::array<int, CELDAS>& valores) : celdas(valores) {}

    static int filaDe(int pos) { return pos / LADO; }
    static int columnaDe(int pos) { return pos % LADO; }

    // Ficha contenida en la posicion indicada.
    int obtener(int pos) const { return celdas[pos]; }

    // Posicion actual del espacio vacio.
    int posicionVacio() const { return posicionDeFicha(0); }

    // Posicion de una ficha concreta (-1 si no existe).
    int posicionDeFicha(int ficha) const {
        for (int i = 0; i < CELDAS; i++)
            if (celdas[i] == ficha) return i;
        return -1;
    }

    // Una ficha se puede mover si esta arriba/abajo/izquierda/derecha del vacio.
    bool esAdyacenteAlVacio(int pos) const {
        if (pos < 0 || pos >= CELDAS) return false;
        int v = posicionVacio();
        int distancia = std::abs(filaDe(pos) - filaDe(v)) + std::abs(columnaDe(pos) - columnaDe(v));
        return distancia == 1;
    }

    // Mueve la ficha de la posicion 'pos' hacia el vacio. true si el movimiento fue legal.
    bool moverFicha(int pos) {
        if (!esAdyacenteAlVacio(pos)) return false;
        int v = posicionVacio();
        celdas[v] = celdas[pos];
        celdas[pos] = 0;
        return true;
    }

    // Intercambia dos celdas (se usa en el editor del modo inteligente).
    void intercambiar(int a, int b) {
        int temporal = celdas[a];
        celdas[a] = celdas[b];
        celdas[b] = temporal;
    }

    // Posiciones vecinas del vacio (movimientos legales).
    std::vector<int> vecinosDelVacio() const {
        std::vector<int> vecinos;
        int v = posicionVacio();
        int f = filaDe(v), c = columnaDe(v);
        if (f > 0) vecinos.push_back(v - LADO);
        if (f < LADO - 1) vecinos.push_back(v + LADO);
        if (c > 0) vecinos.push_back(v - 1);
        if (c < LADO - 1) vecinos.push_back(v + 1);
        return vecinos;
    }

    // Numero de inversiones (sin contar el vacio). Sirve para saber si hay solucion.
    int contarInversiones() const {
        int inv = 0;
        for (int i = 0; i < CELDAS; i++) {
            if (celdas[i] == 0) continue;
            for (int j = i + 1; j < CELDAS; j++)
                if (celdas[j] != 0 && celdas[i] > celdas[j]) inv++;
        }
        return inv;
    }

    // En un tablero de ancho impar, dos estados son alcanzables entre si
    // si y solo si tienen la misma paridad de inversiones.
    bool esAlcanzableDesde(const Estado& otro) const {
        return (contarInversiones() % 2) == (otro.contarInversiones() % 2);
    }

    // Codifica el estado en 64 bits (4 bits por celda) para usarlo como llave hash.
    uint64_t codificar() const {
        uint64_t codigo = 0;
        for (int i = 0; i < CELDAS; i++) codigo = (codigo << 4) | (uint64_t)celdas[i];
        return codigo;
    }

    bool operator==(const Estado& otro) const { return celdas == otro.celdas; }
    bool operator!=(const Estado& otro) const { return !(*this == otro); }

    // Genera un estado aleatorio SIEMPRE resoluble: aplica 'pasos' movimientos
    // legales al azar (sin deshacer el anterior) a partir de este estado.
    Estado mezclar(int pasos) const {
        Estado resultado = *this;
        do {
            resultado = *this;
            int anterior = -1;
            for (int i = 0; i < pasos; i++) {
                std::vector<int> opciones = resultado.vecinosDelVacio();
                std::vector<int> validas;
                for (int o : opciones)
                    if (o != anterior) validas.push_back(o);
                int elegida = validas[std::rand() % validas.size()];
                anterior = resultado.posicionVacio();
                resultado.moverFicha(elegida);
            }
        } while (resultado == *this);
        return resultado;
    }
};
