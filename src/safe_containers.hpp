#ifndef SAFE_CONTAINERS_HPP
#define SAFE_CONTAINERS_HPP

#include <cmath>
#include <cstddef>
#include <limits>
#include <new>
#include <stdexcept>
#include <string>

namespace graphlib {

constexpr double INF_WEIGHT = std::numeric_limits<double>::infinity();
constexpr size_t MAX_SAFE_CAPACITY = 1000000;

// Suma segura de pesos: evita overflow numerico y valores NaN
inline bool safeAddWeight(double a, double b, double& out) {
    if (std::isnan(a) || std::isnan(b) || std::isinf(a) || std::isinf(b)) {
        return false;
    }
    constexpr double MAX_D = std::numeric_limits<double>::max();
    if (b > 0.0 && a > MAX_D - b) return false;
    if (b < 0.0 && a < -MAX_D - b) return false;
    out = a + b;
    return std::isfinite(out);
}

// Arreglo dinamico seguro (reemplaza std::vector con proteccion de memoria e indices)
template <typename T>
class SafeArray {
private:
    T* data_;
    size_t size_;
    size_t capacity_;

    bool grow(size_t minCapacity) {
        if (minCapacity > MAX_SAFE_CAPACITY) return false;
        size_t newCap = (capacity_ == 0) ? 8 : capacity_;
        while (newCap < minCapacity) {
            if (newCap > MAX_SAFE_CAPACITY / 2) {
                newCap = MAX_SAFE_CAPACITY;
                break;
            }
            newCap *= 2;
        }
        T* newData = new (std::nothrow) T[newCap];
        if (!newData) return false;

        for (size_t i = 0; i < size_; ++i) {
            newData[i] = data_[i];
        }
        delete[] data_;
        data_ = newData;
        capacity_ = newCap;
        return true;
    }

public:
    SafeArray() : data_(nullptr), size_(0), capacity_(0) {}

    SafeArray(const SafeArray& other) : data_(nullptr), size_(0), capacity_(0) {
        if (other.size_ > 0 && grow(other.size_)) {
            for (size_t i = 0; i < other.size_; ++i) {
                data_[i] = other.data_[i];
            }
            size_ = other.size_;
        }
    }

    SafeArray& operator=(const SafeArray& other) {
        if (this == &other) return *this;
        clear();
        if (other.size_ > 0 && grow(other.size_)) {
            for (size_t i = 0; i < other.size_; ++i) {
                data_[i] = other.data_[i];
            }
            size_ = other.size_;
        }
        return *this;
    }

    ~SafeArray() {
        delete[] data_;
        data_ = nullptr;
        size_ = 0;
        capacity_ = 0;
    }

    bool pushBack(const T& value) {
        if (size_ >= capacity_) {
            if (!grow(size_ + 1)) return false;
        }
        data_[size_++] = value;
        return true;
    }

    bool tryGet(size_t index, T& outValue) const {
        if (index >= size_) return false;
        outValue = data_[index];
        return true;
    }

    T& at(size_t index) {
        if (index >= size_) {
            throw std::out_of_range("SafeArray: indice fuera de rango");
        }
        return data_[index];
    }

    const T& at(size_t index) const {
        if (index >= size_) {
            throw std::out_of_range("SafeArray: indice fuera de rango");
        }
        return data_[index];
    }

    void reverse() {
        for (size_t i = 0; i < size_ / 2; ++i) {
            T temp = data_[i];
            data_[i] = data_[size_ - 1 - i];
            data_[size_ - 1 - i] = temp;
        }
    }

    size_t size() const { return size_; }
    bool isEmpty() const { return size_ == 0; }

    void clear() {
        delete[] data_;
        data_ = nullptr;
        size_ = 0;
        capacity_ = 0;
    }
};

// Cola enlazada dinamica segura (para BFS y algoritmo de Kahn)
template <typename T>
class SafeQueue {
private:
    struct Node {
        T value;
        Node* next;
        Node(const T& v) : value(v), next(nullptr) {}
    };

    Node* front_;
    Node* rear_;
    size_t size_;

public:
    SafeQueue() : front_(nullptr), rear_(nullptr), size_(0) {}

    SafeQueue(const SafeQueue& other) : front_(nullptr), rear_(nullptr), size_(0) {
        for (Node* curr = other.front_; curr != nullptr; curr = curr->next) {
            push(curr->value);
        }
    }

    SafeQueue& operator=(const SafeQueue& other) {
        if (this == &other) return *this;
        clear();
        for (Node* curr = other.front_; curr != nullptr; curr = curr->next) {
            push(curr->value);
        }
        return *this;
    }

    ~SafeQueue() { clear(); }

    bool push(const T& value) {
        Node* node = new (std::nothrow) Node(value);
        if (!node) return false;
        if (!rear_) {
            front_ = rear_ = node;
        } else {
            rear_->next = node;
            rear_ = node;
        }
        ++size_;
        return true;
    }

    bool pop(T& outValue) {
        if (!front_) return false;
        Node* temp = front_;
        outValue = temp->value;
        front_ = front_->next;
        if (!front_) rear_ = nullptr;
        delete temp;
        --size_;
        return true;
    }

    bool isEmpty() const { return front_ == nullptr; }
    size_t size() const { return size_; }

    void clear() {
        while (front_) {
            Node* temp = front_;
            front_ = front_->next;
            delete temp;
        }
        rear_ = nullptr;
        size_ = 0;
    }
};

// Pila enlazada dinamica segura (para DFS iterativo sin riesgo de stack overflow)
template <typename T>
class SafeStack {
private:
    struct Node {
        T value;
        Node* next;
        Node(const T& v, Node* n) : value(v), next(n) {}
    };

    Node* top_;
    size_t size_;

public:
    SafeStack() : top_(nullptr), size_(0) {}

    SafeStack(const SafeStack& other) : top_(nullptr), size_(0) {
        SafeArray<T> temp;
        for (Node* curr = other.top_; curr != nullptr; curr = curr->next) {
            temp.pushBack(curr->value);
        }
        for (size_t i = temp.size(); i > 0; --i) {
            push(temp.at(i - 1));
        }
    }

    SafeStack& operator=(const SafeStack& other) {
        if (this == &other) return *this;
        clear();
        SafeArray<T> temp;
        for (Node* curr = other.top_; curr != nullptr; curr = curr->next) {
            temp.pushBack(curr->value);
        }
        for (size_t i = temp.size(); i > 0; --i) {
            push(temp.at(i - 1));
        }
        return *this;
    }

    ~SafeStack() { clear(); }

    bool push(const T& value) {
        Node* node = new (std::nothrow) Node(value, top_);
        if (!node) return false;
        top_ = node;
        ++size_;
        return true;
    }

    bool pop(T& outValue) {
        if (!top_) return false;
        Node* temp = top_;
        outValue = temp->value;
        top_ = top_->next;
        delete temp;
        --size_;
        return true;
    }

    bool isEmpty() const { return top_ == nullptr; }
    size_t size() const { return size_; }

    void clear() {
        while (top_) {
            Node* temp = top_;
            top_ = top_->next;
            delete temp;
        }
        size_ = 0;
    }
};

// Resultado seguro para consultas de camino mas corto
template <typename T>
struct PathResult {
    bool found;
    double totalCost;
    SafeArray<T> path;
    std::string message;

    PathResult() : found(false), totalCost(INF_WEIGHT), message("") {}
};

} // namespace graphlib

#endif
