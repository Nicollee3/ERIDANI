/**
 * @file PantallaAlmacen.cpp
 * @brief Implementación de la pantalla de Bóveda Genética del Astronauta en el Modo Historia.
 */
#include "gui/PantallaAlmacen.h"
#include "gui/Aplicacion.h"
#include "gui/Config.h"
#include <cmath>
#include <string>

namespace
{
    sf::String utf8(const std::string& texto)
    {
        return sf::String::fromUtf8(texto.begin(), texto.end());
    }

    sf::Color colorBichitoGuardado(const BichitoGuardado& b)
    {
        if (b.esPortador)
            return infoDeGenHistoria(GenHistoria::PortadorAstrofago).color;
        if (b.genoma.genEstatico1 != GenEstatico::NINGUNO)
            return infoDeGenHistoria(desdeGenEstatico(b.genoma.genEstatico1)).color;
        return sf::Color(75, 190, 255);
    }
}

PantallaAlmacen::PantallaAlmacen(Aplicacion& app)
    : Pantalla(app),
      tiempo_(0.0f),
      titulo_(app.recursos(), "ALMACÉN BIO-GENÉTICO DEL ASTRONAUTA", 24,
              sf::Vector2f(Config::ANCHO_VENTANA / 2.0f, 38.0f), Etiqueta::Alineacion::Centro),
      subtitulo_(app.recursos(), "Haz clic en un gen descubierto para seleccionarlo y replicarlo en cualquier planeta", 13,
                 sf::Vector2f(Config::ANCHO_VENTANA / 2.0f, 70.0f), Etiqueta::Alineacion::Centro)
{
    titulo_.setColor(sf::Color(225, 248, 255));
    subtitulo_.setColor(sf::Color(125, 230, 205));

    for (int i = 0; i < NUM_GENES_HISTORIA; ++i)
    {
        const int col = i % 2;
        const int fila = i / 2;
        const float w = (i == NUM_GENES_HISTORIA - 1) ? 730.0f : 355.0f;
        const float x = 44.0f + static_cast<float>(col) * 375.0f;
        const float y = 112.0f + static_cast<float>(fila) * 124.0f;
        tarjetasGenes_[static_cast<std::size_t>(i)] = sf::FloatRect(x, y, w, 108.0f);
    }

    auto* btnVolver = new Boton(app.recursos(), "Volver a Cabina",
                                sf::Vector2f(Config::ANCHO_VENTANA - 210.0f, 658.0f),
                                [this] { app_.irA(EstadoApp::CabinaNave); },
                                "ui/boton_almacen_volver", sf::Vector2u(64, 11));
    btnVolver->setColorTinte(sf::Color(145, 220, 255));
    botones_.emplace_back(btnVolver);
}

void PantallaAlmacen::procesarEvento(const sf::Event& evento)
{
    if (evento.type == sf::Event::KeyPressed && evento.key.code == sf::Keyboard::Escape)
    {
        app_.irA(EstadoApp::CabinaNave);
        return;
    }

    for (auto& b : botones_)
        b->procesarEvento(evento);

    if (evento.type == sf::Event::MouseButtonPressed && evento.mouseButton.button == sf::Mouse::Left)
    {
        const sf::Vector2f mp(static_cast<float>(evento.mouseButton.x),
                              static_cast<float>(evento.mouseButton.y));
        for (int i = 0; i < NUM_GENES_HISTORIA; ++i)
        {
            if (tarjetasGenes_[static_cast<std::size_t>(i)].contains(mp))
            {
                const GenHistoria g = genHistoriaPorIndice(i);
                if (app_.historia().tieneGenDescubierto(g))
                    app_.historia().setGenSeleccionadoReplicar(g);
            }
        }
    }
}

void PantallaAlmacen::actualizar(float dt)
{
    tiempo_ += dt;
}

