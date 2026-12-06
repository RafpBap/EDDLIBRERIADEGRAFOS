#ifndef GRAPH_MATRIX_HPP
#define GRAPH_MATRIX_HPP

#include <cmath>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <new>
#include <string>
#include "safe_containers.hpp"

namespace graphlib {

constexpr size_t MAX_MATRIX_CAPACITY = 4096; // Evita desbordamiento de memoria cuadratico

template <typename T>
class GraphMatrix {
private:
    T* vertices_;
    bool** hasEdge_;
    double** weights_;
    size_t vertexCount_;
    size_t capacity_;
    bool directed_;

    bool findIndex(const T& value, size_t& outIndex) const {
        for (size_t i = 0; i < vertexCount_; ++i) {
            if (vertices_[i] == value) {
                outIndex = i;
                return true;
            }
        }
        return false;
    }

    static void freeMatrix(bool** edges, double** weights, size_t cap) {
        if (edges) {
            for (size_t i = 0; i < cap; ++i) delete[] edges[i];
            delete[] edges;
        }
        if (weights) {
            for (size_t i = 0; i < cap; ++i) delete[] weights[i];
            delete[] weights;
        }
    }

    bool ensureCapacity(size_t minCap) {
        if (minCap <= capacity_) return true;
        if (minCap > MAX_MATRIX_CAPACITY) return false;

        size_t newCap = (capacity_ == 0) ? 8 : capacity_;
        while (newCap < minCap) {
            if (newCap > MAX_MATRIX_CAPACITY / 2) {
                newCap = MAX_MATRIX_CAPACITY;
                break;
            }
            newCap *= 2;
        }

        T* newVerts = new (std::nothrow) T[newCap];
        bool** newEdges = new (std::nothrow) bool*[newCap];
        double** newWeights = new (std::nothrow) double*[newCap];

        if (!newVerts || !newEdges || !newWeights) {
            delete[] newVerts;
            delete[] newEdges;
            delete[] newWeights;
            return false;
        }

        for (size_t i = 0; i < newCap; ++i) {
            newEdges[i] = nullptr;
            newWeights[i] = nullptr;
        }

        for (size_t i = 0; i < newCap; ++i) {
            newEdges[i] = new (std::nothrow) bool[newCap];
            newWeights[i] = new (std::nothrow) double[newCap];
            if (!newEdges[i] || !newWeights[i]) {
                delete[] newVerts;
                freeMatrix(newEdges, newWeights, newCap);
                return false;
            }
            for (size_t j = 0; j < newCap; ++j) {
                newEdges[i][j] = false;
                newWeights[i][j] = 0.0;
            }
        }

        for (size_t i = 0; i < vertexCount_; ++i) {
            newVerts[i] = vertices_[i];
            for (size_t j = 0; j < vertexCount_; ++j) {
                newEdges[i][j] = hasEdge_[i][j];
                newWeights[i][j] = weights_[i][j];
            }
        }

        delete[] vertices_;
        freeMatrix(hasEdge_, weights_, capacity_);
        vertices_ = newVerts;
        hasEdge_ = newEdges;
        weights_ = newWeights;
        capacity_ = newCap;
        return true;
    }

    void copyFrom(const GraphMatrix& other) {
        directed_ = other.directed_;
        if (other.vertexCount_ == 0) return;
        if (!ensureCapacity(other.vertexCount_)) return;

        vertexCount_ = other.vertexCount_;
        for (size_t i = 0; i < vertexCount_; ++i) {
            vertices_[i] = other.vertices_[i];
            for (size_t j = 0; j < vertexCount_; ++j) {
                hasEdge_[i][j] = other.hasEdge_[i][j];
                weights_[i][j] = other.weights_[i][j];
            }
        }
    }

public:
    explicit GraphMatrix(bool directed = false, size_t initialCapacity = 8)
        : vertices_(nullptr), hasEdge_(nullptr), weights_(nullptr),
          vertexCount_(0), capacity_(0), directed_(directed) {
        if (initialCapacity > 0 && initialCapacity <= MAX_MATRIX_CAPACITY) {
            ensureCapacity(initialCapacity);
        }
    }

