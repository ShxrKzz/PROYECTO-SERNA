// ============================================================================
// main.cpp - Proyecto Final: 8-Puzzle con A*   (Estructuras de Datos II)
// Compilar con raylib (ver LEEME.txt).
// ============================================================================
#include "raylib.h"
#include "Pantallas.hpp"
#include <memory>
#include <cstdlib>
#include <ctime>

// Fabrica de pantallas segun el destino solicitado.
static std::unique_ptr<Pantalla> crearPantalla(Destino destino, Contexto& ctx) {
    switch (destino) {
        case Destino::ALIAS:        return std::unique_ptr<Pantalla>(new PantallaAlias());
        case Destino::MANUAL:       return std::unique_ptr<Pantalla>(new PantallaManual(ctx));
        case Destino::INTELIGENTE:  return std::unique_ptr<Pantalla>(new PantallaInteligente());
        case Destino::PUNTUACIONES: ctx.puntuaciones.cargar();
                                    return std::unique_ptr<Pantalla>(new PantallaPuntuaciones());
        default:                    return std::unique_ptr<Pantalla>(new PantallaMenu());
    }
}

int main() {
    std::srand((unsigned)std::time(nullptr));

    InitWindow(ANCHO_VENTANA, ALTO_VENTANA, "8-Puzzle con A* - Estructuras de Datos II");
    SetExitKey(KEY_NULL);          // ESC regresa al menu, no cierra la ventana
    SetTargetFPS(60);
    InitAudioDevice();

    {   // El contexto vive en este bloque para liberar el sonido antes de cerrar el audio.
        Contexto ctx;
        ctx.sonido.cargar();
        std::unique_ptr<Pantalla> actual = crearPantalla(Destino::ALIAS, ctx);

        while (!WindowShouldClose()) {
            BeginDrawing();
            ClearBackground(Ui::FONDO);
            actual->ejecutar(ctx, GetFrameTime());
            EndDrawing();

            if (ctx.pendiente != Destino::NINGUNO) {
                Destino destino = ctx.pendiente;
                ctx.pendiente = Destino::NINGUNO;
                if (destino == Destino::SALIR) break;
                actual = crearPantalla(destino, ctx);
            }
        }
    }

    CloseAudioDevice();
    CloseWindow();
    return 0;
}
