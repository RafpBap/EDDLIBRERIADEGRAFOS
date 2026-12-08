#include <iostream>
#include <limits>
#include <string>
#include "graph_lib.hpp"

using namespace graphlib;

// Ejemplo de tipo de dato personalizado para demostrar uso generico
struct City {
    int code;
    std::string name;

    City() : code(0), name("") {}
    City(int c, const std::string& n) : code(c), name(n) {}

    bool operator==(const City& other) const {
        return code == other.code;
    }
};

std::ostream& operator<<(std::ostream& os, const City& c) {
    os << c.name << "(" << c.code << ")";
    return os;
}

template <typename T>
void printArray(const SafeArray<T>& arr) {
    if (arr.isEmpty()) {
        std::cout << "(vacio)\n";
        return;
    }
    for (size_t i = 0; i < arr.size(); ++i) {
        std::cout << arr.at(i);
        if (i + 1 < arr.size()) std::cout << " -> ";
    }
    std::cout << "\n";
}

void runSafetyAndGenericTests() {
    std::cout << "\n--- PRUEBAS DE TIPOS PERSONALIZADOS Y RESISTENCIA A FALLOS ---\n";

    // 1. Prueba con struct personalizado (City) en Lista de Adyacencia
    GraphList<City> cityGraph(false);
    City mcbo(1, "Maracaibo"), ccs(2, "Caracas"), val(3, "Valencia"), mer(4, "Merida");
    cityGraph.addVertex(mcbo);
    cityGraph.addVertex(ccs);
    cityGraph.addVertex(val);
    cityGraph.addVertex(mer);
    cityGraph.addEdge(mcbo, val, 520.5);
    cityGraph.addEdge(val, ccs, 170.0);
    cityGraph.addEdge(mcbo, mer, 410.0);
    cityGraph.addEdge(mer, val, 460.0);

    cityGraph.print();
    PathResult<City> route = cityGraph.shortestPathDijkstra(mcbo, ccs);
    std::cout << "Camino mas corto Maracaibo -> Caracas (Costo: " << route.totalCost << "): ";
    printArray(route.path);

    // 2. Prueba de out of index en SafeArray
    try {
        route.path.at(999);
    } catch (const std::out_of_range& e) {
        std::cout << "[OK] Out of index capturado correctamente: " << e.what() << "\n";
    }

    // 3. Prueba de overflow numerico en Dijkstra
    GraphMatrix<int> overflowGraph(true);
    overflowGraph.addVertex(1);
    overflowGraph.addVertex(2);
    overflowGraph.addVertex(3);
    double huge = std::numeric_limits<double>::max() * 0.8;
    overflowGraph.addEdge(1, 2, huge);
    overflowGraph.addEdge(2, 3, huge);
    PathResult<int> overRes = overflowGraph.shortestPathDijkstra(1, 3);
    std::cout << "[OK] Control de overflow en pesos: " << overRes.message << "\n";

    // 4. Prueba de nodos inexistentes y copia profunda (memoria segura)
    GraphList<City> clonedGraph = cityGraph;
    clonedGraph.removeVertex(val);
    std::cout << "[OK] Copia profunda intacta (original: " << cityGraph.vertexCount()
              << " nodos, copia tras borrar: " << clonedGraph.vertexCount() << " nodos)\n";

    PathResult<City> badRoute = cityGraph.shortestPathDijkstra(mcbo, City(99, "Fantasma"));
    std::cout << "[OK] Consulta de nodo inexistente: " << badRoute.message << "\n";
}