    GraphMatrix(const GraphMatrix& other)
        : vertices_(nullptr), hasEdge_(nullptr), weights_(nullptr),
          vertexCount_(0), capacity_(0), directed_(other.directed_) {
        copyFrom(other);
    }

    GraphMatrix& operator=(const GraphMatrix& other) {
        if (this == &other) return *this;
        clear();
        copyFrom(other);
        return *this;
    }

    ~GraphMatrix() { clear(); }

    void clear() {
        delete[] vertices_;
        freeMatrix(hasEdge_, weights_, capacity_);
        vertices_ = nullptr;
        hasEdge_ = nullptr;
        weights_ = nullptr;
        vertexCount_ = 0;
        capacity_ = 0;
    }

    bool isDirected() const { return directed_; }
    bool isEmpty() const { return vertexCount_ == 0; }
    size_t vertexCount() const { return vertexCount_; }

    size_t edgeCount() const {
        size_t total = 0;
        size_t selfLoops = 0;
        for (size_t i = 0; i < vertexCount_; ++i) {
            for (size_t j = 0; j < vertexCount_; ++j) {
                if (hasEdge_[i][j]) {
                    ++total;
                    if (i == j) ++selfLoops;
                }
            }
        }
        return directed_ ? total : ((total - selfLoops) / 2 + selfLoops);
    }

    bool hasVertex(const T& value) const {
        size_t idx = 0;
        return findIndex(value, idx);
    }

    bool addVertex(const T& value) {
        if (hasVertex(value)) return false;
        if (!ensureCapacity(vertexCount_ + 1)) return false;
        vertices_[vertexCount_] = value;
        for (size_t i = 0; i <= vertexCount_; ++i) {
            hasEdge_[vertexCount_][i] = false;
            weights_[vertexCount_][i] = 0.0;
            hasEdge_[i][vertexCount_] = false;
            weights_[i][vertexCount_] = 0.0;
        }
        ++vertexCount_;
        return true;
    }

    bool removeVertex(const T& value) {
        size_t idx = 0;
        if (!findIndex(value, idx)) return false;

        for (size_t i = idx; i + 1 < vertexCount_; ++i) {
            vertices_[i] = vertices_[i + 1];
        }
        // Desplazar filas hacia arriba
        for (size_t r = idx; r + 1 < vertexCount_; ++r) {
            for (size_t c = 0; c < vertexCount_; ++c) {
                hasEdge_[r][c] = hasEdge_[r + 1][c];
                weights_[r][c] = weights_[r + 1][c];
            }
        }
        // Desplazar columnas hacia la izquierda
        for (size_t r = 0; r + 1 < vertexCount_; ++r) {
            for (size_t c = idx; c + 1 < vertexCount_; ++c) {
                hasEdge_[r][c] = hasEdge_[r][c + 1];
                weights_[r][c] = weights_[r][c + 1];
            }
        }
        // Limpiar ultima fila y columna
        size_t last = vertexCount_ - 1;
        for (size_t i = 0; i < vertexCount_; ++i) {
            hasEdge_[last][i] = false;
            weights_[last][i] = 0.0;
            hasEdge_[i][last] = false;
            weights_[i][last] = 0.0;
        }
        --vertexCount_;
        return true;
    }

    bool addEdge(const T& from, const T& to, double weight = 1.0) {
        if (!std::isfinite(weight)) return false;
        size_t u = 0, v = 0;
        if (!findIndex(from, u) || !findIndex(to, v)) return false;

        hasEdge_[u][v] = true;
        weights_[u][v] = weight;
        if (!directed_) {
            hasEdge_[v][u] = true;
            weights_[v][u] = weight;
        }
        return true;
    }

