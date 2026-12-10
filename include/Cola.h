/**
 * @file Cola.h
 * @brief Cola genérica con filosofía FIFO implementada mediante lista simplemente enlazada.
 * @details Mantiene punteros directos a cabeza y último nodo para garantizar
 *          inserción al final, consulta del frente y extracción en O(1) estricto.
 */

#ifndef COLA_H
#define COLA_H

/**
 * @class Cola
 * @brief Estructura lineal genérica que opera bajo la filosofía FIFO (First-In, First-Out).
 * @tparam T Tipo de dato almacenado en cada nodo de la cola.
 */
template <typename T>
class Cola
{
private:
    struct NodoLista
    {
        T dato;
        NodoLista *sig;

        explicit NodoLista(const T &valor) : dato(valor), sig(nullptr) {}
    };

    NodoLista *cabeza;
    NodoLista *ultimo;
    int N;

public:
    /** @brief Construye una cola vacía. */
    Cola() : cabeza(nullptr), ultimo(nullptr), N(0) {}

    /** @brief Destructor que libera todos los nodos enlazados. */
    ~Cola()
    {
        vaciar();
    }

    Cola(const Cola &) = delete;
    Cola &operator=(const Cola &) = delete;

    /** @brief Indica si la cola no contiene elementos. */
    bool esvacia() const { return cabeza == nullptr; }

    /** @brief Retorna la cantidad de elementos actualmente encolados. */
    int longitud() const { return N; }

    /**
     * @brief Inserta un nuevo elemento al final de la cola en O(1).
     * @param dato Valor a encolar.
     */
    void insertar_al_ultimo(const T &dato)
    {
        NodoLista *nuevo = new NodoLista(dato);
        if (esvacia())
        {
            cabeza = nuevo;
            ultimo = nuevo;
        }
        else
        {
            ultimo->sig = nuevo;
            ultimo = nuevo;
        }
        ++N;
    }

    /**
     * @brief Consulta el elemento al frente de la cola sin extraerlo en O(1).
     * @param salida Variable donde se copia el elemento frontal.
     * @return true si la cola tenía al menos un elemento.
     */
    bool ver_primero(T &salida) const
    {
        if (esvacia())
        {
            return false;
        }
        salida = cabeza->dato;
        return true;
    }

    /**
     * @brief Extrae y devuelve el elemento al frente de la cola en O(1).
     * @param salida Variable donde se copia el elemento extraído.
     * @return true si se logró desencolar un elemento.
     */
    bool eliminar_primero(T &salida)
    {
        if (esvacia())
        {
            return false;
        }

        NodoLista *aux = cabeza;
        salida = aux->dato;
        cabeza = cabeza->sig;
        if (cabeza == nullptr)
        {
            ultimo = nullptr;
        }
        delete aux;
        --N;
        return true;
    }

    /**
     * @brief Descarta el elemento al frente de la cola en O(1).
     * @return true si existía un elemento que eliminar.
     */
    bool eliminar_primero()
    {
        if (esvacia())
        {
            return false;
        }

        NodoLista *aux = cabeza;
        cabeza = cabeza->sig;
        if (cabeza == nullptr)
        {
            ultimo = nullptr;
        }
        delete aux;
        --N;
        return true;
    }

    /**
     * @brief Elimina la primera ocurrencia de un valor específico mediante recorrido lineal O(n).
     * @param dato Valor a buscar y retirar de la cola.
     * @return true si el elemento fue encontrado y eliminado.
     */
    bool eliminar(const T &dato)
    {
        NodoLista *anterior = nullptr;
        NodoLista *actual = cabeza;
        while (actual != nullptr)
        {
            if (actual->dato == dato)
            {
                if (anterior == nullptr)
                {
                    cabeza = actual->sig;
                }
                else
                {
                    anterior->sig = actual->sig;
                }
                if (actual == ultimo)
                {
                    ultimo = anterior;
                }
                delete actual;
                --N;
                return true;
            }
            anterior = actual;
            actual = actual->sig;
        }
        return false;
    }

    /** @brief Libera todos los nodos dejando la cola vacía. */
    void vaciar()
    {
        while (eliminar_primero())
        {
        }
    }
};

#endif
