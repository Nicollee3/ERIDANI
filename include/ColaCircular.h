/*
- @file ColaCircular.h
- @brief Implementación de una Cola Circular de tamaño fijo para gestionar las Estaciones del Año.
- @details Utiliza un arreglo estático de 4 elementos y el operador de residuo (%) para 
-          garantizar que el ciclo de estaciones rote infinitamente (Primavera -> Verano -> Otoño -> Invierno).
- 
- @Nicolle Ruiz
- @OCTUBRE 2026
 */

#ifndef COLA_CIRCULAR_H
#define COLA_CIRCULAR_H

#include <iostream>
#include <string>
using namespace std;

/*
- @brief Estructura que define las propiedades ambientales de cada estación del año.
 */
struct Estacion {
    string nombre;         // Nombre de la estación 
    float tasaComida;      // Multiplicador de probabilidad de aparición de comida
    int desgasteVida;      // Desgaste de vida que sufren los bichitos por ciclo
};

class ColaCircular
{
public:
    /*
- @brief Constructor por defecto.
- @details Inicializa las 4 estaciones del año en orden natural y configura 
-          los punteros de frente y final de la cola circular.
     */
    ColaCircular()
    {
        capacidad = 4;
        cantidad = 4;
        restaurar_defecto();
    }

    /*
- @brief Restaura las 4 estaciones estándar del simulador base.
     */
    void restaurar_defecto()
    {
        frente = 0;
        final = 3;
        cantidad = 4;
        estaciones[0] = {"Primavera", 1.5f, 1};
        estaciones[1] = {"Verano",    1.0f, 1};
        estaciones[2] = {"Otono",     0.7f, 2};
        estaciones[3] = {"Invierno",  0.3f, 3};
    }

    /*
- @brief Carga un ciclo personalizado de 4 estaciones (por ejemplo, el clima de un planeta).
     */
    void configurar_estaciones(const Estacion nuevas[4])
    {
        for (int i = 0; i < 4; ++i)
            estaciones[i] = nuevas[i];
        frente = 0;
        final = 3;
        cantidad = 4;
    }

    /*
- @brief Avanza circularmente a la siguiente estación del año.
     */
    void siguiente_estación()
    {
        if (esVacia()) return;
        frente = (frente + 1) % capacidad;
        final = (final + 1) % capacidad;
    }

    /*
- @brief Obtiene la estación del año activa actualmente sin eliminarla.
     */
    Estacion obtener_actual()
    {
        if (esVacia())
        {
            return {"Desconocida", 0.0f, 0};
        }
        return estaciones[frente];
    }

    Estacion obtener_actual_const() const
    {
        if (cantidad == 0)
        {
            return {"Desconocida", 0.0f, 0};
        }
        return estaciones[frente];
    }

    int obtener_indice_actual() const
    {
        return frente;
    }

    void mostrar_ciclo()
    {
        cout << "Ciclo de Estaciones: [ ";
        for (int i = 0; i < cantidad; i++)
        {
            int idx = (frente + i) % capacidad;
            cout << estaciones[idx].nombre << " ";
        }
        cout << "]\n";
    }

    bool esVacia()
    {
        return cantidad == 0;
    }

    bool esLlena()
    {
        return cantidad == capacidad;
    }

    int longitud()
    {
        return cantidad;
    }

protected:
    Estacion estaciones[4];
    int frente;
    int final;
    int capacidad;
    int cantidad;
};

#endif