    bool removeEdge(const T& from, const T& to) {
        size_t u = 0, v = 0;
        if (!findIndex(from, u) || !findIndex(to, v)) return false;
        if (!hasEdge_[u][v]) return false;

        hasEdge_[u][v] = false;
        weights_[u][v] = 0.0;
        if (!directed_) {
            hasEdge_[v][u] = false;
            weights_[v][u] = 0.0;
        }
        return true;
    }

    bool hasEdge(const T& from, const T& to) const {
        size_t u = 0, v = 0;
        if (!findIndex(from, u) || !findIndex(to, v)) return false;
        return hasEdge_[u][v];
    }

    bool getEdgeWeight(const T& from, const T& to, double& outWeight) const {
        size_t u = 0, v = 0;
        if (!findIndex(from, u) || !findIndex(to, v)) return false;
        if (!hasEdge_[u][v]) return false;
        outWeight = weights_[u][v];
        return true;
    }

    int getOutDegree(const T& value) const {
        size_t idx = 0;
        if (!findIndex(value, idx)) return -1;
        int deg = 0;
        for (size_t j = 0; j < vertexCount_; ++j) {
            if (hasEdge_[idx][j]) ++deg;
        }
        return deg;
    }

    int getInDegree(const T& value) const {
        size_t idx = 0;
        if (!findIndex(value, idx)) return -1;
        int deg = 0;
        for (size_t i = 0; i < vertexCount_; ++i) {
            if (hasEdge_[i][idx]) ++deg;
        }
        return deg;
    }

    SafeArray<T> getNeighbors(const T& value) const {
        SafeArray<T> neighbors;
        size_t idx = 0;
        if (!findIndex(value, idx)) return neighbors;
        for (size_t j = 0; j < vertexCount_; ++j) {
            if (hasEdge_[idx][j]) neighbors.pushBack(vertices_[j]);
        }
        return neighbors;
    }

    // Recorrido en Anchura (BFS)
    SafeArray<T> bfs(const T& start) const {
        SafeArray<T> order;
        size_t startIdx = 0;
        if (!findIndex(start, startIdx)) return order;

        bool* visited = new (std::nothrow) bool[vertexCount_];
        if (!visited) return order;
        for (size_t i = 0; i < vertexCount_; ++i) visited[i] = false;

        SafeQueue<size_t> q;
        visited[startIdx] = true;
        q.push(startIdx);

        size_t u = 0;
        while (q.pop(u)) {
            order.pushBack(vertices_[u]);
            for (size_t v = 0; v < vertexCount_; ++v) {
                if (hasEdge_[u][v] && !visited[v]) {
                    visited[v] = true;
                    q.push(v);
                }
            }
        }

        delete[] visited;
        return order;
    }

    // Recorrido en Profundidad (DFS iterativo)
    SafeArray<T> dfs(const T& start) const {
        SafeArray<T> order;
        size_t startIdx = 0;
        if (!findIndex(start, startIdx)) return order;

        bool* visited = new (std::nothrow) bool[vertexCount_];
        if (!visited) return order;
        for (size_t i = 0; i < vertexCount_; ++i) visited[i] = false;

        SafeStack<size_t> st;
        st.push(startIdx);

        size_t u = 0;
        while (st.pop(u)) {
            if (visited[u]) continue;
            visited[u] = true;
            order.pushBack(vertices_[u]);

            for (size_t v = vertexCount_; v > 0; --v) {
                size_t idx = v - 1;
                if (hasEdge_[u][idx] && !visited[idx]) {
                    st.push(idx);
                }
            }
        }

        delete[] visited;
        return order;
    }

