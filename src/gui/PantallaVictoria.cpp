/**
 * @file PantallaVictoria.cpp
 * @brief Implementación de la pantalla final de misión cumplida al retornar a la Tierra.
 */
#include "gui/PantallaVictoria.h"
#include "gui/Aplicacion.h"
#include "gui/Config.h"
#include <cmath>

PantallaVictoria::PantallaVictoria(Aplicacion& app)
    : Pantalla(app),
      tiempo_(0.0f),
      titulo_(app.recursos(), "¡BIENVENIDO A CASA!", 44,
              sf::Vector2f(Config::ANCHO_VENTANA / 2.0f, 95.0f), Etiqueta::Alineacion::Centro),
      subtitulo_(app.recursos(), "Tu colonia bio-astrofágica impulsó la nave de regreso a La Tierra", 18,
                 sf::Vector2f(Config::ANCHO_VENTANA / 2.0f, 152.0f), Etiqueta::Alineacion::Centro),
      resumen_(app.recursos(), "", 15,
               sf::Vector2f(Config::ANCHO_VENTANA / 2.0f, 515.0f), Etiqueta::Alineacion::Centro)
{
    titulo_.setColor(sf::Color(255, 230, 95));
    subtitulo_.setColor(sf::Color(120, 240, 210));
    resumen_.setColor(sf::Color(220, 236, 250));

    const auto& h = app.historia();
    resumen_.setTexto("Planetas explorados: " + std::to_string(h.planetasVisitados()) + "/8  ·  " +
                      "Genes recolectados: " + std::to_string(h.cantidadGenesDescubiertos()) + "/" +
                      std::to_string(NUM_GENES_HISTORIA) + "  ·  " +
                      "Combustible final: " + std::to_string(static_cast<int>(h.combustible())));

    const float cx = Config::ANCHO_VENTANA / 2.0f;
    auto* btnSeguir = new Boton(app.recursos(), "Seguir Explorando", sf::Vector2f(cx - 165.0f, 608.0f),
                                [this] { app_.irA(EstadoApp::CabinaNave); },
                                "ui/boton_vic_seguir", sf::Vector2u(70, 12));
    btnSeguir->setColorTinte(sf::Color(115, 240, 195));
    botones_.emplace_back(btnSeguir);

    auto* btnMenu = new Boton(app.recursos(), "Menú Principal", sf::Vector2f(cx + 165.0f, 608.0f),
                              [this] { app_.irA(EstadoApp::Menu); },
                              "ui/boton_vic_menu", sf::Vector2u(70, 12));
    btnMenu->setColorTinte(sf::Color(165, 205, 245));
    botones_.emplace_back(btnMenu);
}

void PantallaVictoria::procesarEvento(const sf::Event& evento)
{
    for (auto& b : botones_)
        b->procesarEvento(evento);
}

void PantallaVictoria::actualizar(float dt)
{
    tiempo_ += dt;
}

void PantallaVictoria::dibujar(sf::RenderTarget& destino)
{
    const float w = static_cast<float>(Config::ANCHO_VENTANA);
    const float h = static_cast<float>(Config::ALTO_VENTANA);
    const float cx = w / 2.0f;

    sf::VertexArray fondo(sf::Quads, 4);
    fondo[0] = sf::Vertex(sf::Vector2f(0.0f, 0.0f), sf::Color(8, 14, 32));
    fondo[1] = sf::Vertex(sf::Vector2f(w, 0.0f), sf::Color(12, 22, 48));
    fondo[2] = sf::Vertex(sf::Vector2f(w, h), sf::Color(16, 44, 62));
    fondo[3] = sf::Vertex(sf::Vector2f(0.0f, h), sf::Color(10, 28, 46));
    destino.draw(fondo);

    // Tierra en pixel art al centro
    const sf::Texture& texTierra = app_.arte().tierra();
    sf::Sprite spTierra(texTierra);
    spTierra.setOrigin(texTierra.getSize().x / 2.0f, texTierra.getSize().y / 2.0f);
    spTierra.setScale(6.2f, 6.2f);
    spTierra.setPosition(cx, 338.0f + std::sin(tiempo_ * 1.5f) * 6.0f);
    destino.draw(spTierra);

    // Nave llegando triunfante
    const sf::Texture& texNave = app_.arte().nave();
    sf::Sprite spNave(texNave);
    spNave.setOrigin(texNave.getSize().x / 2.0f, texNave.getSize().y / 2.0f);
    spNave.setScale(4.0f, 4.0f);
    spNave.setPosition(cx - 210.0f + std::sin(tiempo_ * 2.0f) * 12.0f, 320.0f);
    destino.draw(spNave);

    // Astronauta celebrando a la derecha
    const sf::Texture& texAstro = app_.arte().astronauta();
    sf::Sprite spAstro(texAstro);
    spAstro.setOrigin(texAstro.getSize().x / 2.0f, texAstro.getSize().y / 2.0f);
    spAstro.setScale(5.0f, 5.0f);
    spAstro.setPosition(cx + 225.0f, 340.0f + std::sin(tiempo_ * 4.0f) * 8.0f);
    destino.draw(spAstro);

    titulo_.dibujar(destino);
    subtitulo_.dibujar(destino);
    resumen_.dibujar(destino);
    for (const auto& b : botones_)
        b->dibujar(destino);
}
