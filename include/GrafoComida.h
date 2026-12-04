/*
 * @file GrafoComida.h
 * @brief Implementación de un Grafo Ponderado no dirigido para las comidas activas.
 * @details Indexa las comidas mediante sus identificadores únicos (idComida) para evitar
 *          punteros colgantes tras un Swap & Pop, permitiendo calcular el Árbol de
 *          Expansión Mínima con Kruskal y las rutas más cortas con Dijkstra.
 */

#ifndef GRAFO_COMIDA_H
#define GRAFO_COMIDA_H

#include <algorithm>
#include <functional>
#include <limits>
#include <queue>
#include <unordered_map>
#include <utility>
#include <vector>

/*
 * @struct AristaComida
 * @brief Representa una conexión ponderada entre dos comidas cercanas en el mapa.
 * @details Almacena los IDs de origen y destino junto con el peso de la arista,
 *          sobrecargando el operador '>' para ordenarse en una cola con prioridad mínima.
 */
struct AristaComida {
    int origen;
    int destino;
    float peso;

    AristaComida() : origen(-1), destino(-1), peso(0.0f) {}
    AristaComida(int _origen, int _destino, float _peso)
        : origen(_origen), destino(_destino), peso(_peso) {}

    /*
     * @brief Compara el peso de dos aristas para construir un Min-Heap.
     */
    bool operator>(const AristaComida &otra) const {
        return peso > otra.peso;
    }
};

/*
 * @class UnionFind
 * @brief Estructura de Conjuntos Disjuntos (Disjoint Set) para detectar ciclos en Kruskal.
 * @details Utiliza tablas hash indexadas por idComida para soportar identificadores
 *          dinámicos no consecutivos con compresión de caminos y unión por rango.
 */
class UnionFind {
private:
    std::unordered_map<int, int> padre;
    std::unordered_map<int, int> rango;

public:
    /*
     * @brief Reinicia todos los conjuntos disjuntos registrados.
     */
    void limpiar();

    /*
     * @brief Crea un conjunto individual para un nuevo identificador de comida.
     */
    void hacerConjunto(int id);

    /*
     * @brief Encuentra el representante raíz del conjunto aplicando compresión de caminos.
     */
    int encontrar(int id);

    /*
     * @brief Fusiona dos conjuntos disjuntos si pertenecen a componentes diferentes.
     */
    void unir(int idA, int idB);
};

/*
 * @class GrafoComida
 * @brief Grafo no dirigido ponderado que modela la red de abastecimiento entre comidas.
 * @details Mantiene una lista de adyacencia por ID y provee los algoritmos de Kruskal
 *          (para trazar senderos mínimos sin ciclos) y Dijkstra (para navegación óptima).
 */
class GrafoComida {
private:
    std::unordered_map<int, std::vector<std::pair<int, float>>> adyacencia;
    std::vector<AristaComida> aristas;
    std::vector<AristaComida> mst;

public:
    GrafoComida() = default;
    ~GrafoComida() = default;

    /*
     * @brief Vacía los nodos, las aristas y el Árbol de Expansión Mínima almacenado.
     */
    void limpiar();

    /*
     * @brief Registra una comida activa como vértice dentro del grafo.
     */
    void agregarNodo(int idComida);

    /*
     * @brief Conecta dos comidas mediante una arista no dirigida con un peso dado.
     */
    void agregarArista(int idOrigen, int idDestino, float peso);

    /*
     * @brief Calcula el Árbol de Expansión Mínima (MST) mediante el algoritmo de Kruskal.
     * @details Ordena todas las aristas en una cola con prioridad mínima y las une
     *          usando Union-Find descartando aquellas que formen ciclos.
     */
    void ejecutarKruskal();

    /*
     * @brief Calcula el camino de menor costo entre dos comidas usando el algoritmo de Dijkstra.
     * @return Vector ordenado con los IDs de las comidas desde idOrigen hasta idDestino.
     */
    std::vector<int> dijkstra(int idOrigen, int idDestino) const;

    /*
     * @brief Devuelve las aristas seleccionadas del Árbol de Expansión Mínima actual.
     */
    const std::vector<AristaComida> &obtenerMST() const;
};

#endif