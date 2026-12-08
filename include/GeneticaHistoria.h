/*
 * @file GeneticaHistoria.h
 * @brief Conecta los 6 genes reales de Genoma.h + el Gen Portador final con el Almacén del Astronauta.
 */

#ifndef GENETICA_HISTORIA_H
#define GENETICA_HISTORIA_H

#include <cmath>
#include <SFML/Graphics/Color.hpp>
#include "Genoma.h"

enum class GenHistoria
{
    Ninguno = 0,
    Inmunidad,
    Canibalismo,
    Vampirismo,
    Teletransporte,
    Inmortal,
    Mitosis,
    PortadorAstrofago // GEN PORTADOR FINAL (objetivo de regreso a casa)
};

inline constexpr int NUM_GENES_HISTORIA = 7;
inline constexpr float RETRASO_PRIMER_GEN_HISTORIA_SEGUNDOS = 35.0f;

struct InfoGenHistoria
{
    GenHistoria tipo;
    GenEstatico genReal;
    const char* nombre;
    const char* descripcion;
    sf::Color color;
    float multCombustible;
    bool esPortadorFinal;
};

inline InfoGenHistoria infoDeGenHistoria(GenHistoria gen)
{
    switch (gen)
    {
    case GenHistoria::Inmunidad:
        return {GenHistoria::Inmunidad, GenEstatico::INMUNIDAD, "Inmunidad",
                "Resiste desastres\n+35% bio-combustible", sf::Color(120, 205, 135), 1.35f, false};
    case GenHistoria::Canibalismo:
        return {GenHistoria::Canibalismo, GenEstatico::CANIBALISMO, "Canibalismo",
                "Caza otros bichitos\n+25% bio-combustible", sf::Color(32, 110, 165), 1.25f, false};
    case GenHistoria::Vampirismo:
        return {GenHistoria::Vampirismo, GenEstatico::VAMPIRISMO, "Vampirismo",
                "Absorbe energía vital\n+45% bio-combustible", sf::Color(175, 65, 110), 1.45f, false};
    case GenHistoria::Teletransporte:
        return {GenHistoria::Teletransporte, GenEstatico::TELETRANSPORTARSE, "Teletransporte",
                "Salto cuántico rápido\n+40% bio-combustible", sf::Color(70, 195, 205), 1.40f, false};
    case GenHistoria::Inmortal:
        return {GenHistoria::Inmortal, GenEstatico::INMORTAL, "Ancestral",
                "Linaje eterno sin vejez\n+55% bio-combustible", sf::Color(185, 140, 235), 1.55f, false};
    case GenHistoria::Mitosis:
        return {GenHistoria::Mitosis, GenEstatico::MITOSIS, "Mitosis",
                "Clonación acelerada\n+50% bio-combustible", sf::Color(235, 165, 75), 1.50f, false};
    case GenHistoria::PortadorAstrofago:
        return {GenHistoria::PortadorAstrofago, GenEstatico::NINGUNO, "Gen Portador",
                "Clave astrofágica para volver a casa (+150% bio-combustible)", sf::Color(255, 225, 75), 2.50f, true};
    case GenHistoria::Ninguno:
    default:
        return {GenHistoria::Ninguno, GenEstatico::NINGUNO, "Base",
                "Sin gen especial", sf::Color(75, 190, 255), 1.0f, false};
    }
}

inline GenHistoria genHistoriaPorIndice(int idx)
{
    if (idx < 0 || idx >= NUM_GENES_HISTORIA)
        return GenHistoria::Ninguno;
    return static_cast<GenHistoria>(idx + 1);
}

inline int indiceDeGenHistoria(GenHistoria gen)
{
    const int v = static_cast<int>(gen);
    return (v >= 1 && v <= NUM_GENES_HISTORIA) ? (v - 1) : -1;
}

inline int costoReplicarGen(GenHistoria gen)
{
    if (gen == GenHistoria::Mitosis)
        return 45;

    const float rendimiento = 5.0f * infoDeGenHistoria(gen).multCombustible;
    return static_cast<int>(std::ceil(rendimiento)) + 2;
}

inline GenHistoria desdeGenEstatico(GenEstatico g)
{
    switch (g)
    {
    case GenEstatico::INMUNIDAD:         return GenHistoria::Inmunidad;
    case GenEstatico::CANIBALISMO:       return GenHistoria::Canibalismo;
    case GenEstatico::VAMPIRISMO:        return GenHistoria::Vampirismo;
    case GenEstatico::TELETRANSPORTARSE: return GenHistoria::Teletransporte;
    case GenEstatico::INMORTAL:          return GenHistoria::Inmortal;
    case GenEstatico::MITOSIS:           return GenHistoria::Mitosis;
    case GenEstatico::NINGUNO:
    default:                             return GenHistoria::Ninguno;
    }
}

#endif
