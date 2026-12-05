#ifndef GRAPH_LIST_HPP
#define GRAPH_LIST_HPP

#include <cmath>
#include <cstddef>
#include <iostream>
#include <new>
#include <string>
#include "safe_containers.hpp"

namespace graphlib {

template <typename T>
class GraphList {
private:
    struct EdgeNode {
        size_t destIndex;
        double weight;
        EdgeNode* next;
        EdgeNode(size_t d, double w, EdgeNode* n) : destIndex(d), weight(w), next(n) {}
    };

    T* vertices_;
    EdgeNode** adjLists_;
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

    bool ensureCapacity(size_t minCap) {
        if (minCap <= capacity_) return true;
        if (minCap > MAX_SAFE_CAPACITY) return false;

        size_t newCap = (capacity_ == 0) ? 8 : capacity_;
        while (newCap < minCap) {
            if (newCap > MAX_SAFE_CAPACITY / 2) {
                newCap = MAX_SAFE_CAPACITY;
                break;
            }
            newCap *= 2;
        }

        T* newVerts = new (std::nothrow) T[newCap];
        EdgeNode** newAdj = new (std::nothrow) EdgeNode*[newCap];
        if (!newVerts || !newAdj) {
            delete[] newVerts;
            delete[] newAdj;
            return false;
        }

        for (size_t i = 0; i < vertexCount_; ++i) {
            newVerts[i] = vertices_[i];
            newAdj[i] = adjLists_[i];
        }
        for (size_t i = vertexCount_; i < newCap; ++i) {
            newAdj[i] = nullptr;
        }

        delete[] vertices_;
        delete[] adjLists_;
        vertices_ = newVerts;
        adjLists_ = newAdj;
        capacity_ = newCap;
        return true;
    }

    bool addSingleEdge(size_t u, size_t v, double weight) {
        for (EdgeNode* curr = adjLists_[u]; curr != nullptr; curr = curr->next) {
            if (curr->destIndex == v) {
                curr->weight = weight; // Actualiza peso si la arista ya existe
                return true;
            }
        }
        EdgeNode* node = new (std::nothrow) EdgeNode(v, weight, adjLists_[u]);
        if (!node) return false;
        adjLists_[u] = node;
        return true;
    }

    bool removeSingleEdge(size_t u, size_t v) {
        EdgeNode* curr = adjLists_[u];
        EdgeNode* prev = nullptr;
        while (curr) {
            if (curr->destIndex == v) {
                if (prev) prev->next = curr->next;
                else adjLists_[u] = curr->next;
                delete curr;
                return true;
            }
            prev = curr;
            curr = curr->next;
        }
        return false;
    }

    void copyFrom(const GraphList& other) {
        directed_ = other.directed_;
        if (other.vertexCount_ == 0) return;
        if (!ensureCapacity(other.vertexCount_)) return;

        for (size_t i = 0; i < other.vertexCount_; ++i) {
            vertices_[i] = other.vertices_[i];
            adjLists_[i] = nullptr;
        }
        vertexCount_ = other.vertexCount_;

        for (size_t i = 0; i < other.vertexCount_; ++i) {
            EdgeNode* tail = nullptr;
            for (EdgeNode* curr = other.adjLists_[i]; curr != nullptr; curr = curr->next) {
                EdgeNode* clone = new (std::nothrow) EdgeNode(curr->destIndex, curr->weight, nullptr);
                if (!clone) {
                    clear();
                    return;
                }
                if (!adjLists_[i]) {
                    adjLists_[i] = tail = clone;
                } else {
                    tail->next = clone;
                    tail = clone;
                }
            }
        }
    }

public:
    explicit GraphList(bool directed = false)
        : vertices_(nullptr), adjLists_(nullptr), vertexCount_(0), capacity_(0), directed_(directed) {}

    GraphList(const GraphList& other)
        : vertices_(nullptr), adjLists_(nullptr), vertexCount_(0), capacity_(0), directed_(other.directed_) {
        copyFrom(other);
    }

    GraphList& operator=(const GraphList& other) {
        if (this == &other) return *this;
        clear();
        copyFrom(other);
        return *this;
    }

    ~GraphList() { clear(); }

