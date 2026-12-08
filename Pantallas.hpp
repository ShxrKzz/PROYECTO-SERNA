// ============================================================================
// Pantallas.hpp
// Pantalla (abstracta) -> PantallaAlias, PantallaMenu, PantallaManual,
//                         PantallaInteligente, PantallaPuntuaciones
// Cada pantalla implementa ejecutar() (polimorfismo): lee la entrada y dibuja.
// El Contexto guarda lo que se comparte entre pantallas.
// ============================================================================
#pragma once
#include "raylib.h"
#include "Estado.hpp"
#include "Heuristica.hpp"
#include "BuscadorAEstrella.hpp"
#include "Niveles.hpp"
#include "Puntuaciones.hpp"
#include "Sonido.hpp"
#include "Interfaz.hpp"
#include <memory>
#include <string>
#include <vector>

const int ANCHO_VENTANA = 960;
const int ALTO_VENTANA = 640;

enum class Destino { NINGUNO, ALIAS, MENU, MANUAL, INTELIGENTE, PUNTUACIONES, SALIR };

// Datos compartidos por todas las pantallas.
struct Contexto {
    GestorPuntuaciones puntuaciones;
    GestorSonido sonido;
    std::string alias;
    int nivelActual = 0;                          // indice en 'niveles'
    std::vector<std::unique_ptr<Nivel>> niveles;  // polimorfismo: Nivel* concretos
    Destino pendiente = Destino::NINGUNO;

    Contexto() : puntuaciones("puntuaciones.txt") {
        niveles.push_back(std::unique_ptr<Nivel>(new NivelClasico()));
        niveles.push_back(std::unique_ptr<Nivel>(new NivelDesafio()));
    }
    const Nivel& nivel() const { return *niveles[nivelActual]; }
};

// ---------------------------------------------------------------------------
class Pantalla {
public:
    virtual ~Pantalla() {}
    virtual void ejecutar(Contexto& ctx, float dt) = 0;
};

// ---------------------------------------------------------------------------
// Captura del alias del jugador.
// ---------------------------------------------------------------------------
class PantallaAlias : public Pantalla {
private:
    std::string texto;
    static const int MAX_LETRAS = 12;

public:
    void ejecutar(Contexto& ctx, float) override {
        // Sin ';' (separador del archivo) ni espacios.
        int tecla = GetCharPressed();
        while (tecla > 0) {
            if (tecla > 32 && tecla < 126 && tecla != ';' && (int)texto.size() < MAX_LETRAS)
                texto.push_back((char)tecla);
            tecla = GetCharPressed();
        }
        if (IsKeyPressed(KEY_BACKSPACE) && !texto.empty()) texto.pop_back();

        Ui::TextoCentrado("8-PUZZLE", ANCHO_VENTANA / 2, 100, 64, Ui::TEXTO);
        Ui::TextoCentrado("Escribe tu alias de jugador", ANCHO_VENTANA / 2, 230, 24, Ui::TEXTO_SUAVE);

        Rectangle caja = {330, 280, 300, 52};
        DrawRectangleRounded(caja, 0.2f, 8, Ui::PANEL);
        DrawRectangleLinesEx(caja, 2, Ui::ACENTO);
        DrawText((texto + "_").c_str(), 346, 294, 28, Ui::TEXTO);

        bool valido = !texto.empty();
        bool continuar = Ui::Boton({380, 365, 200, 48}, "Continuar", valido);
        if (valido && (continuar || IsKeyPressed(KEY_ENTER))) {
            ctx.alias = texto;
            ctx.puntuaciones.cargar();
            ctx.pendiente = Destino::MENU;
        }
    }
};