    // Camino mas corto en cantidad de saltos (BFS)
    PathResult<T> shortestPathBFS(const T& start, const T& end) const {
        PathResult<T> res;
        size_t s = 0, t = 0;
        if (!findIndex(start, s) || !findIndex(end, t)) {
            res.message = "Error: nodo de origen o destino no existe en el grafo.";
            return res;
        }

        bool* visited = new (std::nothrow) bool[vertexCount_];
        size_t* parent = new (std::nothrow) size_t[vertexCount_];
        if (!visited || !parent) {
            delete[] visited;
            delete[] parent;
            res.message = "Error de memoria al calcular BFS.";
            return res;
        }

        const size_t NO_PARENT = vertexCount_;
        for (size_t i = 0; i < vertexCount_; ++i) {
            visited[i] = false;
            parent[i] = NO_PARENT;
        }

        SafeQueue<size_t> q;
        visited[s] = true;
        q.push(s);

        size_t u = 0;
        while (q.pop(u)) {
            if (u == t) break;
            for (size_t v = 0; v < vertexCount_; ++v) {
                if (hasEdge_[u][v] && !visited[v]) {
                    visited[v] = true;
                    parent[v] = u;
                    q.push(v);
                }
            }
        }

        if (visited[t]) {
            res.found = true;
            size_t curr = t;
            double hops = 0.0;
            while (curr != NO_PARENT) {
                res.path.pushBack(vertices_[curr]);
                if (parent[curr] != NO_PARENT) hops += 1.0;
                curr = parent[curr];
            }
            res.path.reverse();
            res.totalCost = hops;
            res.message = "Camino minimo por saltos encontrado.";
        } else {
            res.message = "No existe un camino entre los nodos indicados.";
        }

        delete[] visited;
        delete[] parent;
        return res;
    }

    // Camino mas corto ponderado (Dijkstra)
    PathResult<T> shortestPathDijkstra(const T& start, const T& end) const {
        PathResult<T> res;
        size_t s = 0, t = 0;
        if (!findIndex(start, s) || !findIndex(end, t)) {
            res.message = "Error: nodo de origen o destino no existe en el grafo.";
            return res;
        }

        for (size_t i = 0; i < vertexCount_; ++i) {
            for (size_t j = 0; j < vertexCount_; ++j) {
                if (hasEdge_[i][j] && weights_[i][j] < 0.0) {
                    res.message = "Error: Dijkstra no soporta aristas con peso negativo.";
                    return res;
                }
            }
        }

        double* dist = new (std::nothrow) double[vertexCount_];
        bool* visited = new (std::nothrow) bool[vertexCount_];
        size_t* parent = new (std::nothrow) size_t[vertexCount_];
        if (!dist || !visited || !parent) {
            delete[] dist;
            delete[] visited;
            delete[] parent;
            res.message = "Error de memoria al ejecutar Dijkstra.";
            return res;
        }

        const size_t NO_PARENT = vertexCount_;
        for (size_t i = 0; i < vertexCount_; ++i) {
            dist[i] = INF_WEIGHT;
            visited[i] = false;
            parent[i] = NO_PARENT;
        }
        dist[s] = 0.0;

        for (size_t step = 0; step < vertexCount_; ++step) {
            size_t u = NO_PARENT;
            double best = INF_WEIGHT;
            for (size_t i = 0; i < vertexCount_; ++i) {
                if (!visited[i] && dist[i] < best) {
                    best = dist[i];
                    u = i;
                }
            }
            if (u == NO_PARENT || u == t) break;
            visited[u] = true;

            for (size_t v = 0; v < vertexCount_; ++v) {
                if (!hasEdge_[u][v] || visited[v]) continue;
                double candidateDist = 0.0;
                if (safeAddWeight(dist[u], weights_[u][v], candidateDist) && candidateDist < dist[v]) {
                    dist[v] = candidateDist;
                    parent[v] = u;
                }
            }
        }

        if (std::isfinite(dist[t])) {
            res.found = true;
            res.totalCost = dist[t];
            size_t curr = t;
            while (curr != NO_PARENT) {
                res.path.pushBack(vertices_[curr]);
                curr = parent[curr];
            }
            res.path.reverse();
            res.message = "Camino mas corto calculado con exito.";
        } else {
            res.message = "No existe un camino entre los nodos indicados.";
        }

        delete[] dist;
        delete[] visited;
        delete[] parent;
        return res;
    }