    void clear() {
        if (adjLists_) {
            for (size_t i = 0; i < vertexCount_; ++i) {
                EdgeNode* curr = adjLists_[i];
                while (curr) {
                    EdgeNode* temp = curr;
                    curr = curr->next;
                    delete temp;
                }
            }
        }
        delete[] adjLists_;
        delete[] vertices_;
        adjLists_ = nullptr;
        vertices_ = nullptr;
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
            for (EdgeNode* curr = adjLists_[i]; curr != nullptr; curr = curr->next) {
                ++total;
                if (curr->destIndex == i) ++selfLoops;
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
        adjLists_[vertexCount_] = nullptr;
        ++vertexCount_;
        return true;
    }

    bool removeVertex(const T& value) {
        size_t idx = 0;
        if (!findIndex(value, idx)) return false;

        // 1. Liberar todas las aristas salientes del vertice a eliminar
        EdgeNode* curr = adjLists_[idx];
        while (curr) {
            EdgeNode* temp = curr;
            curr = curr->next;
            delete temp;
        }

        // 2. Eliminar referencias al vertice y reajustar indices mayores a idx
        for (size_t i = 0; i < vertexCount_; ++i) {
            if (i == idx) continue;
            EdgeNode* node = adjLists_[i];
            EdgeNode* prev = nullptr;
            while (node) {
                if (node->destIndex == idx) {
                    EdgeNode* toDelete = node;
                    node = node->next;
                    if (prev) prev->next = node;
                    else adjLists_[i] = node;
                    delete toDelete;
                } else {
                    if (node->destIndex > idx) {
                        --node->destIndex;
                    }
                    prev = node;
                    node = node->next;
                }
            }
        }

        // 3. Desplazar arreglos internos
        for (size_t i = idx; i + 1 < vertexCount_; ++i) {
            vertices_[i] = vertices_[i + 1];
            adjLists_[i] = adjLists_[i + 1];
        }
        adjLists_[vertexCount_ - 1] = nullptr;
        --vertexCount_;
        return true;
    }

    bool addEdge(const T& from, const T& to, double weight = 1.0) {
        if (!std::isfinite(weight)) return false;
        size_t u = 0, v = 0;
        if (!findIndex(from, u) || !findIndex(to, v)) return false;

        if (!addSingleEdge(u, v, weight)) return false;
        if (!directed_ && u != v) {
            if (!addSingleEdge(v, u, weight)) {
                removeSingleEdge(u, v);
                return false;
            }
        }
        return true;
    }

    bool removeEdge(const T& from, const T& to) {
        size_t u = 0, v = 0;
        if (!findIndex(from, u) || !findIndex(to, v)) return false;
        bool removed = removeSingleEdge(u, v);
        if (!directed_ && u != v) {
            removed = removeSingleEdge(v, u) || removed;
        }
        return removed;
    }

    bool hasEdge(const T& from, const T& to) const {
        double dummy = 0.0;
        return getEdgeWeight(from, to, dummy);
    }

    bool getEdgeWeight(const T& from, const T& to, double& outWeight) const {
        size_t u = 0, v = 0;
        if (!findIndex(from, u) || !findIndex(to, v)) return false;
        for (EdgeNode* curr = adjLists_[u]; curr != nullptr; curr = curr->next) {
            if (curr->destIndex == v) {
                outWeight = curr->weight;
                return true;
            }
        }
        return false;
    }

    int getOutDegree(const T& value) const {
        size_t idx = 0;
        if (!findIndex(value, idx)) return -1;
        int deg = 0;
        for (EdgeNode* curr = adjLists_[idx]; curr != nullptr; curr = curr->next) {
            ++deg;
        }
        return deg;
    }

    int getInDegree(const T& value) const {
        size_t idx = 0;
        if (!findIndex(value, idx)) return -1;
        int deg = 0;
        for (size_t i = 0; i < vertexCount_; ++i) {
            for (EdgeNode* curr = adjLists_[i]; curr != nullptr; curr = curr->next) {
                if (curr->destIndex == idx) ++deg;
            }
        }
        return deg;
    }

    SafeArray<T> getNeighbors(const T& value) const {
        SafeArray<T> neighbors;
        size_t idx = 0;
        if (!findIndex(value, idx)) return neighbors;
        for (EdgeNode* curr = adjLists_[idx]; curr != nullptr; curr = curr->next) {
            neighbors.pushBack(vertices_[curr->destIndex]);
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
            for (EdgeNode* curr = adjLists_[u]; curr != nullptr; curr = curr->next) {
                if (!visited[curr->destIndex]) {
                    visited[curr->destIndex] = true;
                    q.push(curr->destIndex);
                }
            }
        }

        delete[] visited;
        return order;
    }

    // Recorrido en Profundidad (DFS iterativo, inmune a stack overflow)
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

            for (EdgeNode* curr = adjLists_[u]; curr != nullptr; curr = curr->next) {
                if (!visited[curr->destIndex]) {
                    st.push(curr->destIndex);
                }
            }
        }