// ---------------------------------------------------------------------------
// Menu principal: nivel y modo.
// ---------------------------------------------------------------------------
class PantallaMenu : public Pantalla {
public:
    void ejecutar(Contexto& ctx, float) override {
        Ui::TextoCentrado("8-PUZZLE", ANCHO_VENTANA / 2, 40, 60, Ui::TEXTO);
        Ui::TextoCentrado(TextFormat("Jugador: %s", ctx.alias.c_str()), ANCHO_VENTANA / 2, 115, 22, Ui::AMARILLO);

        Color inactivo = {70, 76, 100, 255};
        if (Ui::Boton({225, 165, 250, 44}, "Nivel 1: Clasico", true,
                      ctx.nivelActual == 0 ? Ui::ACENTO : inactivo)) ctx.nivelActual = 0;
        if (Ui::Boton({485, 165, 250, 44}, "Nivel 2: Desafio", true,
                      ctx.nivelActual == 1 ? Ui::ACENTO : inactivo)) ctx.nivelActual = 1;
        Ui::TextoCentrado(ctx.nivel().reglas().c_str(), ANCHO_VENTANA / 2, 218, 18, Ui::TEXTO_SUAVE);

        if (Ui::Boton({320, 275, 320, 52}, "Modo Manual")) ctx.pendiente = Destino::MANUAL;
        if (Ui::Boton({320, 340, 320, 52}, "Modo Inteligente")) ctx.pendiente = Destino::INTELIGENTE;
        if (Ui::Boton({320, 405, 320, 52}, "Puntuaciones")) ctx.pendiente = Destino::PUNTUACIONES;
        if (Ui::Boton({320, 470, 320, 52}, "Salir", true, Ui::PELIGRO)) ctx.pendiente = Destino::SALIR;
    }
};

// ---------------------------------------------------------------------------
// Modo manual: mover fichas, nuevo juego aleatorio, sugerir movimiento.
// ---------------------------------------------------------------------------
class PantallaManual : public Pantalla {
private:
    Estado actual, meta;
    int movimientos = 0, pistas = 0, celdaPista = -1, puntosGanados = 0;
    float tiempo = 0.0f;
    bool terminado = false, victoria = false;
    std::string mensaje;

    static const int TAM = 150;
    static Vector2 origen() { return {60, 130}; }

    // Reinicia la partida con un tablero aleatorio (siempre resoluble).
    void nuevoJuego(Contexto& ctx) {
        meta = ctx.nivel().meta();
        actual = meta.mezclar(ctx.nivel().movimientosDeMezcla());
        movimientos = pistas = puntosGanados = 0;
        celdaPista = -1;
        tiempo = 0.0f;
        terminado = victoria = false;
        mensaje = "";
    }

    // Si el tablero ya es igual a la meta, termina y registra los puntos.
    void revisarMeta(Contexto& ctx) {
        if (actual != meta) return;
        terminado = victoria = true;
        puntosGanados = ctx.nivel().calcularPuntos(movimientos, (int)tiempo, pistas);
        ctx.puntuaciones.sumarPuntos(ctx.alias, puntosGanados);
        ctx.sonido.victoria();
    }

    // Mueve la ficha de la celda si esta junto al espacio vacio.
    void intentarMover(Contexto& ctx, int celda) {
        if (actual.obtener(celda) == 0) return;
        if (!actual.moverFicha(celda)) { ctx.sonido.error(); return; }
        movimientos++;
        celdaPista = -1;
        mensaje = "";
        ctx.sonido.mover();
        revisarMeta(ctx);
    }

    // Sugerencia: A* con arbol limitado (3000 expansiones) desde el estado actual.
    void pedirPista(Contexto& ctx) {
        int limite = ctx.nivel().limitePistas();
        if (limite >= 0 && pistas >= limite) {
            mensaje = "Ya no te quedan pistas";
            ctx.sonido.error();
            return;
        }
        HeuristicaManhattan heuristica(meta);
        BuscadorAEstrella buscador(heuristica);
        int celda = BuscadorAEstrella::celdaSugerida(buscador.buscar(actual, 3000));
        if (celda < 0) return;
        celdaPista = celda;
        pistas++;
        ctx.sonido.pista();
    }

public:
    explicit PantallaManual(Contexto& ctx) { nuevoJuego(ctx); }