    bool isConnected() const {
        if (vertexCount_ <= 1) return true;
        bool* visited = new (std::nothrow) bool[vertexCount_];
        if (!visited) return false;
        for (size_t i = 0; i < vertexCount_; ++i) visited[i] = false;

        SafeQueue<size_t> q;
        visited[0] = true;
        q.push(0);
        size_t reached = 0;

        size_t u = 0;
        while (q.pop(u)) {
            ++reached;
            for (size_t v = 0; v < vertexCount_; ++v) {
                bool linked = hasEdge_[u][v] || (directed_ && hasEdge_[v][u]);
                if (linked && !visited[v]) {
                    visited[v] = true;
                    q.push(v);
                }
            }
        }

        delete[] visited;
        return reached == vertexCount_;
    }

    bool hasCycle() const {
        if (vertexCount_ == 0) return false;

        if (directed_) {
            size_t* inDeg = new (std::nothrow) size_t[vertexCount_];
            if (!inDeg) return false;
            for (size_t i = 0; i < vertexCount_; ++i) inDeg[i] = 0;

            for (size_t i = 0; i < vertexCount_; ++i) {
                for (size_t j = 0; j < vertexCount_; ++j) {
                    if (hasEdge_[i][j]) ++inDeg[j];
                }
            }

            SafeQueue<size_t> q;
            for (size_t i = 0; i < vertexCount_; ++i) {
                if (inDeg[i] == 0) q.push(i);
            }

            size_t processed = 0;
            size_t u = 0;
            while (q.pop(u)) {
                ++processed;
                for (size_t v = 0; v < vertexCount_; ++v) {
                    if (hasEdge_[u][v] && --inDeg[v] == 0) {
                        q.push(v);
                    }
                }
            }

            delete[] inDeg;
            return processed < vertexCount_;
        } else {
            bool* visited = new (std::nothrow) bool[vertexCount_];
            size_t* parent = new (std::nothrow) size_t[vertexCount_];
            if (!visited || !parent) {
                delete[] visited;
                delete[] parent;
                return false;
            }

            const size_t NO_PARENT = vertexCount_;
            for (size_t i = 0; i < vertexCount_; ++i) {
                visited[i] = false;
                parent[i] = NO_PARENT;
            }

            bool cycleFound = false;
            for (size_t start = 0; start < vertexCount_ && !cycleFound; ++start) {
                if (visited[start]) continue;
                SafeQueue<size_t> q;
                visited[start] = true;
                q.push(start);

                size_t u = 0;
                while (q.pop(u) && !cycleFound) {
                    for (size_t v = 0; v < vertexCount_; ++v) {
                        if (!hasEdge_[u][v]) continue;
                        if (v == u) {
                            cycleFound = true;
                            break;
                        }
                        if (!visited[v]) {
                            visited[v] = true;
                            parent[v] = u;
                            q.push(v);
                        } else if (parent[u] != v) {
                            cycleFound = true;
                            break;
                        }
                    }
                }
            }

            delete[] visited;
            delete[] parent;
            return cycleFound;
        }
    }

    void print(std::ostream& os = std::cout) const {
        os << "=== Grafo (Matriz de Adyacencia - "
           << (directed_ ? "Dirigido" : "No Dirigido") << ") ===\n";
        if (vertexCount_ == 0) {
            os << "[Grafo vacio]\n";
            return;
        }

        os << std::setw(12) << " ";
        for (size_t j = 0; j < vertexCount_; ++j) {
            os << std::setw(12) << vertices_[j];
        }
        os << "\n";

        for (size_t i = 0; i < vertexCount_; ++i) {
            os << std::setw(12) << vertices_[i];
            for (size_t j = 0; j < vertexCount_; ++j) {
                if (hasEdge_[i][j]) {
                    os << std::setw(12) << weights_[i][j];
                } else {
                    os << std::setw(12) << "-";
                }
            }
            os << "\n";
        }
    }
};

} // namespace graphlib

#endif
