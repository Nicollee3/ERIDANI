/**
 * @file GeneradorId.h
 * @brief Generador secuencial de identificadores únicos para bichitos y comidas.
 */

#ifndef GENERADOR_ID_H
#define GENERADOR_ID_H

/**
 * @class GeneradorId
 * @brief Administra un contador monotónico global de identificadores enteros positivos.
 */
class GeneradorId
{
public:
    /** @brief Retorna el siguiente identificador único disponible e incrementa el contador. */
    static int siguiente()
    {
        return contador++;
    }

    /**
     * @brief Asegura que el contador avance por encima de un identificador ya existente.
     * @param id Identificador previamente asignado (por ejemplo, al restaurar una colonia).
     */
    static void reservar(int id)
    {
        if (id >= contador)
            contador = id + 1;
    }

    /** @brief Reinicia la secuencia de identificadores a 1 al iniciar una nueva partida. */
    static void reiniciar()
    {
        contador = 1;
    }

private:
    static int contador;
};

inline int GeneradorId::contador = 1;

#endif
