/*
 * @file Grafo.h
 * @brief Estructura de datos Grafo ponderado no dirigido para el mapa galáctico de 8 planetas.
 * @details Usa ArregloDinamico para las listas de adyacencia e implementa el algoritmo
 *          de Dijkstra para calcular la ruta de menor consumo de combustible entre planetas.
 */

#ifndef GRAFO_H
#define GRAFO_H

#include <algorithm>
#include <limits>
#include <string>
#include <vector>
#include "ArregloDinamico.h"

enum class ObstaculoRuta
{
    Despejado,
    Meteoritos,
    AgujeroNegro,
    NebulosaRadiacion,
    TormentaSolar
};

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

struct AristaRuta
{
    int destino = -1;
    int costoCombustible = 0;
    ObstaculoRuta obstaculo = ObstaculoRuta::Despejado;
    float curvatura = 0.0f;
};

struct ResultadoDijkstra
{
    bool alcanzable = false;
    int costoTotal = 0;
    std::vector<int> camino;
};

class GrafoPlanetas
{
public:
    static constexpr int MAX_PLANETAS = 8;

    GrafoPlanetas() : numNodos_(MAX_PLANETAS) {}

    void limpiar()
    {
        for (int i = 0; i < MAX_PLANETAS; ++i)
            adyacencia_[i].vaciar();
    }

    int cantidadNodos() const { return numNodos_; }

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

    const ArregloDinamico<AristaRuta>& vecinosDe(int u) const
    {
        return adyacencia_[u];
    }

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
