// ============================================================================
// Sonido.hpp
// Efectos de sonido generados por codigo (ondas senoidales), sin archivos externos.
// ============================================================================
#pragma once
#include "raylib.h"
#include <vector>
#include <cmath>
#include <utility>

class GestorSonido {
private:
    Sound sonidoMover, sonidoError, sonidoPista, sonidoVictoria, sonidoDerrota;
    bool cargado = false;

    // Crea un Sound a partir de una lista de notas (frecuencia Hz, duracion s).
    static Sound generar(const std::vector<std::pair<float, float>>& notas, float volumen) {
        const int frecuenciaMuestreo = 22050;
        int total = 0;
        for (const auto& n : notas) total += (int)(n.second * frecuenciaMuestreo);

        short* datos = (short*)RL_MALLOC(total * sizeof(short));
        int indice = 0;
        for (const auto& n : notas) {
            int muestras = (int)(n.second * frecuenciaMuestreo);
            for (int i = 0; i < muestras; i++) {
                float t = (float)i / frecuenciaMuestreo;
                float envolvente = 1.0f - (float)i / muestras;          // decae hasta 0
                float valor = std::sin(2.0f * 3.14159265f * n.first * t) * envolvente * volumen;
                datos[indice++] = (short)(valor * 32000);
            }
        }
        Wave onda;
        onda.frameCount = total;
        onda.sampleRate = frecuenciaMuestreo;
        onda.sampleSize = 16;
        onda.channels = 1;
        onda.data = datos;
        Sound s = LoadSoundFromWave(onda);
        UnloadWave(onda);       // libera 'datos'
        return s;
    }

public:
    // Debe llamarse despues de InitAudioDevice().
    void cargar() {
        if (!IsAudioDeviceReady()) return;     // sin audio el juego sigue funcionando
        sonidoMover    = generar({{660, 0.06f}}, 0.5f);
        sonidoError    = generar({{180, 0.12f}}, 0.5f);
        sonidoPista    = generar({{880, 0.07f}, {1175, 0.09f}}, 0.4f);
        sonidoVictoria = generar({{523, 0.12f}, {659, 0.12f}, {784, 0.12f}, {1046, 0.3f}}, 0.5f);
        sonidoDerrota  = generar({{392, 0.2f}, {330, 0.2f}, {262, 0.4f}}, 0.5f);
        cargado = true;
    }

    void descargar() {
        if (!cargado) return;
        UnloadSound(sonidoMover);   UnloadSound(sonidoError);
        UnloadSound(sonidoPista);   UnloadSound(sonidoVictoria);
        UnloadSound(sonidoDerrota);
        cargado = false;
    }

    ~GestorSonido() { descargar(); }

    void mover()    { if (cargado) PlaySound(sonidoMover); }
    void error()    { if (cargado) PlaySound(sonidoError); }
    void pista()    { if (cargado) PlaySound(sonidoPista); }
    void victoria() { if (cargado) PlaySound(sonidoVictoria); }
    void derrota()  { if (cargado) PlaySound(sonidoDerrota); }
};
