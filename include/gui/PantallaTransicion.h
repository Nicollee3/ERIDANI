/*
 * @file PantallaTransicion.h
 * @brief Pequeña pantalla de carga animada en pixel art (despegue, migración de bichitos, viaje espacial).
 */

#ifndef GUI_PANTALLA_TRANSICION_H
#define GUI_PANTALLA_TRANSICION_H

#include <vector>
#include "EstadoHistoria.h"
#include "gui/Etiqueta.h"
#include "gui/Pantalla.h"

class PantallaTransicion : public Pantalla
{
public:
    explicit PantallaTransicion(Aplicacion& app);

    void procesarEvento(const sf::Event& evento) override;
    void actualizar(float dt) override;
    void dibujar(sf::RenderTarget& destino) override;

private:
    struct Estrella
    {
        float x, y, vel, tam;
    };

    DatosTransicion datos_;
    float tiempo_;
    float duracion_;
    Etiqueta titulo_;
    Etiqueta subtitulo_;
    Etiqueta ayuda_;
    std::vector<Estrella> estrellas_;
};

#endif
