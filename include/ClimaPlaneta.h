/*
 * @file ClimaPlaneta.h
 * @brief Perfil climático, reglas estacionales y estilo visual atmosférico por planeta.
 */

#ifndef CLIMA_PLANETA_H
#define CLIMA_PLANETA_H

#include <SFML/Graphics/Color.hpp>
#include <array>
#include <string>

enum class PatronComida
{
    Uniforme,       // Repartida por todo el mapa
    Racimos,        // Brota en vetas/grupos de 2 o 3 comidas
    Mareas,         // Alterna mitad Oeste (Prim/Ver) y Este (Oto/Inv)
    OasisCentral,   // Concentrada en un oasis central
    BordesSeguros,  // Evita el núcleo central caliente; brota en la periferia
    AnilloOrbital,  // Brota formando un aro orbital alrededor del centro
    Pulsos          // Ráfagas abundantes en estaciones fértiles y hambruna en críticas
};

enum class EfectoAtmosferico
{
    EstacionalClasico,
    PolvoMineral,
    LluviaOceanica,
    ArenaSolar,
    BrasasAscendentes,
    EscarchaBoreal,
    GravedadAnillos,
    ChispasAstrofagas
};

inline std::string nombrePatronComida(PatronComida patron)
{
    switch (patron)
    {
    case PatronComida::Uniforme:      return "Distribución Uniforme";
    case PatronComida::Racimos:       return "Vetas en Racimos";
    case PatronComida::Mareas:        return "Mareas Alternas";
    case PatronComida::OasisCentral:  return "Oasis Central";
    case PatronComida::BordesSeguros: return "Periferia Segura";
    case PatronComida::AnilloOrbital: return "Anillo Orbital";
    case PatronComida::Pulsos:        return "Pulsos Extremos";
    default:                          return "Uniforme";
    }
}

struct ClimaPlaneta
{
    std::string nombreBioma = "Templado Equilibrado";
    std::string resumenClima = "Estaciones equilibradas y flujo estable.";

    // Índices: [0] Primavera, [1] Verano, [2] Otoño, [3] Invierno
    std::array<float, 4> multComida   = {1.25f, 1.00f, 0.70f, 0.45f};
    std::array<float, 4> multDesgaste = {0.90f, 1.00f, 1.10f, 1.25f};
    std::array<bool, 4>  permiteDorada = {true, true, false, false};
    std::array<std::string, 4> etiquetaEstacion = {
        "Brote Templado", "Sol Estable", "Brisa Seca", "Helada Suave"
    };

    int maxComidaActiva = 80;
    float duracionEstacion = 11.0f;
    PatronComida patronComida = PatronComida::Uniforme;
    EfectoAtmosferico efecto = EfectoAtmosferico::EstacionalClasico;

    // Paleta moderna sobria (sin saturación excesiva)
    sf::Color colorAcento    = sf::Color(95, 225, 195);
    sf::Color tinteAtmosfera = sf::Color(0, 0, 0, 0);
    sf::Color colorParticula = sf::Color(220, 240, 255, 200);

    static ClimaPlaneta porDefecto()
    {
        return ClimaPlaneta{};
    }

    float promedioComida() const
    {
        return (multComida[0] + multComida[1] + multComida[2] + multComida[3]) * 0.25f;
    }

    float promedioDesgaste() const
    {
        return (multDesgaste[0] + multDesgaste[1] + multDesgaste[2] + multDesgaste[3]) * 0.25f;
    }

    std::string resumenDorada() const
    {
        int cuenta = 0;
        for (bool ok : permiteDorada)
            if (ok) ++cuenta;
        if (cuenta == 4) return "Todo el año";
        if (cuenta == 0) return "Muy rara";

        static const char* abrev[4] = {"Prim", "Ver", "Oto", "Inv"};
        std::string res;
        for (int i = 0; i < 4; ++i)
        {
            if (permiteDorada[i])
            {
                if (!res.empty()) res += "/";
                res += abrev[i];
            }
        }
        return res;
    }
};

#endif