    void ejecutar(Contexto& ctx, float dt) override {
        if (IsKeyPressed(KEY_ESCAPE)) ctx.pendiente = Destino::MENU;

        // Tiempo y limite del nivel.
        int limiteSeg = ctx.nivel().limiteSegundos();
        if (!terminado) {
            tiempo += dt;
            if (limiteSeg > 0 && tiempo >= limiteSeg) {
                terminado = true;
                victoria = false;
                ctx.sonido.derrota();
            }
        }

        // Entrada: clic sobre una ficha.
        if (!terminado && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            int celda = TableroVista::celdaEnPunto(GetMousePosition(), origen(), TAM);
            if (celda >= 0) intentarMover(ctx, celda);
        }

        // ---- Dibujo ----
        DrawText(ctx.nivel().nombre().c_str(), 60, 30, 30, Ui::TEXTO);
        TableroVista::dibujar(actual, origen(), TAM, terminado ? -1 : celdaPista);

        int x = 560;
        DrawText(TextFormat("Jugador: %s", ctx.alias.c_str()), x, 120, 22, Ui::TEXTO);
        DrawText(TextFormat("Movimientos: %d", movimientos), x, 155, 22, Ui::TEXTO);
        if (limiteSeg > 0) {
            int restante = std::max(0, limiteSeg - (int)tiempo);
            DrawText(TextFormat("Tiempo restante: %d:%02d", restante / 60, restante % 60), x, 190, 22,
                     restante <= 30 ? Ui::PELIGRO : Ui::TEXTO);
        } else {
            DrawText(TextFormat("Tiempo: %d:%02d", (int)tiempo / 60, (int)tiempo % 60), x, 190, 22, Ui::TEXTO);
        }
        int lp = ctx.nivel().limitePistas();
        if (lp >= 0) DrawText(TextFormat("Pistas: %d / %d", pistas, lp), x, 225, 22, Ui::TEXTO);
        else DrawText(TextFormat("Pistas usadas: %d", pistas), x, 225, 22, Ui::TEXTO);

        // Se muestra la meta para saber el objetivo (en el nivel 2 es en espiral).
        DrawText("Meta:", x, 275, 20, Ui::TEXTO_SUAVE);
        TableroVista::dibujar(meta, {(float)x, 305}, 44);

        if (Ui::Boton({560, 490, 170, 44}, "Pista", !terminado)) pedirPista(ctx);
        if (Ui::Boton({750, 490, 170, 44}, "Nuevo juego", true, Ui::OK)) nuevoJuego(ctx);
        if (Ui::Boton({560, 544, 360, 44}, "Menu", true, Ui::PELIGRO)) ctx.pendiente = Destino::MENU;

        if (!mensaje.empty() && !terminado) DrawText(mensaje.c_str(), 60, 600, 20, Ui::AMARILLO);

        // ---- Fin de partida ----
        if (terminado) {
            DrawRectangle(0, 0, ANCHO_VENTANA, ALTO_VENTANA, {0, 0, 0, 150});
            DrawRectangleRounded({230, 190, 500, 250}, 0.08f, 8, Ui::PANEL);
            if (victoria) {
                Ui::TextoCentrado("RESUELTO!", ANCHO_VENTANA / 2, 215, 44, Ui::OK);
                Ui::TextoCentrado(TextFormat("Puntos ganados: %d", puntosGanados), ANCHO_VENTANA / 2, 285, 26, Ui::AMARILLO);
            } else {
                Ui::TextoCentrado("SE ACABO EL TIEMPO", ANCHO_VENTANA / 2, 220, 38, Ui::PELIGRO);
                Ui::TextoCentrado("No se suman puntos", ANCHO_VENTANA / 2, 285, 24, Ui::TEXTO_SUAVE);
            }
            if (Ui::Boton({260, 360, 210, 50}, "Jugar otra vez", true, Ui::OK)) nuevoJuego(ctx);
            if (Ui::Boton({490, 360, 210, 50}, "Menu", true, Ui::ACENTO)) ctx.pendiente = Destino::MENU;
        }
    }
};

