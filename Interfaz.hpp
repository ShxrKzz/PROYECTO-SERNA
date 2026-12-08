// ============================================================================
// Interfaz.hpp
// Utilidades graficas: botones, texto y TableroVista (dibuja un Estado).
// NOTA: la fuente por defecto de raylib solo es segura con ASCII, por eso los
// textos en pantalla van sin acentos.
// ============================================================================
#pragma once
#include "raylib.h"
#include "Estado.hpp"
#include <algorithm>

namespace Ui {
    const Color FONDO       = {22, 26, 38, 255};
    const Color PANEL       = {34, 40, 58, 255};
    const Color TEXTO       = {235, 238, 245, 255};
    const Color TEXTO_SUAVE = {150, 158, 180, 255};
    const Color ACENTO      = {88, 140, 255, 255};
    const Color OK          = {70, 190, 120, 255};
    const Color PELIGRO     = {230, 90, 90, 255};
    const Color AMARILLO    = {250, 200, 60, 255};

    // Texto centrado horizontalmente alrededor de 'centroX'.
    inline void TextoCentrado(const char* texto, int centroX, int y, int tamanio, Color color) {
        DrawText(texto, centroX - MeasureText(texto, tamanio) / 2, y, tamanio, color);
    }

    // Boton inmediato: lo dibuja y regresa true en el frame en que se hace clic.
    inline bool Boton(Rectangle r, const char* texto, bool activo = true, Color base = ACENTO) {
        bool encima = activo && CheckCollisionPointRec(GetMousePosition(), r);
        Color c = base;
        if (!activo) c = {70, 74, 90, 255};
        else if (encima) c = {(unsigned char)std::min(255, base.r + 30),
                              (unsigned char)std::min(255, base.g + 30),
                              (unsigned char)std::min(255, base.b + 30), 255};
        DrawRectangleRounded(r, 0.25f, 8, c);
        int tam = 20;
        DrawText(texto, (int)(r.x + r.width / 2 - MeasureText(texto, tam) / 2),
                 (int)(r.y + r.height / 2 - tam / 2), tam, activo ? WHITE : TEXTO_SUAVE);
        return encima && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    }
}

// ---------------------------------------------------------------------------
// Dibuja un tablero 3x3 y convierte un punto del raton en una celda.
// ---------------------------------------------------------------------------
class TableroVista {
public:
    // Celda (0..8) bajo el punto dado, o -1 si esta fuera del tablero.
    static int celdaEnPunto(Vector2 p, Vector2 origen, int tam) {
        int col = (int)((p.x - origen.x) / tam);
        int fila = (int)((p.y - origen.y) / tam);
        if (p.x < origen.x || p.y < origen.y) return -1;
        if (col >= Estado::LADO || fila >= Estado::LADO) return -1;
        return fila * Estado::LADO + col;
    }

    // celdaResaltada: borde amarillo (pista). celdaSeleccionada: borde blanco (editor).
    static void dibujar(const Estado& estado, Vector2 origen, int tam,
                        int celdaResaltada = -1, int celdaSeleccionada = -1) {
        int lado = tam * Estado::LADO;
        DrawRectangleRounded({origen.x - 6, origen.y - 6, (float)lado + 12, (float)lado + 12},
                             0.04f, 8, {12, 14, 22, 255});
        int margen = std::max(2, tam / 24);
        int tamTexto = tam / 2;

        for (int pos = 0; pos < Estado::CELDAS; pos++) {
            int ficha = estado.obtener(pos);
            if (ficha == 0) continue;                         // el vacio no se dibuja
            float x = origen.x + Estado::columnaDe(pos) * tam;
            float y = origen.y + Estado::filaDe(pos) * tam;
            DrawRectangleRounded({x + margen, y + margen, (float)tam - 2 * margen, (float)tam - 2 * margen},
                                 0.12f, 8, {70, 110, 210, 255});
            const char* txt = TextFormat("%d", ficha);
            DrawText(txt, (int)(x + tam / 2 - MeasureText(txt, tamTexto) / 2),
                     (int)(y + tam / 2 - tamTexto / 2), tamTexto, WHITE);
        }
        BordeCelda(celdaResaltada, origen, tam, margen, Ui::AMARILLO);
        BordeCelda(celdaSeleccionada, origen, tam, margen, WHITE);
    }

private:
    static void BordeCelda(int celda, Vector2 origen, int tam, int margen, Color color) {
        if (celda < 0) return;
        float x = origen.x + Estado::columnaDe(celda) * tam;
        float y = origen.y + Estado::filaDe(celda) * tam;
        DrawRectangleLinesEx({x + margen, y + margen, (float)tam - 2 * margen, (float)tam - 2 * margen},
                             std::max(3, tam / 28), color);
    }
};
