/*
 * @file PantallaMapa.h
 * @brief Mapa galáctico de 8 planetas en pixel art representado como Grafo ponderado con Dijkstra.
 */

#ifndef GUI_PANTALLA_MAPA_H
#define GUI_PANTALLA_MAPA_H

#include <memory>
#include <string>
#include <vector>
#include "Grafo.h"
#include "gui/Boton.h"
#include "gui/Etiqueta.h"
#include "gui/Pantalla.h"

class PantallaMapa : public Pantalla
{
public:
    explicit PantallaMapa(Aplicacion& app);

    void procesarEvento(const sf::Event& evento) override;
    void actualizar(float dt) override;
    void dibujar(sf::RenderTarget& destino) override;

private:
    struct Estrella
    {
        float x, y, tam, fase;
    };

    bool aristaEstaEnDijkstra(int u, int v) const;
    void calcularDijkstra();
    void intentarViajarASeleccionado();

    float tiempo_;
    int planetaSeleccionado_;
    bool mostrarDijkstra_;
    ResultadoDijkstra resultadoDijkstra_;
    std::string mensajeAviso_;
    float tiempoAviso_;

    std::vector<Estrella> estrellas_;
    std::vector<std::unique_ptr<Boton>> botones_;
    Boton* btnViajar_;
    Boton* btnDijkstra_;

    Etiqueta titulo_;
    Etiqueta subtitulo_;
};

#endif
