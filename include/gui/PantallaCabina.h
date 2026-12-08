/*
 * @file PantallaCabina.h
 * @brief Vista desde la cabina de la nave espacial (hub principal del Modo Historia).
 */

#ifndef GUI_PANTALLA_CABINA_H
#define GUI_PANTALLA_CABINA_H

#include <memory>
#include <vector>
#include "gui/Boton.h"
#include "gui/Etiqueta.h"
#include "gui/Pantalla.h"

class PantallaCabina : public Pantalla
{
public:
    explicit PantallaCabina(Aplicacion& app);

    void procesarEvento(const sf::Event& evento) override;
    void actualizar(float dt) override;
    void dibujar(sf::RenderTarget& destino) override;

private:
    struct Estrella
    {
        float x, y, tam, fase;
    };

    float tiempo_;
    std::vector<Estrella> estrellas_;
    std::vector<std::unique_ptr<Boton>> botones_;
    Boton* btnVolverACasa_;
    Boton* btnReiniciar_;
    std::string mensajeAviso_;
    float tiempoAviso_;

    Etiqueta titulo_;
    Etiqueta subtitulo_;
    Etiqueta etPlaneta_;
    Etiqueta etCombustible_;
    Etiqueta etNave_;
    Etiqueta etGenes_;
    Etiqueta etPortador_;
};

#endif
