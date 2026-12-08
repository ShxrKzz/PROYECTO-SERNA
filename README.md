# 8-Puzzle con A\*

**Proyecto Final — Estructuras de Datos II**
Universidad Autónoma de Aguascalientes · Ing. en Sistemas Computacionales · Semestre 3
**Autor:** Omar Reynoso Arellano (proyecto individual) · **Profesor:** Eduardo Serna-Pérez

Juego del 8-puzzle en C++ con interfaz gráfica (raylib). Tiene dos modos de juego, dos niveles,
una pista basada en el algoritmo **A\*** con heurística de **distancia Manhattan**, sonidos y un
registro de puntuaciones en archivo de texto.

---

## 1. Requisitos
- Compilador C++17 (`g++`, MinGW o w64devkit).
- Librería **raylib 5.x** ([raylib.com](https://www.raylib.com)). En Windows, el instalador oficial incluye el compilador
  y la librería en `C:\raylib`.

## 2. Compilar y ejecutar
Desde una terminal, dentro de la carpeta del proyecto (donde está `main.cpp`):

**Windows**
```
g++ main.cpp -o puzzle.exe -O2 -std=c++17 -I C:/raylib/raylib/src -L C:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm -static
.\puzzle.exe
```
**Linux**
```
g++ main.cpp -o puzzle -O2 -std=c++17 -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
./puzzle
```
El archivo `puntuaciones.txt` se crea solo en la carpeta desde donde se ejecuta el programa.

## 3. Manual de usuario
1. **Alias:** al abrir el juego escribe tu alias (hasta 12 letras, sin espacios ni `;`) y pulsa *Continuar* o Enter.
   Los puntos se acumulan por alias.
2. **Menú:** elige el nivel (aplica al modo manual) y el modo: *Modo Manual*, *Modo Inteligente*,
   *Puntuaciones* o *Salir*. Con `ESC` se regresa al menú desde cualquier pantalla.

### Modo manual
- Haz **clic en una ficha** que esté junto al espacio vacío (arriba, abajo, izquierda o derecha) y se mueve.
- **Pista:** ejecuta A\* desde el tablero actual y resalta con borde amarillo la ficha que conviene mover.
- **Nuevo juego:** genera un tablero aleatorio (siempre resoluble).
- A la derecha se muestran movimientos, tiempo, pistas y la **meta** del nivel.
- Al ganar se suman los puntos al alias y se guardan en el archivo.

### Modo inteligente
1. El **inicio** se genera aleatorio. Puedes cambiarlo (y también la **meta**): haz clic en una celda y luego en otra
   **del mismo tablero** para intercambiarlas. *Inicio aleatorio* genera otro.
2. Si desde ese inicio no se puede llegar a esa meta, se muestra "Sin solución" (depende de la paridad de inversiones).
3. **Resolver con A\*** calcula la solución óptima. Con **Siguiente paso** se ve la solución paso a paso.
   *Editar* regresa a la edición.

### Puntuaciones
Muestra el reporte de jugadores ordenado de mayor a menor puntuación (alias, puntos y fecha).

## 4. Niveles (alcance)
| | Nivel 1 — Clásico | Nivel 2 — Desafío |
|---|---|---|
| Meta | `1 2 3 / 4 5 6 / 7 8 _` | `1 2 3 / 8 _ 4 / 7 6 5` (espiral) |
| Mezcla inicial | 25 movimientos | 70 movimientos |
| Tiempo | sin límite | 180 s (si se agota, no hay puntos) |
| Pistas | ilimitadas | máximo 3 |
| Puntos | 100 − movimientos − segundos/2 − 20·pistas (mín. 10) | 250 − movimientos + tiempo restante/2 − 30·pistas (mín. 20) |

## 5. Estructura del código
| Archivo | Contenido |
|---|---|
| `main.cpp` | Punto de entrada, ciclo principal y fábrica de pantallas |
| `Pantallas.hpp` | `Pantalla` (abstracta) y sus 5 derivadas; `Contexto` |
| `Interfaz.hpp` | Botones y `TableroVista` (dibujo del tablero) |
| `Estado.hpp` | Tablero 3×3, movimientos legales, paridad, mezcla |
| `Heuristica.hpp` | `Heuristica` (abstracta) → `HeuristicaManhattan` |
| `BuscadorAEstrella.hpp` | Algoritmo A\* |
| `Estructuras.hpp` | `Pila<T>` y `ColaPrioridad<T>` (propias) |
| `Niveles.hpp` | `Nivel` (abstracta) → `NivelClasico`, `NivelDesafio` |
| `Puntuaciones.hpp` | Manejo del archivo de puntuaciones |
| `Sonido.hpp` | Efectos de sonido generados por código |
| `docs/` | Documentación en PDF y logo |

## 6. Programación orientada a objetos
**Herencia y polimorfismo**
| Clase base (abstracta) | Clases derivadas | Dónde se aprovecha el polimorfismo |
|---|---|---|
| `Heuristica` | `HeuristicaManhattan` | `BuscadorAEstrella` calcula h(n) mediante la clase base |
| `Nivel` | `NivelClasico`, `NivelDesafio` | `Contexto` guarda `Nivel*`; cada nivel define meta, tiempo, pistas y fórmula de puntos |
| `Pantalla` | `PantallaAlias`, `PantallaMenu`, `PantallaManual`, `PantallaInteligente`, `PantallaPuntuaciones` | El ciclo principal llama `ejecutar()` sobre la pantalla actual |

**Encapsulación:** los atributos son privados y se accede a ellos con métodos. **Abstracción:** cada clase modela un concepto
(tablero, heurística, nivel, pantalla, registro de puntuaciones).

## 7. Estructuras de datos
| Estructura | Dónde se usa |
|---|---|
| `ColaPrioridad<T>` (montículo mínimo, propia) | Lista abierta de A\* (sale el nodo con menor f) |
| `Pila<T>` (lista enlazada, propia) | Reconstruir la ruta de A\* del nodo meta al inicio |
| Árbol de búsqueda (`vector<NodoBusqueda>` con índice al padre) | Nodos generados por A\* |
| Tabla hash `unordered_map<uint64_t,int>` | Mejor g conocido por estado, evita estados repetidos |
| Arreglo `array<int,9>` | Tablero |
| `vector` + ordenamiento por inserción | Reporte de puntuaciones |

## 8. Algoritmo A\*
Cada nodo guarda su estado, **g(n)** (movimientos desde el inicio), **h(n)** (distancia Manhattan a la meta) y su padre.
La prioridad es **f(n) = g(n) + h(n)**. El ciclo es:
1. Se saca de la cola el nodo con menor f.
2. Si es la meta, se reconstruye la ruta con una pila y termina.
3. Si no, se generan los sucesores (un movimiento legal por cada ficha junto al vacío), se descartan los estados que ya
   se alcanzaron con igual o menor g y los demás entran a la cola.

La **pista** limita el árbol a 3000 expansiones y sugiere el primer movimiento hacia el nodo de menor f. El **modo inteligente**
busca sin límite y obtiene la solución con el menor número de movimientos.

## 9. Archivo de puntuaciones
Archivo de texto `puntuaciones.txt`, una línea por jugador: `alias;puntos;fecha`. Si el alias ya existe, los puntos se acumulan.
Las líneas dañadas se ignoran al leer.
