/**
 * @file Grafo.h
 * @brief Grafo ponderado no dirigido para el mapa galáctico de 8 exoplanetas en ERIDANI.
 * @details Emplea ArregloDinamico para sus listas de adyacencia e implementa el algoritmo
 *          de Dijkstra para calcular la ruta de menor consumo de biocombustible.
 */

#ifndef GRAFO_H
#define GRAFO_H

#include <algorithm>
#include <limits>
#include <string>
#include <vector>
#include "ArregloDinamico.h"

/**
 * @enum ObstaculoRuta
 * @brief Clasificación de peligros espaciales presentes en una ruta interestelar.
 */
enum class ObstaculoRuta
{
    Despejado,
    Meteoritos,
    AgujeroNegro,
    NebulosaRadiacion,
    TormentaSolar
};

/**
 * @brief Devuelve el nombre legible del obstáculo espacial de una ruta.
 * @param obs Tipo de obstáculo.
 * @return Cadena descriptiva para la interfaz de mapa.
 */
inline std::string nombreObstaculo(ObstaculoRuta obs)
{
    switch (obs)
    {
    case ObstaculoRuta::Despejado:         return "Ruta despejada";
    case ObstaculoRuta::Meteoritos:        return "Campo de Meteoritos";
    case ObstaculoRuta::AgujeroNegro:      return "Desvío: Agujero Negro";
    case ObstaculoRuta::NebulosaRadiacion: return "Nebulosa Radiactiva";
    case ObstaculoRuta::TormentaSolar:     return "Tormenta Solar";
    default:                               return "Desconocido";
    }
}

/**
 * @struct AristaRuta
 * @brief Representa una arista ponderada entre dos planetas del mapa galáctico.
 */
struct AristaRuta
{
    int destino = -1;
    int costoCombustible = 0;
    ObstaculoRuta obstaculo = ObstaculoRuta::Despejado;
    float curvatura = 0.0f;
};

/**
 * @struct ResultadoDijkstra
 * @brief Resultado del cálculo de camino mínimo entre dos planetas.
 */
struct ResultadoDijkstra
{
    bool alcanzable = false;
    int costoTotal = 0;
    std::vector<int> camino;
};

/**
 * @class GrafoPlanetas
 * @brief Grafo no dirigido ponderado con listas de adyacencia sobre ArregloDinamico.
 */
class GrafoPlanetas
{
public:
    static constexpr int MAX_PLANETAS = 8;

    /** @brief Inicializa el grafo con MAX_PLANETAS vértices sin aristas. */
    GrafoPlanetas() : numNodos_(MAX_PLANETAS) {}

    /** @brief Elimina todas las aristas de las listas de adyacencia. */
    void limpiar()
    {
        for (int i = 0; i < MAX_PLANETAS; ++i)
            adyacencia_[i].vaciar();
    }

    /** @brief Retorna la cantidad de vértices (planetas) del grafo. */
    int cantidadNodos() const { return numNodos_; }

    /**
     * @brief Agrega una ruta bidireccional ponderada entre dos planetas.
     * @param u Índice del planeta origen.
     * @param v Índice del planeta destino.
     * @param costoCombustible Peso de la arista en unidades de biocombustible.
     * @param obstaculo Tipo de peligro espacial en la ruta.
     * @param curvatura Desplazamiento curvo para su representación gráfica.
     */
    void agregarAristaBidireccional(int u, int v, int costoCombustible,
                                    ObstaculoRuta obstaculo = ObstaculoRuta::Despejado,
                                    float curvatura = 0.0f)
    {
        if (u < 0 || u >= numNodos_ || v < 0 || v >= numNodos_ || u == v)
            return;

        AristaRuta ida{v, costoCombustible, obstaculo, curvatura};
        AristaRuta vuelta{u, costoCombustible, obstaculo, -curvatura};
        adyacencia_[u].generar(ida);
        adyacencia_[v].generar(vuelta);
    }

    /**
     * @brief Retorna la lista de adyacencia del planeta indicado en O(1).
     * @param u Índice del planeta.
     * @return Referencia constante al ArregloDinamico de rutas vecinas.
     */
    const ArregloDinamico<AristaRuta>& vecinosDe(int u) const
    {
        return adyacencia_[u];
    }

    /**
     * @brief Busca una arista directa entre los planetas u y v.
     * @param u Planeta origen.
     * @param v Planeta destino.
     * @param salida Estructura donde se copia la arista si existe.
     * @return true si existe conexión directa entre u y v.
     */
    bool obtenerArista(int u, int v, AristaRuta& salida) const
    {
        if (u < 0 || u >= numNodos_ || v < 0 || v >= numNodos_)
            return false;

        for (int i = 0; i < adyacencia_[u].longitud(); ++i)
        {
            const AristaRuta a = adyacencia_[u].obtener(i);
            if (a.destino == v)
            {
                salida = a;
                return true;
            }
        }
        return false;
    }

    /**
     * @brief Ejecuta el algoritmo de Dijkstra para hallar la ruta de menor consumo de combustible.
     * @param origen Índice del planeta de partida.
     * @param destino Índice del planeta objetivo.
     * @return ResultadoDijkstra con alcanzabilidad, costo mínimo y secuencia de vértices.
     */
    ResultadoDijkstra dijkstra(int origen, int destino) const
    {
        ResultadoDijkstra res;
        if (origen < 0 || origen >= numNodos_ || destino < 0 || destino >= numNodos_)
            return res;

        constexpr int INF = std::numeric_limits<int>::max() / 4;
        int dist[MAX_PLANETAS];
        int previo[MAX_PLANETAS];
        bool visitado[MAX_PLANETAS];

        for (int i = 0; i < numNodos_; ++i)
        {
            dist[i] = INF;
            previo[i] = -1;
            visitado[i] = false;
        }

        dist[origen] = 0;

        for (int paso = 0; paso < numNodos_; ++paso)
        {
            int u = -1;
            int mejorDist = INF;
            for (int i = 0; i < numNodos_; ++i)
            {
                if (!visitado[i] && dist[i] < mejorDist)
                {
                    mejorDist = dist[i];
                    u = i;
                }
            }

            if (u == -1)
                break;

            visitado[u] = true;
            if (u == destino)
                break;

            for (int i = 0; i < adyacencia_[u].longitud(); ++i)
            {
                const AristaRuta arista = adyacencia_[u].obtener(i);
                const int v = arista.destino;
                if (!visitado[v] && dist[u] + arista.costoCombustible < dist[v])
                {
                    dist[v] = dist[u] + arista.costoCombustible;
                    previo[v] = u;
                }
            }
        }

        if (dist[destino] >= INF)
            return res;

        res.alcanzable = true;
        res.costoTotal = dist[destino];

        int actual = destino;
        while (actual != -1)
        {
            res.camino.push_back(actual);
            actual = previo[actual];
        }
        std::reverse(res.camino.begin(), res.camino.end());
        return res;
    }

private:
    int numNodos_;
    ArregloDinamico<AristaRuta> adyacencia_[MAX_PLANETAS];
};

#endif
