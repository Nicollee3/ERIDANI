/**
 * @file Genoma.h
 * @brief Definición del catálogo de genes estáticos, rasgos cuantitativos y estructura Genoma.
 */

#ifndef GENOMA_H
#define GENOMA_H

/**
 * @enum GenEstatico
 * @brief Habilidades genéticas discretas heredables y rastreadas en árboles N-arios.
 */
enum class GenEstatico
{
    NINGUNO,
    INMUNIDAD,
    CANIBALISMO,
    VAMPIRISMO,
    TELETRANSPORTARSE,
    INMORTAL,
    MITOSIS
};

/**
 * @struct GenesVariables
 * @brief Atributos cuantitativos continuos sujetos a herencia y mutación gaussiana.
 */
struct GenesVariables
{
    float vidaMax;
    float velocidad;
    float metabolismo;
    float edadMax;

    /** @brief Inicializa los rasgos variables con valores biológicos por defecto. */
    GenesVariables(float vida = 100.0f, float vel = 120.0f,
                   float metab = 1.0f, float edad = 90.0f)
        : vidaMax(vida), velocidad(vel), metabolismo(metab), edadMax(edad) {}
};

/**
 * @struct Genoma
 * @brief Conjunto completo de hasta dos genes estáticos y cuatro rasgos variables de un Bichito.
 */
struct Genoma
{
    GenEstatico genEstatico1;
    GenEstatico genEstatico2;
    float vidaMax;
    float velocidad;
    float metabolismo;
    float edadMax;

    /** @brief Construye un genoma a partir de velocidad base y hasta dos genes estáticos no duplicados. */
    Genoma(float vel = 120.0f, GenEstatico g1 = GenEstatico::NINGUNO,
           GenEstatico g2 = GenEstatico::NINGUNO)
        : genEstatico1(g1), genEstatico2(g1 != GenEstatico::NINGUNO && g1 == g2
                                           ? GenEstatico::NINGUNO : g2),
          vidaMax(100.0f),
          velocidad(vel > 0.0f ? vel : 120.0f), metabolismo(1.0f), edadMax(240.0f) {}

    /** @brief Construye un genoma combinando rasgos variables explícitos con genes estáticos. */
    Genoma(const GenesVariables& variables, GenEstatico g1, GenEstatico g2)
        : genEstatico1(g1), genEstatico2(g1 != GenEstatico::NINGUNO && g1 == g2
                                           ? GenEstatico::NINGUNO : g2),
          vidaMax(variables.vidaMax),
          velocidad(variables.velocidad), metabolismo(variables.metabolismo),
          edadMax(variables.edadMax) {}

    /** @brief Extrae una copia empaquetada de los rasgos cuantitativos del genoma. */
    GenesVariables variables() const
    {
        return GenesVariables(vidaMax, velocidad, metabolismo, edadMax);
    }
};

#endif