// ---------------------------------------------------------------------------
// Modo inteligente: el usuario define inicio (aleatorio o editado) y meta;
// A* resuelve y la solucion se visualiza paso a paso.
// ---------------------------------------------------------------------------
class PantallaInteligente : public Pantalla {
private:
    enum class Fase { EDITANDO, VISUALIZANDO };
    Fase fase = Fase::EDITANDO;
    Estado inicio, meta;
    int seleccionTablero = -1, seleccionCelda = -1;   // tablero 0 = inicio, 1 = meta
    ResultadoBusqueda resultado;
    int paso = 0;

    static const int TAM_EDIT = 120;
    static Vector2 origenInicio() { return {50, 160}; }
    static Vector2 origenMeta() { return {540, 160}; }

    // Inicio aleatorio: se mezcla desde la meta, asi siempre tiene solucion.
    void inicioAleatorio() {
        inicio = meta.mezclar(30);
        seleccionTablero = seleccionCelda = -1;
    }

    // Clic en el editor: la primera celda se selecciona, la segunda se intercambia.
    void clicEditor(int tablero, int celda) {
        if (seleccionTablero == tablero && seleccionCelda == celda) {
            seleccionTablero = seleccionCelda = -1;
        } else if (seleccionTablero == tablero) {
            (tablero == 0 ? inicio : meta).intercambiar(seleccionCelda, celda);
            seleccionTablero = seleccionCelda = -1;
        } else {
            seleccionTablero = tablero;
            seleccionCelda = celda;
        }
    }

    void resolver() {
        HeuristicaManhattan heuristica(meta);
        BuscadorAEstrella buscador(heuristica);
        resultado = buscador.buscar(inicio, 0);       // busqueda completa (optima)
        paso = 0;
        fase = Fase::VISUALIZANDO;
    }

    void dibujarEditor(Contexto& ctx) {
        DrawText("Modo Inteligente: elige inicio y meta", 50, 25, 30, Ui::TEXTO);
        DrawText("Clic en dos celdas del mismo tablero para intercambiarlas", 50, 65, 20, Ui::TEXTO_SUAVE);
        DrawText("INICIO", 50, 130, 22, Ui::TEXTO);
        DrawText("META", 540, 130, 22, Ui::TEXTO);

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            int c = TableroVista::celdaEnPunto(GetMousePosition(), origenInicio(), TAM_EDIT);
            if (c >= 0) clicEditor(0, c);
            else {
                c = TableroVista::celdaEnPunto(GetMousePosition(), origenMeta(), TAM_EDIT);
                if (c >= 0) clicEditor(1, c);
            }
        }
        TableroVista::dibujar(inicio, origenInicio(), TAM_EDIT, -1, seleccionTablero == 0 ? seleccionCelda : -1);
        TableroVista::dibujar(meta, origenMeta(), TAM_EDIT, -1, seleccionTablero == 1 ? seleccionCelda : -1);

        bool igual = inicio == meta;
        bool alcanzable = inicio.esAlcanzableDesde(meta);
        if (igual) DrawText("El inicio ya es igual a la meta", 50, 540, 22, Ui::AMARILLO);
        else if (!alcanzable) DrawText("Sin solucion: desde ese inicio no se puede llegar a esa meta", 50, 540, 22, Ui::PELIGRO);
        else DrawText("Hay solucion", 50, 540, 22, Ui::OK);

