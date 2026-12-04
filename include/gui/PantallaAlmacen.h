/*
 * @file PantallaAlmacen.h
 * @brief Mini-Almacén / Bio-Laboratorio del Astronauta: genes recolectados y cápsula de migración.
 */

#ifndef GUI_PANTALLA_ALMACEN_H
#define GUI_PANTALLA_ALMACEN_H

#include <array>
#include <memory>
#include <vector>
#include "GeneticaHistoria.h"
#include "gui/Boton.h"
#include "gui/Etiqueta.h"
#include "gui/Pantalla.h"

class PantallaAlmacen : public Pantalla
{
public:
    explicit PantallaAlmacen(Aplicacion& app);

    void procesarEvento(const sf::Event& evento) override;
    void actualizar(float dt) override;
    void dibujar(sf::RenderTarget& destino) override;

private:
    float tiempo_;
    std::vector<std::unique_ptr<Boton>> botones_;
    std::array<sf::FloatRect, NUM_GENES_HISTORIA> tarjetasGenes_;
    Etiqueta titulo_;
    Etiqueta subtitulo_;
};

#endif
