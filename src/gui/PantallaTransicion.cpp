/**
 * @file PantallaTransicion.cpp
 * @brief Implementación de las cinemáticas pixel art de despegue, aterrizaje, migración y viaje espacial.
 */
#include "gui/PantallaTransicion.h"
#include "gui/Aplicacion.h"
#include "gui/Config.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

PantallaTransicion::PantallaTransicion(Aplicacion& app)
    : Pantalla(app),
      datos_(app.historia().transicion()),
      tiempo_(0.0f),
      duracion_(datos_.tipo == TipoTransicion::SaltoACasa ? 2.4f : 1.75f),
      titulo_(app.recursos(), datos_.titulo, 30,
              sf::Vector2f(Config::ANCHO_VENTANA / 2.0f, 115.0f), Etiqueta::Alineacion::Centro),
      subtitulo_(app.recursos(), datos_.subtitulo, 16,
                 sf::Vector2f(Config::ANCHO_VENTANA / 2.0f, 160.0f), Etiqueta::Alineacion::Centro),
      ayuda_(app.recursos(), "Clic o Espacio para continuar", 13,
             sf::Vector2f(Config::ANCHO_VENTANA / 2.0f, 650.0f), Etiqueta::Alineacion::Centro)
{
    titulo_.setColor(sf::Color(235, 250, 255));
    subtitulo_.setColor(sf::Color(115, 230, 205));
    ayuda_.setColor(sf::Color(150, 170, 195));

    estrellas_.reserve(75);
    for (int i = 0; i < 75; ++i)
    {
        Estrella e;
        e.x = static_cast<float>(std::rand() % Config::ANCHO_VENTANA);
        e.y = static_cast<float>(std::rand() % Config::ALTO_VENTANA);
        e.vel = 80.0f + static_cast<float>(std::rand() % 220);
        e.tam = (i % 4 == 0) ? 4.0f : 2.0f;
        estrellas_.push_back(e);
    }
}

void PantallaTransicion::procesarEvento(const sf::Event& evento)
{
    if (tiempo_ < 0.35f)
        return;

    if (evento.type == sf::Event::MouseButtonPressed ||
        (evento.type == sf::Event::KeyPressed &&
         (evento.key.code == sf::Keyboard::Space ||
          evento.key.code == sf::Keyboard::Return ||
          evento.key.code == sf::Keyboard::Escape)))
    {
        app_.irA(datos_.destino);
    }
}

void PantallaTransicion::actualizar(float dt)
{
    tiempo_ += dt;
    const float multVel = (datos_.tipo == TipoTransicion::SaltoACasa) ? 4.5f : 1.0f;

    for (auto& e : estrellas_)
    {
        e.x -= e.vel * multVel * dt;
        if (e.x < -10.0f)
        {
            e.x = static_cast<float>(Config::ANCHO_VENTANA) + 8.0f;
            e.y = static_cast<float>(std::rand() % Config::ALTO_VENTANA);
        }
    }

    if (tiempo_ >= duracion_)
        app_.irA(datos_.destino);
}

