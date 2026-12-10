/**
 * @file Diccionario.h
 * @brief Tabla hash genérica que asocia identificadores enteros con valores de tipo T.
 * @details Implementa direccionamiento abierto con sondeo lineal, estados de borrado
 *          (tombstones) y rehashing automático al superar el factor de carga 0.7 para
 *          sostener inserción, búsqueda y eliminación en O(1) promedio.
 */

#ifndef DICCIONARIO_H
#define DICCIONARIO_H

/**
 * @class Diccionario
 * @brief Tabla hash genérica indexada por clave entera.
 * @tparam T Tipo de valor asociado a cada identificador.
 */
template <typename T>
class Diccionario
{
private:
    enum Estado { LIBRE, OCUPADO, BORRADO };

    struct Entrada
    {
        int id;
        T valor;
        Estado estado;

        Entrada() : id(-1), valor(), estado(LIBRE) {}
    };

    Entrada *tabla;
    int capacidad;
    int elementosActivos;
    int tombstones;

    /** @brief Función de dispersión multiplicativa con avalancha de bits. */
    int funcionHash(int id, int cap) const
    {
        unsigned int hash = static_cast<unsigned int>(id);
        hash = ((hash >> 16) ^ hash) * 0x45d9f3b;
        hash = ((hash >> 16) ^ hash) * 0x45d9f3b;
        hash = (hash >> 16) ^ hash;
        return static_cast<int>(hash % static_cast<unsigned int>(cap));
    }

    /** @brief Inserta una entrada directamente durante un proceso de rehashing. */
    void insertarInterno(int id, const T &valor)
    {
        int indice = funcionHash(id, capacidad);
        while (tabla[indice].estado == OCUPADO)
        {
            indice = (indice + 1) % capacidad;
        }

        tabla[indice].id = id;
        tabla[indice].valor = valor;
        tabla[indice].estado = OCUPADO;
        elementosActivos++;
    }

    /** @brief Expande la tabla a 2*capacidad+1 y reinserta las entradas activas depurando tombstones. */
    void rehash()
    {
        const int antiguaCapacidad = capacidad;
        Entrada *antiguaTabla = tabla;

        capacidad = antiguaCapacidad * 2 + 1;
        tabla = new Entrada[capacidad];
        elementosActivos = 0;
        tombstones = 0;

        for (int i = 0; i < antiguaCapacidad; ++i)
        {
            if (antiguaTabla[i].estado == OCUPADO)
            {
                insertarInterno(antiguaTabla[i].id, antiguaTabla[i].valor);
            }
        }

        delete[] antiguaTabla;
    }

public:
    /**
     * @brief Construye una tabla hash vacía con capacidad inicial dada.
     * @param capacidadInicial Número inicial de cubetas (por defecto 503, primo).
     */
    explicit Diccionario(int capacidadInicial = 503)
        : tabla(nullptr),
          capacidad(capacidadInicial > 0 ? capacidadInicial : 503),
          elementosActivos(0),
          tombstones(0)
    {
        tabla = new Entrada[capacidad];
    }

    /** @brief Destructor que libera el arreglo interno de cubetas. */
    ~Diccionario()
    {
        delete[] tabla;
    }

    Diccionario(const Diccionario &) = delete;
    Diccionario &operator=(const Diccionario &) = delete;

    /**
     * @brief Inserta o actualiza el valor asociado a una clave entera en O(1) promedio.
     * @param id Clave entera única.
     * @param valor Valor a almacenar.
     */
    void insertar(int id, const T &valor)
    {
        int indice = funcionHash(id, capacidad);
        int primerTombstone = -1;

        while (tabla[indice].estado != LIBRE)
        {
            if (tabla[indice].estado == OCUPADO && tabla[indice].id == id)
            {
                tabla[indice].valor = valor;
                return;
            }

            if (tabla[indice].estado == BORRADO && primerTombstone == -1)
            {
                primerTombstone = indice;
            }
            indice = (indice + 1) % capacidad;
        }

        if (static_cast<float>(elementosActivos + tombstones + 1) / capacidad > 0.7f)
        {
            rehash();
            indice = funcionHash(id, capacidad);
            while (tabla[indice].estado == OCUPADO)
            {
                indice = (indice + 1) % capacidad;
            }
            primerTombstone = -1;
        }

        const int indiceInsercion = primerTombstone != -1 ? primerTombstone : indice;
        if (tabla[indiceInsercion].estado == BORRADO)
        {
            tombstones--;
        }

        tabla[indiceInsercion].id = id;
        tabla[indiceInsercion].valor = valor;
        tabla[indiceInsercion].estado = OCUPADO;
        elementosActivos++;
    }

    /**
     * @brief Busca una clave en la tabla hash en O(1) promedio.
     * @param id Clave entera a consultar.
     * @param salida Variable de salida donde se copia el valor encontrado.
     * @return true si la clave existe en el diccionario.
     */
    bool buscar(int id, T &salida) const
    {
        int indice = funcionHash(id, capacidad);
        const int inicio = indice;

        while (tabla[indice].estado != LIBRE)
        {
            if (tabla[indice].estado == OCUPADO && tabla[indice].id == id)
            {
                salida = tabla[indice].valor;
                return true;
            }
            indice = (indice + 1) % capacidad;
            if (indice == inicio)
            {
                break;
            }
        }
        return false;
    }

    /**
     * @brief Verifica si una clave está presente en la tabla hash en O(1) promedio.
     * @param id Clave entera a verificar.
     * @return true si existe una entrada activa con dicha clave.
     */
    bool contiene(int id) const
    {
        T valor;
        return buscar(id, valor);
    }

    /**
     * @brief Elimina una clave marcando su cubeta como BORRADO (tombstone) en O(1) promedio.
     * @param id Clave entera a eliminar.
     */
    void eliminar(int id)
    {
        int indice = funcionHash(id, capacidad);
        const int inicio = indice;

        while (tabla[indice].estado != LIBRE)
        {
            if (tabla[indice].estado == OCUPADO && tabla[indice].id == id)
            {
                tabla[indice].estado = BORRADO;
                tabla[indice].id = -1;
                tabla[indice].valor = T();
                elementosActivos--;
                tombstones++;
                return;
            }
            indice = (indice + 1) % capacidad;
            if (indice == inicio)
            {
                break;
            }
        }
    }

    /** @brief Reinicia todas las cubetas a estado LIBRE. */
    void vaciar()
    {
        delete[] tabla;
        tabla = new Entrada[capacidad];
        elementosActivos = 0;
        tombstones = 0;
    }

    /** @brief Devuelve la capacidad actual de cubetas de la tabla. */
    int getCapacidad() const { return capacidad; }

    /** @brief Devuelve la cantidad de elementos activos almacenados. */
    int getElementos() const { return elementosActivos; }
};

#endif
