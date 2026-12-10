/**
 * @file PantallaSimulacion.cpp
 * @brief Implementación de la pantalla de simulación abierta (Modo Libre / Sandbox).
 */
#include "gui/PantallaSimulacion.h"
#include "gui/Aplicacion.h"
#include "gui/Config.h"

PantallaSimulacion::PantallaSimulacion(Aplicacion& app)
    : Pantalla(app),
      poblacion_(),
      motor_(poblacion_, sf::Vector2f(Config::ANCHO_MUNDO, Config::ALTO_MUNDO)),
      barra_(app.recursos(), motor_, [this] { app_.irA(EstadoApp::Menu); }),
      panelGenes_(app.recursos(), motor_),
      etPausa_(app.recursos(), "PAUSA", 32, sf::Vector2f(Config::ANCHO_MUNDO / 2.0f, 40.0f),
               Etiqueta::Alineacion::Centro)
{
    // Cargar ajustes del menú de Opciones
    motor_.setBichitosIniciales(app.ajustes().bichitosIniciales);
    motor_.setAgentesCompetencia(app.ajustes().agentesCompetencia);
    motor_.setDuracionEstacion(app.ajustes().duracionEstacion);

    // Arranca en simulación general pausada con bichitos aleatorios
    motor_.cargarSimulacionGeneral();
}

void PantallaSimulacion::procesarEvento(const sf::Event& evento)
{
    if (evento.type == sf::Event::KeyPressed)
    {
        if (evento.key.code == sf::Keyboard::Escape)
        {
            if (motor_.cerrarArbolGenetico())
                return;
            if (panelGenes_.cerrarSelector())
                return;
            app_.irA(EstadoApp::Menu);
            return;
        }
        if (evento.key.code == sf::Keyboard::Space)
            motor_.setPausa(!motor_.estaPausado());
        if (evento.key.code == sf::Keyboard::Num1)
        {
            motor_.cargarEscenarioCompetencia();
            return;
        }
        if (evento.key.code == sf::Keyboard::Num2)
        {
            motor_.cargarEscenarioReproduccion();
            return;
        }
        if (evento.key.code == sf::Keyboard::R)
        {
            motor_.cargarSimulacionGeneral();
            return;
        }
    }

    if (motor_.arbolGeneticoAbierto())
    {
        motor_.procesarEvento(evento);
        return;
    }
    if (panelGenes_.procesarEvento(evento))
        return;

    barra_.procesarEvento(evento);  // botones de la barra
    motor_.procesarEvento(evento);  // teclas 1/2/R y clic para colocar comida
}

void PantallaSimulacion::actualizar(float dt)
{
    motor_.actualizar(dt);
    barra_.actualizar();
}

void PantallaSimulacion::dibujar(sf::RenderTarget& destino)
{
    motor_.dibujar(destino, app_.recursos(), app_.ajustes().mostrarGrafoComida);
    if (motor_.estaPausado())
        etPausa_.dibujar(destino);
    panelGenes_.dibujar(destino);
    barra_.dibujar(destino);
}