        if (Ui::Boton({50, 490, 200, 36}, "Inicio aleatorio", true, {70, 76, 100, 255})) inicioAleatorio();
        if (Ui::Boton({50, 580, 260, 46}, "Resolver con A*", alcanzable && !igual, Ui::OK)) resolver();
        if (Ui::Boton({700, 580, 210, 46}, "Menu", true, Ui::PELIGRO)) ctx.pendiente = Destino::MENU;
    }

    void dibujarVisualizacion(Contexto& ctx) {
        const int ultimo = (int)resultado.traza.size() - 1;

        DrawText("Solucion paso a paso (A*)", 60, 30, 30, Ui::TEXTO);
        TableroVista::dibujar(resultado.traza[paso], {60, 130}, 150);

        int x = 560;
        DrawText(TextFormat("Paso: %d / %d", paso, ultimo), x, 120, 24, Ui::TEXTO);
        if (paso == ultimo) DrawText("Meta alcanzada!", x, 160, 24, Ui::OK);

        DrawText("Meta:", x, 215, 20, Ui::TEXTO_SUAVE);
        TableroVista::dibujar(meta, {(float)x, 245}, 44);

        if (Ui::Boton({560, 480, 360, 44}, "Siguiente paso", paso < ultimo, Ui::OK)) {
            paso++;
            ctx.sonido.mover();
        }
        if (Ui::Boton({560, 534, 170, 44}, "Editar", true, {70, 76, 100, 255})) fase = Fase::EDITANDO;
        if (Ui::Boton({750, 534, 170, 44}, "Menu", true, Ui::PELIGRO)) ctx.pendiente = Destino::MENU;
    }

public:
    PantallaInteligente() { inicioAleatorio(); }

    void ejecutar(Contexto& ctx, float) override {
        if (IsKeyPressed(KEY_ESCAPE)) ctx.pendiente = Destino::MENU;
        if (fase == Fase::EDITANDO) dibujarEditor(ctx);
        else dibujarVisualizacion(ctx);
    }
};

// ---------------------------------------------------------------------------
// Reporte de jugadores ordenado de mayor a menor puntuacion.
// ---------------------------------------------------------------------------
class PantallaPuntuaciones : public Pantalla {
public:
    void ejecutar(Contexto& ctx, float) override {
        if (IsKeyPressed(KEY_ESCAPE)) ctx.pendiente = Destino::MENU;
        Ui::TextoCentrado("PUNTUACIONES", ANCHO_VENTANA / 2, 30, 44, Ui::TEXTO);

        std::vector<RegistroPuntuacion> lista = ctx.puntuaciones.reporteOrdenado();
        DrawRectangleRounded({150, 100, 660, 440}, 0.03f, 8, Ui::PANEL);
        DrawText("#", 180, 115, 22, Ui::TEXTO_SUAVE);
        DrawText("Jugador", 240, 115, 22, Ui::TEXTO_SUAVE);
        DrawText("Puntos", 520, 115, 22, Ui::TEXTO_SUAVE);
        DrawText("Fecha", 650, 115, 22, Ui::TEXTO_SUAVE);

        if (lista.empty())
            Ui::TextoCentrado("Aun no hay puntuaciones", ANCHO_VENTANA / 2, 300, 22, Ui::TEXTO_SUAVE);

        for (size_t i = 0; i < lista.size() && i < 10; i++) {
            int y = 155 + (int)i * 37;
            DrawText(TextFormat("%d", (int)i + 1), 180, y, 22, Ui::TEXTO);
            DrawText(lista[i].alias.c_str(), 240, y, 22, Ui::TEXTO);
            DrawText(TextFormat("%d", lista[i].puntos), 520, y, 22, Ui::TEXTO);
            DrawText(lista[i].fecha.c_str(), 650, y, 22, Ui::TEXTO);
        }
        if (Ui::Boton({380, 565, 200, 46}, "Volver", true, Ui::ACENTO)) ctx.pendiente = Destino::MENU;
    }
};
