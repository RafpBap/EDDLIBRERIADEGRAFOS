# Librería Genérica de Grafos en C++ (`graph_lib`)

Librería *header-only* ("incluir y usar") en C++17 para crear y manipular grafos mediante **Listas de Adyacencia** y **Matriz de Adyacencia Dinámica**, compatible con cualquier tipo de dato (`template <typename T>`), implementada sin `std::vector` y diseñada con protección contra errores de índice, desbordamientos (*overflow*) y fugas de memoria.

## Estructura del Proyecto
- `src/graph_lib.hpp`: Archivo principal de inclusión única.
- `src/safe_containers.hpp`: Estructuras dinámicas internas (`SafeArray`, `SafeQueue`, `SafeStack`), `PathResult` y suma segura `safeAddWeight`.
- `src/graph_list.hpp`: Clase `graphlib::GraphList<T>` (Listas de Adyacencia).
- `src/graph_matrix.hpp`: Clase `graphlib::GraphMatrix<T>` (Matriz de Adyacencia Dinámica).
- `src/main.cpp`: Programa interactivo y batería de pruebas de resistencia a fallos.
- `bin/`: Ejecutable compilado (`graph_demo.exe`).

## Uso Rápido ("Incluir y Usar")

Solo incluye `graph_lib.hpp` en tu proyecto:

```cpp
#include "graph_lib.hpp"
using namespace graphlib;

GraphList<std::string> g(false); // false = no dirigido, true = dirigido
g.addVertex("A");
g.addVertex("B");
g.addEdge("A", "B", 5.5);

PathResult<std::string> res = g.shortestPathDijkstra("A", "B");
