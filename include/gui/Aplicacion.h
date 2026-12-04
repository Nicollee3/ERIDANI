/*
 * @file Aplicacion.h
 * @brief Dueña de la ventana y del bucle principal; decide qué pantalla está activa.
 */

#ifndef GUI_APLICACION_H
#define GUI_APLICACION_H

#include <SFML/Graphics.hpp>
#include <memory>
#include "EstadoHistoria.h"
#include "gui/Ajustes.h"
#include "gui/ArtePixel.h"
#include "gui/GestorRecursos.h"
#include "gui/Pantalla.h"

class Aplicacion
{
public:
    Aplicacion();

    void ejecutar();            // bucle principal: eventos -> actualizar -> dibujar
    void irA(EstadoApp nuevo);  // solo ANOTA el cambio; se aplica al terminar de procesar eventos
    void irConTransicion(const DatosTransicion& datos);

    GestorRecursos& recursos() { return recursos_; }
    ArtePixel& arte() { return arte_; }
    Ajustes& ajustes() { return ajustes_; }
    EstadoHistoria& historia() { return historia_; }

private:
    void crearPantalla(EstadoApp estado);

    //La pantalla debe morir antes que los recursos,
    // y los recursos (texturas) antes que la ventana.
    sf::RenderWindow ventana_;
    GestorRecursos recursos_;
    ArtePixel arte_;
    Ajustes ajustes_;
    EstadoHistoria historia_;
    std::unique_ptr<Pantalla> actual_;
    EstadoApp estado_;
    EstadoApp pendiente_;
};

#endif