        delete[] visited;
        return order;
    }

    // Camino mas corto en cantidad de aristas (BFS)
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
            for (EdgeNode* curr = adjLists_[u]; curr != nullptr; curr = curr->next) {
                if (!visited[curr->destIndex]) {
                    visited[curr->destIndex] = true;
                    parent[curr->destIndex] = u;
                    q.push(curr->destIndex);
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

    // Camino mas corto ponderado (Dijkstra con proteccion contra pesos negativos y overflow)
    PathResult<T> shortestPathDijkstra(const T& start, const T& end) const {
        PathResult<T> res;
        size_t s = 0, t = 0;
        if (!findIndex(start, s) || !findIndex(end, t)) {
            res.message = "Error: nodo de origen o destino no existe en el grafo.";
            return res;
        }

        // Verificar pesos negativos antes de ejecutar Dijkstra
        for (size_t i = 0; i < vertexCount_; ++i) {
            for (EdgeNode* curr = adjLists_[i]; curr != nullptr; curr = curr->next) {
                if (curr->weight < 0.0) {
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

            for (EdgeNode* curr = adjLists_[u]; curr != nullptr; curr = curr->next) {
                size_t v = curr->destIndex;
                if (visited[v]) continue;
                double candidateDist = 0.0;
                if (safeAddWeight(dist[u], curr->weight, candidateDist) && candidateDist < dist[v]) {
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

    // Verifica si el grafo es conexo (en dirigidos evalua conectividad debil)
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
            for (EdgeNode* curr = adjLists_[u]; curr != nullptr; curr = curr->next) {
                if (!visited[curr->destIndex]) {
                    visited[curr->destIndex] = true;
                    q.push(curr->destIndex);
                }
            }
            if (directed_) {
                for (size_t i = 0; i < vertexCount_; ++i) {
                    if (visited[i]) continue;
                    for (EdgeNode* curr = adjLists_[i]; curr != nullptr; curr = curr->next) {
                        if (curr->destIndex == u) {
                            visited[i] = true;
                            q.push(i);
                            break;
                        }
                    }
                }
            }
        }

        delete[] visited;
        return reached == vertexCount_;
    }

    // Detecta ciclos de forma iterativa (Kahn para dirigidos, BFS con padres para no dirigidos)
    bool hasCycle() const {
        if (vertexCount_ == 0) return false;

        if (directed_) {
            size_t* inDeg = new (std::nothrow) size_t[vertexCount_];
            if (!inDeg) return false;
            for (size_t i = 0; i < vertexCount_; ++i) inDeg[i] = 0;

            for (size_t i = 0; i < vertexCount_; ++i) {
                for (EdgeNode* curr = adjLists_[i]; curr != nullptr; curr = curr->next) {
                    ++inDeg[curr->destIndex];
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
                for (EdgeNode* curr = adjLists_[u]; curr != nullptr; curr = curr->next) {
                    if (--inDeg[curr->destIndex] == 0) {
                        q.push(curr->destIndex);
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
                    for (EdgeNode* curr = adjLists_[u]; curr != nullptr; curr = curr->next) {
                        size_t v = curr->destIndex;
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
        os << "=== Grafo (Lista de Adyacencia - "
           << (directed_ ? "Dirigido" : "No Dirigido") << ") ===\n";
        if (vertexCount_ == 0) {
            os << "[Grafo vacio]\n";
            return;
        }
        for (size_t i = 0; i < vertexCount_; ++i) {
            os << "  " << vertices_[i] << " -> ";
            EdgeNode* curr = adjLists_[i];
            if (!curr) {
                os << "(sin aristas)";
            }
            while (curr) {
                os << "[" << vertices_[curr->destIndex] << " | peso: " << curr->weight << "]";
                if (curr->next) os << " -> ";
                curr = curr->next;
            }
            os << "\n";
        }
    }
};

} // namespace graphlib

#endif
