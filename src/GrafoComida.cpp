/*
 * @file GrafoComida.cpp
 * @brief Implementación de los métodos de UnionFind y GrafoComida (Kruskal y Dijkstra).
 * @details Gestiona la construcción de la red de comidas y la resolución de caminos
 *          óptimos y árboles de expansión mínima para la simulación en SFML
 */

#include "GrafoComida.h"

/*
 * @brief Limpia los mapas internos de padres y rangos de la estructura Union-Find.
 */
void UnionFind::limpiar() {
    padre.clear();
    rango.clear();
}

/*
 * @brief Inicializa un nodo como su propio padre con rango cero.
 */
void UnionFind::hacerConjunto(int id) {
    if (padre.find(id) == padre.end()) {
        padre[id] = id;
        rango[id] = 0;
    }
}

/*
 * @brief Busca la raíz del componente conexo al que pertenece el identificador.
 */
int UnionFind::encontrar(int id) {
    if (padre[id] != id) {
        padre[id] = encontrar(padre[id]);
    }
    return padre[id];
}

/*
 * @brief Une dos componentes conexos según su rango para mantener el árbol balanceado.
 */
void UnionFind::unir(int idA, int idB) {
    int raizA = encontrar(idA);
    int raizB = encontrar(idB);

    if (raizA == raizB) {
        return;
    }

    if (rango[raizA] < rango[raizB]) {
        padre[raizA] = raizB;
    } else if (rango[raizA] > rango[raizB]) {
        padre[raizB] = raizA;
    } else {
        padre[raizB] = raizA;
        rango[raizA]++;
    }
}

/*
 * @brief Elimina toda la topología actual del grafo para una reconstrucción limpia.
 */
void GrafoComida::limpiar() {
    adyacencia.clear();
    aristas.clear();
    mst.clear();
}

/*
 * @brief Asegura que el identificador de comida exista en la lista de adyacencia.
 */
void GrafoComida::agregarNodo(int idComida) {
    if (adyacencia.find(idComida) == adyacencia.end()) {
        adyacencia[idComida] = std::vector<std::pair<int, float>>();
    }
}

/*
 * @brief Agrega una conexión bidireccional entre dos comidas evitando duplicados.
 */
void GrafoComida::agregarArista(int idOrigen, int idDestino, float peso) {
    if (idOrigen == idDestino) {
        return;
    }

    agregarNodo(idOrigen);
    agregarNodo(idDestino);

    // Evita registrar dos veces la misma arista no dirigida
    for (const auto &vecino : adyacencia[idOrigen]) {
        if (vecino.first == idDestino) {
            return;
        }
    }

    adyacencia[idOrigen].push_back({idDestino, peso});
    adyacencia[idDestino].push_back({idOrigen, peso});
    aristas.emplace_back(idOrigen, idDestino, peso);
}

/*
 * @brief Construye el Árbol de Expansión Mínima usando cola con prioridad y Union-Find.
 */
void GrafoComida::ejecutarKruskal() {
    mst.clear();

    if (adyacencia.empty() || aristas.empty()) {
        return;
    }

    UnionFind uf;
    for (const auto &par : adyacencia) {
        uf.hacerConjunto(par.first);
    }

    // Cola con prioridad mínima (Min-Heap) ordenada por el peso de cada arista
    std::priority_queue<AristaComida, std::vector<AristaComida>, std::greater<AristaComida>> colaPrioridad;
    for (const AristaComida &arista : aristas) {
        colaPrioridad.push(arista);
    }

    const size_t maxAristasMST = adyacencia.size() - 1;

    while (!colaPrioridad.empty() && mst.size() < maxAristasMST) {
        AristaComida actual = colaPrioridad.top();
        colaPrioridad.pop();

        // Si pertenecen a conjuntos distintos, no se forma ciclo
        if (uf.encontrar(actual.origen) != uf.encontrar(actual.destino)) {
            uf.unir(actual.origen, actual.destino);
            mst.push_back(actual);
        }
    }
}

/*
 * @brief Encuentra la secuencia de nodos de menor costo desde idOrigen hasta idDestino.
 */
std::vector<int> GrafoComida::dijkstra(int idOrigen, int idDestino) const {
    std::vector<int> camino;

    if (adyacencia.find(idOrigen) == adyacencia.end() ||
        adyacencia.find(idDestino) == adyacencia.end()) {
        return camino;
    }

    if (idOrigen == idDestino) {
        camino.push_back(idOrigen);
        return camino;
    }

    using ParDistancia = std::pair<float, int>;
    std::priority_queue<ParDistancia, std::vector<ParDistancia>, std::greater<ParDistancia>> colaPrioridad;
    std::unordered_map<int, float> distancias;
    std::unordered_map<int, int> previo;

    const float infinito = std::numeric_limits<float>::max();
    for (const auto &par : adyacencia) {
        distancias[par.first] = infinito;
    }

    distancias[idOrigen] = 0.0f;
    colaPrioridad.push({0.0f, idOrigen});

    while (!colaPrioridad.empty()) {
        float distActual = colaPrioridad.top().first;
        int nodoActual = colaPrioridad.top().second;
        colaPrioridad.pop();

        if (nodoActual == idDestino) {
            break;
        }

        if (distActual > distancias[nodoActual]) {
            continue;
        }

        const auto itVecinos = adyacencia.find(nodoActual);
        if (itVecinos == adyacencia.end()) {
            continue;
        }

        for (const auto &vecino : itVecinos->second) {
            int idVecino = vecino.first;
            float pesoArista = vecino.second;
            float nuevaDist = distActual + pesoArista;

            if (nuevaDist < distancias[idVecino]) {
                distancias[idVecino] = nuevaDist;
                previo[idVecino] = nodoActual;
                colaPrioridad.push({nuevaDist, idVecino});
            }
        }
    }

    // Si no se alcanzó el destino, retorna camino vacío
    if (distancias[idDestino] == infinito) {
        return camino;
    }

    // Reconstruye el camino desde el destino hacia el origen
    int paso = idDestino;
    while (paso != idOrigen) {
        camino.push_back(paso);
        paso = previo[paso];
    }
    camino.push_back(idOrigen);

    std::reverse(camino.begin(), camino.end());
    return camino;
}

/*
 * @brief Retorna la referencia constante al vector de aristas del MST calculado.
 */
const std::vector<AristaComida> &GrafoComida::obtenerMST() const {
    return mst;
}