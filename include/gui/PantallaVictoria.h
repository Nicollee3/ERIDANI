/*
 * @file PantallaVictoria.h
 * @brief Pantalla final al reunir el Gen Portador y suficiente combustible para volver a La Tierra.
 */

#ifndef GUI_PANTALLA_VICTORIA_H
#define GUI_PANTALLA_VICTORIA_H

#include <memory>
#include <vector>
#include "gui/Boton.h"
#include "gui/Etiqueta.h"
#include "gui/Pantalla.h"

class PantallaVictoria : public Pantalla
{
public:
    explicit PantallaVictoria(Aplicacion& app);

    void procesarEvento(const sf::Event& evento) override;
    void actualizar(float dt) override;
    void dibujar(sf::RenderTarget& destino) override;

private:
    float tiempo_;
    std::vector<std::unique_ptr<Boton>> botones_;
    Etiqueta titulo_;
    Etiqueta subtitulo_;
    Etiqueta resumen_;
};

#endif