void PantallaTransicion::dibujar(sf::RenderTarget& destino)
{
    const float w = static_cast<float>(Config::ANCHO_VENTANA);
    const float h = static_cast<float>(Config::ALTO_VENTANA);
    const float cx = w / 2.0f;
    const float cy = h / 2.0f + 20.0f;
    const float p = std::clamp(tiempo_ / duracion_, 0.0f, 1.0f);

    // 1. Fondo espacial pixelado
    sf::VertexArray fondo(sf::Quads, 4);
    fondo[0] = sf::Vertex(sf::Vector2f(0.0f, 0.0f), sf::Color(7, 10, 24));
    fondo[1] = sf::Vertex(sf::Vector2f(w, 0.0f), sf::Color(10, 14, 34));
    fondo[2] = sf::Vertex(sf::Vector2f(w, h), sf::Color(14, 24, 46));
    fondo[3] = sf::Vertex(sf::Vector2f(0.0f, h), sf::Color(9, 16, 36));
    destino.draw(fondo);

    // 2. Estrellas pixeladas (o estelas de hipervelocidad al volver a casa)
    for (const auto& e : estrellas_)
    {
        const float largo = (datos_.tipo == TipoTransicion::SaltoACasa) ? (e.tam * 11.0f) : e.tam;
        sf::RectangleShape star(sf::Vector2f(largo, e.tam));
        star.setPosition(std::round(e.x), std::round(e.y));
        star.setFillColor((datos_.tipo == TipoTransicion::SaltoACasa)
                              ? sf::Color(255, 235, 140, 210)
                              : sf::Color(200, 230, 255, 185));
        destino.draw(star);
    }

    // 3. Animación principal según el tipo de transición
    auto& arte = app_.arte();

    if (datos_.tipo == TipoTransicion::MigracionBichitos)
    {
        // Nave flotando arriba con rayo tractor cian absorbiendo bichitos pixel art
        const float shipX = cx;
        const float shipY = cy - 75.0f + std::sin(tiempo_ * 5.0f) * 6.0f;

        // Rayo tractor pixelado
        sf::ConvexShape rayo(4);
        rayo.setPoint(0, sf::Vector2f(shipX - 24.0f, shipY + 26.0f));
        rayo.setPoint(1, sf::Vector2f(shipX + 24.0f, shipY + 26.0f));
        rayo.setPoint(2, sf::Vector2f(shipX + 115.0f, cy + 145.0f));
        rayo.setPoint(3, sf::Vector2f(shipX - 115.0f, cy + 145.0f));
        rayo.setFillColor(sf::Color(65, 235, 220, 62));
        destino.draw(rayo);

        // Superficie del planeta abajo
        sf::RectangleShape suelo(sf::Vector2f(w, 120.0f));
        suelo.setPosition(0.0f, cy + 138.0f);
        suelo.setFillColor(sf::Color(24, 52, 68));
        suelo.setOutlineThickness(4.0f);
        suelo.setOutlineColor(sf::Color(70, 175, 195));
        destino.draw(suelo);

        // Bichitos subiendo hacia la nave
        const int cant = std::max(3, std::min(datos_.cantidadBichitos, 8));
        const sf::Texture& texBichito = arte.bichito();
        for (int i = 0; i < cant; ++i)
        {
            const float fase = std::fmod(p * 1.45f + static_cast<float>(i) * 0.17f, 1.0f);
            const float bx = cx + std::sin(fase * 8.0f + i * 1.7f) * (65.0f * (1.0f - fase));
            const float by = (cy + 135.0f) - fase * 195.0f;

            sf::Sprite sp(texBichito);
            sp.setOrigin(texBichito.getSize().x / 2.0f, texBichito.getSize().y / 2.0f);
            sp.setScale(3.0f, 3.0f);
            sp.setPosition(std::round(bx), std::round(by));
            sp.setColor(sf::Color(90, 245, 225, static_cast<sf::Uint8>(255 * (1.0f - fase * 0.4f))));
            destino.draw(sp);
        }

        const sf::Texture& texNave = arte.nave();
        sf::Sprite spNave(texNave);
        spNave.setOrigin(texNave.getSize().x / 2.0f, texNave.getSize().y / 2.0f);
        spNave.setScale(5.0f, 5.0f);
        spNave.setPosition(std::round(shipX), std::round(shipY));
        destino.draw(spNave);
    }
    else if (datos_.tipo == TipoTransicion::ViajeEspacial)
    {
        // Planeta origen a la izquierda y destino a la derecha
        const sf::Texture& texOrig = arte.planeta(datos_.planetaOrigen);
        const sf::Texture& texDest = arte.planeta(datos_.planetaDestino);

        sf::Sprite spOrig(texOrig);
        spOrig.setOrigin(texOrig.getSize().x / 2.0f, texOrig.getSize().y / 2.0f);
        spOrig.setScale(3.2f, 3.2f);
        spOrig.setPosition(230.0f, cy);
        destino.draw(spOrig);

        sf::Sprite spDest(texDest);
        spDest.setOrigin(texDest.getSize().x / 2.0f, texDest.getSize().y / 2.0f);
        spDest.setScale(3.2f, 3.2f);
        spDest.setPosition(w - 230.0f, cy);
        destino.draw(spDest);

        // Obstáculo en el centro si la ruta no está despejada (la nave lo rodea en arco!)
        float arco = 0.0f;
        if (datos_.obstaculo != ObstaculoRuta::Despejado)
        {
            const sf::Texture& texObs = arte.obstaculo(datos_.obstaculo);
            sf::Sprite spObs(texObs);
            spObs.setOrigin(texObs.getSize().x / 2.0f, texObs.getSize().y / 2.0f);
            spObs.setScale(4.2f, 4.2f);
            spObs.setPosition(cx, cy + 28.0f);
            destino.draw(spObs);
            arco = -110.0f;
        }

        // Nave viajando en curva suave desde origen a destino
        const float x0 = 260.0f;
        const float x1 = w - 260.0f;
        const float nx = x0 + (x1 - x0) * p;
        const float ny = cy + std::sin(p * 3.14159f) * arco;

        // Estela pixelada de propulsor
        for (int i = 1; i <= 6; ++i)
        {
            sf::RectangleShape chispa(sf::Vector2f(8.0f, 8.0f));
            chispa.setPosition(nx - 55.0f - i * 14.0f, ny - 4.0f + std::sin(tiempo_ * 18.0f + i) * 5.0f);
            chispa.setFillColor(sf::Color(255, 190, 65, static_cast<sf::Uint8>(210 - i * 28)));
            destino.draw(chispa);
        }

        const sf::Texture& texNave = arte.nave();
        sf::Sprite spNave(texNave);
        spNave.setOrigin(texNave.getSize().x / 2.0f, texNave.getSize().y / 2.0f);
        spNave.setScale(4.2f, 4.2f);
        spNave.setPosition(std::round(nx), std::round(ny));
        destino.draw(spNave);
    }
    else if (datos_.tipo == TipoTransicion::SaltoACasa)
    {
        // Hiper-salto dorado hacia La Tierra
        const sf::Texture& texTierra = arte.tierra();
        sf::Sprite spTierra(texTierra);
        spTierra.setOrigin(texTierra.getSize().x / 2.0f, texTierra.getSize().y / 2.0f);
        const float esc = 1.5f + p * 3.6f;
        spTierra.setScale(esc, esc);
        spTierra.setPosition(w - 260.0f, cy);
        destino.draw(spTierra);

        const sf::Texture& texNave = arte.nave();
        sf::Sprite spNave(texNave);
        spNave.setOrigin(texNave.getSize().x / 2.0f, texNave.getSize().y / 2.0f);
        spNave.setScale(4.8f, 4.8f);
        spNave.setPosition(240.0f + p * 540.0f, cy + std::sin(tiempo_ * 14.0f) * 4.0f);
        destino.draw(spNave);
    }
    else
    {
        // Aterrizaje o Despegue
        const sf::Texture& texPlaneta = arte.planeta(datos_.planetaDestino);
        sf::Sprite spPlaneta(texPlaneta);
        spPlaneta.setOrigin(texPlaneta.getSize().x / 2.0f, texPlaneta.getSize().y / 2.0f);
        spPlaneta.setScale(4.0f, 4.0f);
        spPlaneta.setPosition(cx, cy + 70.0f);
        destino.draw(spPlaneta);

        const float yInicio = (datos_.tipo == TipoTransicion::Aterrizaje) ? (cy - 145.0f) : (cy + 10.0f);
        const float yFin = (datos_.tipo == TipoTransicion::Aterrizaje) ? (cy + 5.0f) : (cy - 155.0f);
        const float ny = yInicio + (yFin - yInicio) * p;

        const sf::Texture& texNave = arte.nave();
        sf::Sprite spNave(texNave);
        spNave.setOrigin(texNave.getSize().x / 2.0f, texNave.getSize().y / 2.0f);
        spNave.setScale(4.0f, 4.0f);
        spNave.setRotation(datos_.tipo == TipoTransicion::Aterrizaje ? 90.0f : -90.0f);
        spNave.setPosition(cx, std::round(ny));
        destino.draw(spNave);
    }

    // 4. Barra de progreso pixel art
    const float bw = 420.0f;
    const float bh = 18.0f;
    sf::RectangleShape marco(sf::Vector2f(bw, bh));
    marco.setPosition(cx - bw / 2.0f, 590.0f);
    marco.setFillColor(sf::Color(14, 24, 42));
    marco.setOutlineThickness(3.0f);
    marco.setOutlineColor(sf::Color(85, 220, 210));
    destino.draw(marco);

    sf::RectangleShape relleno(sf::Vector2f((bw - 6.0f) * p, bh - 6.0f));
    relleno.setPosition(cx - bw / 2.0f + 3.0f, 593.0f);
    relleno.setFillColor((datos_.tipo == TipoTransicion::SaltoACasa)
                             ? sf::Color(255, 220, 75)
                             : sf::Color(80, 235, 200));
    destino.draw(relleno);

    titulo_.dibujar(destino);
    subtitulo_.dibujar(destino);
    ayuda_.dibujar(destino);
}