void PantallaAlmacen::dibujar(sf::RenderTarget& destino)
{
    const float w = static_cast<float>(Config::ANCHO_VENTANA);
    const float h = static_cast<float>(Config::ALTO_VENTANA);
    const auto& hst = app_.historia();
    const auto& fuente = app_.recursos().fuente();

    sf::RectangleShape fondo(sf::Vector2f(w, h));
    fondo.setFillColor(sf::Color(12, 19, 34));
    destino.draw(fondo);

    for (int i = 0; i < NUM_GENES_HISTORIA; ++i)
    {
        const sf::FloatRect r = tarjetasGenes_[static_cast<std::size_t>(i)];
        const GenHistoria g = genHistoriaPorIndice(i);
        const InfoGenHistoria info = infoDeGenHistoria(g);
        const bool descubierto = hst.tieneGenDescubierto(g);
        const bool seleccionado = (hst.genSeleccionadoReplicar() == g);

        sf::RectangleShape card(sf::Vector2f(r.width, r.height));
        card.setPosition(r.left, r.top);
        card.setFillColor(descubierto ? sf::Color(18, 30, 50) : sf::Color(15, 20, 32));
        card.setOutlineThickness(seleccionado ? 3.5f : 2.0f);
        card.setOutlineColor(seleccionado ? sf::Color(255, 230, 90)
                           : descubierto  ? info.color
                                          : sf::Color(55, 68, 92));
        destino.draw(card);

        const sf::Texture& texBichito = app_.arte().bichito();
        sf::Sprite spB(texBichito);
        spB.setOrigin(texBichito.getSize().x / 2.0f, texBichito.getSize().y / 2.0f);
        spB.setScale(3.4f, 3.4f);
        spB.setPosition(r.left + 44.0f, r.top + r.height / 2.0f);
        spB.setColor(descubierto ? info.color : sf::Color(45, 55, 72));
        destino.draw(spB);

        sf::Text nombre(utf8(descubierto ? info.nombre : "GEN BLOQUEADO [???]"), fuente, 15);
        nombre.setPosition(r.left + 80.0f, r.top + 12.0f);
        nombre.setFillColor(descubierto ? info.color : sf::Color(120, 135, 160));
        destino.draw(nombre);

        std::string desc = descubierto ? info.descripcion
                         : (info.esPortadorFinal ? "Explora Eridani IX para descubrir el Gen Portador"
                                                 : "Explora planetas y observa\nmutaciones para desbloquear");
        sf::Text txtDesc(utf8(desc), fuente, 11);
        txtDesc.setPosition(r.left + 80.0f, r.top + 38.0f);
        txtDesc.setFillColor(descubierto ? sf::Color(215, 232, 245) : sf::Color(105, 118, 140));
        destino.draw(txtDesc);

        if (descubierto)
        {
            sf::Text estado(utf8(seleccionado ? "[ACTIVO PARA REPLICAR]" : "Clic para seleccionar"), fuente, 10);
            estado.setPosition(r.left + 80.0f, r.top + 82.0f);
            estado.setFillColor(seleccionado ? sf::Color(255, 230, 90) : sf::Color(125, 195, 190));
            destino.draw(estado);
        }
    }

    sf::RectangleShape panelDer(sf::Vector2f(436.0f, 505.0f));
    panelDer.setPosition(804.0f, 112.0f);
    panelDer.setFillColor(sf::Color(15, 24, 42));
    panelDer.setOutlineThickness(2.5f);
    panelDer.setOutlineColor(sf::Color(85, 195, 215));
    destino.draw(panelDer);

    const sf::Texture& texAstro = app_.arte().astronauta();
    sf::Sprite spAstro(texAstro);
    spAstro.setOrigin(texAstro.getSize().x / 2.0f, texAstro.getSize().y / 2.0f);
    spAstro.setScale(5.0f, 5.0f);
    spAstro.setPosition(900.0f, 205.0f + std::sin(tiempo_ * 2.0f) * 3.0f);
    destino.draw(spAstro);

    sf::Text tituloCap(utf8("CÁPSULA DE MIGRACIÓN"), fuente, 16);
    tituloCap.setPosition(975.0f, 142.0f);
    tituloCap.setFillColor(sf::Color(125, 240, 215));
    destino.draw(tituloCap);

    sf::Text cuentaCap(utf8("A bordo: " + std::to_string(hst.bichitosEnNave().size()) +
                            " / " + std::to_string(EstadoHistoria::CAPACIDAD_NAVE)), fuente, 14);
    cuentaCap.setPosition(975.0f, 174.0f);
    cuentaCap.setFillColor(sf::Color(225, 240, 255));
    destino.draw(cuentaCap);

    sf::Text ayudaCap(utf8("Embarca bichitos en un\nplaneta y suéltalos en\notro para migrarlos."), fuente, 12);
    ayudaCap.setPosition(975.0f, 206.0f);
    ayudaCap.setFillColor(sf::Color(165, 190, 215));
    destino.draw(ayudaCap);

    sf::RectangleShape cajaCap(sf::Vector2f(396.0f, 178.0f));
    cajaCap.setPosition(824.0f, 294.0f);
    cajaCap.setFillColor(sf::Color(9, 15, 28));
    cajaCap.setOutlineThickness(2.0f);
    cajaCap.setOutlineColor(sf::Color(60, 140, 165));
    destino.draw(cajaCap);

    const auto& enNave = hst.bichitosEnNave();
    const sf::Texture& texBichito = app_.arte().bichito();
    if (enNave.empty())
    {
        sf::Text vacio(utf8("Cápsula vacía\nBaja a un planeta para embarcar bichitos."), fuente, 13);
        vacio.setPosition(855.0f, 360.0f);
        vacio.setFillColor(sf::Color(120, 140, 165));
        destino.draw(vacio);
    }
    else
    {
        for (std::size_t i = 0; i < enNave.size(); ++i)
        {
            const int col = static_cast<int>(i % 5);
            const int fila = static_cast<int>(i / 5);
            sf::Sprite sp(texBichito);
            sp.setOrigin(texBichito.getSize().x / 2.0f, texBichito.getSize().y / 2.0f);
            sp.setScale(2.5f, 2.5f);
            sp.setPosition(864.0f + col * 76.0f, 322.0f + fila * 40.0f + std::sin(tiempo_ * 3.0f + i) * 2.0f);
            sp.setColor(colorBichitoGuardado(enNave[i]));
            destino.draw(sp);
        }
    }

    sf::Text metaTitulo(utf8("PROTOCOLO REGRESO A CASA:"), fuente, 14);
    metaTitulo.setPosition(826.0f, 492.0f);
    metaTitulo.setFillColor(sf::Color(255, 225, 95));
    destino.draw(metaTitulo);

    std::string linea1 = (hst.combustible() >= EstadoHistoria::COMBUSTIBLE_META_CASA ? "[OK] " : "[  ] ") +
                         std::string("Combustible: ") + std::to_string(static_cast<int>(hst.combustible())) + "/500";
    std::string linea2 = (hst.tieneGenPortador() ? "[OK] " : "[  ] ") + std::string("Gen Portador obtenido");

    sf::Text tMeta1(utf8(linea1), fuente, 13);
    tMeta1.setPosition(826.0f, 522.0f);
    tMeta1.setFillColor(hst.combustible() >= EstadoHistoria::COMBUSTIBLE_META_CASA
                            ? sf::Color(120, 245, 165)
                            : sf::Color(210, 220, 235));
    destino.draw(tMeta1);

    sf::Text tMeta2(utf8(linea2), fuente, 13);
    tMeta2.setPosition(826.0f, 550.0f);
    tMeta2.setFillColor(hst.tieneGenPortador() ? sf::Color(255, 225, 85) : sf::Color(255, 140, 140));
    destino.draw(tMeta2);

    titulo_.dibujar(destino);
    subtitulo_.dibujar(destino);
    for (const auto& b : botones_)
        b->dibujar(destino);
}
