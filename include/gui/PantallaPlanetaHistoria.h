/*
 * @file PantallaPlanetaHistoria.h
 * @brief Simulación de un planeta en el Modo Historia (con genes reales, migración y desastres propios).
 */

#ifndef GUI_PANTALLA_PLANETA_HISTORIA_H
#define GUI_PANTALLA_PLANETA_HISTORIA_H

#include <memory>
#include <string>
#include <vector>
#include "ArregloDinamico.h"
#include "MotorGrafico.h"
#include "gui/Boton.h"
#include "gui/Etiqueta.h"
#include "gui/PanelGenes.h"
#include "gui/Pantalla.h"

class PantallaPlanetaHistoria : public Pantalla
{
public:
    explicit PantallaPlanetaHistoria(Aplicacion& app);

    void procesarEvento(const sf::Event& evento) override;
    void actualizar(float dt) override;
    void dibujar(sf::RenderTarget& destino) override;

private:
    enum class Herramienta
    {
        Comida,
        ConvertirFuel,
        EliminarBichito
    };

    void guardarColonia();
    void embarcarBichitos();
    void desembarcarBichitos();
    void replicarGenSeleccionado();
    bool replicarGenDesdeMenu(GenEstatico gen);
    void volverANave();
    void establecerHerramienta(Herramienta herramienta);
    void alternarSeleccionBichito(int id);
    void confirmarConversionFuel();
    void cancelarConversionFuel();

    ArregloDinamico<Bichito> poblacion_;
    MotorGrafico motor_;
    PanelGenes panelGenes_;

    std::vector<std::unique_ptr<Boton>> botones_;
    Boton* btnPausa_;
    Boton* btnReplicar_;
    Boton* btnSoltar_;
    Boton* btnComida_;
    Boton* btnConvertirFuel_;
    Boton* btnEliminarBichito_;
    Boton* btnConfirmarFuel_;
    Boton* btnCancelarFuel_;
    Herramienta herramienta_;
    std::vector<int> bichitosSeleccionados_;

    Etiqueta etPausa_;
    Etiqueta etPlaneta_;
    Etiqueta etCombustible_;
    Etiqueta etCargasComida_;
    Etiqueta etColonia_;
    Etiqueta etNave_;
    Etiqueta etGenSel_;
    Etiqueta etDesastres_;
    Etiqueta etFuelSeleccionado_;

    std::string mensajeAviso_;
    float tiempoAviso_;
};

#endif