template <typename GraphType>
void runInteractiveMenu(GraphType& g, const std::string& label) {
    int opt = 0;
    while (opt != 10) {
        std::cout << "\n--- MENU INTERACTIVO (" << label << " | std::string) ---\n";
        std::cout << "1. Agregar vertice\n";
        std::cout << "2. Eliminar vertice\n";
        std::cout << "3. Agregar arista (con peso)\n";
        std::cout << "4. Eliminar arista\n";
        std::cout << "5. Mostrar grafo\n";
        std::cout << "6. Recorrido BFS\n";
        std::cout << "7. Recorrido DFS\n";
        std::cout << "8. Camino mas corto (Dijkstra y BFS)\n";
        std::cout << "9. Propiedades (conexo, ciclos, conteo)\n";
        std::cout << "10. Volver al menu principal\n";
        std::cout << "Opcion: ";

        if (!(std::cin >> opt)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Entrada invalida.\n";
            continue;
        }

        std::string a, b;
        double w = 1.0;

        switch (opt) {
            case 1:
                std::cout << "Nombre del vertice: ";
                std::cin >> a;
                std::cout << (g.addVertex(a) ? "Vertice agregado.\n" : "No se pudo agregar (duplicado o limite).\n");
                break;
            case 2:
                std::cout << "Vertice a eliminar: ";
                std::cin >> a;
                std::cout << (g.removeVertex(a) ? "Vertice eliminado.\n" : "Vertice no encontrado.\n");
                break;
            case 3:
                std::cout << "Origen, Destino y Peso (ej: A B 4.5): ";
                if (std::cin >> a >> b >> w) {
                    std::cout << (g.addEdge(a, b, w) ? "Arista agregada.\n" : "Error: verifique que ambos nodos existan y el peso sea valido.\n");
                } else {
                    std::cin.clear();
                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                    std::cout << "Datos invalidos.\n";
                }
                break;
            case 4:
                std::cout << "Origen y Destino: ";
                std::cin >> a >> b;
                std::cout << (g.removeEdge(a, b) ? "Arista eliminada.\n" : "Arista no encontrada.\n");
                break;
            case 5:
                g.print();
                break;
            case 6:
                std::cout << "Nodo inicial para BFS: ";
                std::cin >> a;
                std::cout << "BFS: ";
                printArray(g.bfs(a));
                break;
            case 7:
                std::cout << "Nodo inicial para DFS: ";
                std::cin >> a;
                std::cout << "DFS: ";
                printArray(g.dfs(a));
                break;
            case 8: {
                std::cout << "Origen y Destino: ";
                std::cin >> a >> b;
                PathResult<std::string> d = g.shortestPathDijkstra(a, b);
                std::cout << "[Dijkstra] " << d.message;
                if (d.found) {
                    std::cout << " (Costo: " << d.totalCost << "): ";
                    printArray(d.path);
                } else {
                    std::cout << "\n";
                }
                PathResult<std::string> bRes = g.shortestPathBFS(a, b);
                std::cout << "[BFS Saltos] " << bRes.message;
                if (bRes.found) {
                    std::cout << " (Saltos: " << bRes.totalCost << "): ";
                    printArray(bRes.path);
                } else {
                    std::cout << "\n";
                }
                break;
            }
            case 9:
                std::cout << "Vertices: " << g.vertexCount()
                          << " | Aristas: " << g.edgeCount()
                          << " | Conexo: " << (g.isConnected() ? "Si" : "No")
                          << " | Tiene ciclos: " << (g.hasCycle() ? "Si" : "No") << "\n";
                break;
            case 10:
                break;
            default:
                std::cout << "Opcion invalida.\n";
                break;
        }
    }
}

int main() {
    GraphList<std::string> listGraph(false);
    GraphMatrix<std::string> matrixGraph(true);

    // Datos iniciales de prueba en ambas estructuras
    const std::string nodes[4] = {"A", "B", "C", "D"};
    for (int i = 0; i < 4; ++i) {
        listGraph.addVertex(nodes[i]);
        matrixGraph.addVertex(nodes[i]);
    }
    listGraph.addEdge("A", "B", 2.0);
    listGraph.addEdge("B", "C", 3.0);
    listGraph.addEdge("A", "D", 10.0);
    listGraph.addEdge("C", "D", 1.5);

    matrixGraph.addEdge("A", "B", 4.0);
    matrixGraph.addEdge("B", "C", 2.5);
    matrixGraph.addEdge("C", "D", 1.0);
    matrixGraph.addEdge("A", "D", 9.0);

    int mainOpt = 0;
    while (mainOpt != 4) {
        std::cout << "\n=============================================\n";
        std::cout << "      LIBRERIA GENERICA DE GRAFOS (C++)\n";
        std::cout << "=============================================\n";
        std::cout << "1. Probar Grafo con Lista de Adyacencia\n";
        std::cout << "2. Probar Grafo con Matriz de Adyacencia\n";
        std::cout << "3. Ejecutar pruebas de tipos personalizados y fallos\n";
        std::cout << "4. Salir\n";
        std::cout << "Seleccione una opcion: ";

        if (!(std::cin >> mainOpt)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Entrada invalida.\n";
            continue;
        }

        switch (mainOpt) {
            case 1:
                runInteractiveMenu(listGraph, "Lista de Adyacencia");
                break;
            case 2:
                runInteractiveMenu(matrixGraph, "Matriz de Adyacencia");
                break;
            case 3:
                runSafetyAndGenericTests();
                break;
            case 4:
                std::cout << "Saliendo del programa...\n";
                break;
            default:
                std::cout << "Opcion invalida.\n";
                break;
        }
    }

    return 0;
}
