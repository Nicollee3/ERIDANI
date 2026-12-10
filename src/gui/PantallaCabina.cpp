/**
 * @file PantallaCabina.cpp
 * @brief Implementación del puente de mando pixel art (Cabina de la nave Bio-Arca).
 */
#include "gui/PantallaCabina.h"
#include "gui/Aplicacion.h"
#include "gui/Config.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <sstream>

namespace
{
    float snap(float v, float paso)
    {
        return std::floor(v / paso) * paso;
    }

    sf::String utf8(const std::string& texto)
    {
        return sf::String::fromUtf8(texto.begin(), texto.end());
    }

    void agregarQuad(sf::VertexArray& va, float x, float y, float w, float h, sf::Color c)
    {
        va.append(sf::Vertex(sf::Vector2f(x, y), c));
        va.append(sf::Vertex(sf::Vector2f(x + w, y), c));
        va.append(sf::Vertex(sf::Vector2f(x + w, y + h), c));
        va.append(sf::Vertex(sf::Vector2f(x, y + h), c));
    }

    void dibujarMarcoPixel(sf::VertexArray& va, float x, float y, float w, float h,
                           sf::Color relleno, sf::Color bordeSup, sf::Color bordeInf)
    {
        agregarQuad(va, x, y, w, h, relleno);
        agregarQuad(va, x, y, w, 4.0f, bordeSup);
        agregarQuad(va, x, y, 4.0f, h, bordeSup);
        agregarQuad(va, x, y + h - 4.0f, w, 4.0f, bordeInf);
        agregarQuad(va, x + w - 4.0f, y, 4.0f, h, bordeInf);
    }
}

PantallaCabina::PantallaCabina(Aplicacion& app)
    : Pantalla(app),
      tiempo_(0.0f),
      btnVolverACasa_(nullptr),
      btnReiniciar_(nullptr),
      tiempoAviso_(0.0f),
      titulo_(app.recursos(), "PUENTE DE MANDO · NAVE BIO-ARCA", 22,
              sf::Vector2f(Config::ANCHO_VENTANA / 2.0f, 70.0f), Etiqueta::Alineacion::Centro),
      subtitulo_(app.recursos(), "Meta: 500 Bio-Combustible + Gen Portador (Eridani IX) para volver a casa", 12,
                 sf::Vector2f(Config::ANCHO_VENTANA / 2.0f, 96.0f), Etiqueta::Alineacion::Centro),
      etPlaneta_(app.recursos(), "", 15, sf::Vector2f(374.0f, 462.0f)),
      etCombustible_(app.recursos(), "", 12, sf::Vector2f(966.0f, 578.0f)),
      etNave_(app.recursos(), "", 11, sf::Vector2f(42.0f, 616.0f)),
      etGenes_(app.recursos(), "", 11, sf::Vector2f(42.0f, 636.0f)),
      etPortador_(app.recursos(), "", 11, sf::Vector2f(42.0f, 656.0f))
{
    titulo_.setColor(sf::Color(225, 250, 255));
    subtitulo_.setColor(sf::Color(110, 235, 210));
    etPlaneta_.setColor(sf::Color(255, 235, 130));
    etCombustible_.setColor(sf::Color(110, 240, 210));
    etNave_.setColor(sf::Color(165, 215, 255));
    etGenes_.setColor(sf::Color(200, 185, 255));

    app.historia().inicializarColoniaTerraNova(app.ajustes().bichitosIniciales);

    for (int i = 0; i < 95; ++i)
    {
        Estrella e;
        e.x = 32.0f + static_cast<float>(std::rand() % (Config::ANCHO_VENTANA - 64));
        e.y = 46.0f + static_cast<float>(std::rand() % 372);
        e.tam = (i % 5 == 0) ? 4.0f : 2.0f;
        e.fase = static_cast<float>(std::rand() % 628) / 100.0f;
        estrellas_.push_back(e);
    }

    const float cx = Config::ANCHO_VENTANA / 2.0f;
    const sf::Vector2u tamBtn(64, 12); // 256x48 px

    // Botones del tablerito central (2x2 + Menú Principal abajo)
    auto* btnBajar = new Boton(app.recursos(), "Bajar al Planeta", sf::Vector2f(cx - 136.0f, 520.0f), [this] {
        DatosTransicion t;
        t.tipo = TipoTransicion::Aterrizaje;
        t.destino = EstadoApp::PlanetaHistoria;
        t.planetaOrigen = app_.historia().planetaActual();
        t.planetaDestino = app_.historia().planetaActual();
        t.titulo = "DESCENDIENDO A " + app_.historia().planetaActualDatos().nombre;
        t.subtitulo = app_.historia().planetaActualDatos().subtitulo;
        app_.irConTransicion(t);
    }, "ui/boton_historia_bajar", tamBtn);
    btnBajar->setColorTinte(sf::Color(100, 245, 195));
    botones_.emplace_back(btnBajar);

    auto* btnMapa = new Boton(app.recursos(), "Mapa Galáctico", sf::Vector2f(cx + 136.0f, 520.0f), [this] {
        app_.irA(EstadoApp::MapaGalactico);
    }, "ui/boton_historia_mapa", tamBtn);
    btnMapa->setColorTinte(sf::Color(120, 200, 255));
    botones_.emplace_back(btnMapa);

    auto* btnAlmacen = new Boton(app.recursos(), "Almacén Astronauta", sf::Vector2f(cx - 136.0f, 582.0f), [this] {
        app_.irA(EstadoApp::AlmacenAstronauta);
    }, "ui/boton_historia_almacen", tamBtn);
    btnAlmacen->setColorTinte(sf::Color(205, 165, 255));
    botones_.emplace_back(btnAlmacen);

    btnVolverACasa_ = new Boton(app.recursos(), "Volver a Casa", sf::Vector2f(cx + 136.0f, 582.0f), [this] {
        if (app_.historia().puedeVolverACasa())
        {
            app_.historia().marcarMisionCompletada();
            DatosTransicion t;
            t.tipo = TipoTransicion::SaltoACasa;
            t.destino = EstadoApp::VictoriaHistoria;
            t.titulo = "INICIANDO SALTO A LA TIERRA";
            t.subtitulo = "Gen Portador activo · Motores astrofágicos al 100%";
            app_.irConTransicion(t);
        }
        else
        {
            mensajeAviso_ = "Necesitas 500 de combustible y el Gen Portador (Eridani IX)";
            tiempoAviso_ = 3.2f;
        }
    }, "ui/boton_historia_casa", tamBtn);
    botones_.emplace_back(btnVolverACasa_);

    auto* btnMenu = new Boton(app.recursos(), "Menú Principal", sf::Vector2f(cx - 136.0f, 646.0f), [this] {
        app_.irA(EstadoApp::Menu);
    }, "ui/boton_historia_menu", sf::Vector2u(54, 10));
    btnMenu->setColorTinte(sf::Color(180, 200, 225));
    botones_.emplace_back(btnMenu);

    btnReiniciar_ = new Boton(app.recursos(), "Reiniciar partida",
        sf::Vector2f(cx + 136.0f, 646.0f), [this] {
            app_.historia().reiniciar();
            app_.historia().inicializarColoniaTerraNova(app_.ajustes().bichitosIniciales);
            mensajeAviso_ = "Nueva partida iniciada";
            tiempoAviso_ = 2.6f;
            app_.irA(EstadoApp::CabinaNave);
        }, "ui/boton_historia_menu", sf::Vector2u(54, 10));
    btnReiniciar_->setColorTinte(sf::Color(255, 120, 120));
    btnReiniciar_->setHabilitado(true);
    botones_.emplace_back(btnReiniciar_);
}

void PantallaCabina::procesarEvento(const sf::Event& evento)
{
    if (evento.type == sf::Event::KeyPressed && evento.key.code == sf::Keyboard::Escape)
    {
        app_.irA(EstadoApp::Menu);
        return;
    }

    for (auto& b : botones_)
        b->procesarEvento(evento);
}

void PantallaCabina::actualizar(float dt)
{
    tiempo_ += dt;
    if (tiempoAviso_ > 0.0f)
        tiempoAviso_ = std::max(0.0f, tiempoAviso_ - dt);

    const auto& h = app_.historia();
    const auto& p = h.planetaActualDatos();

    etPlaneta_.setTexto("ÓRBITA: " + p.nombre + "  (" + std::to_string(p.colonia.size()) + " bichitos)");

    std::ostringstream oss;
    oss << "FUEL: " << std::fixed << std::setprecision(1) << h.combustible()
        << " / " << static_cast<int>(EstadoHistoria::COMBUSTIBLE_META_CASA);
    etCombustible_.setTexto(oss.str());

    etNave_.setTexto("Cápsula: " + std::to_string(h.bichitosEnNave().size()) +
                     "/" + std::to_string(EstadoHistoria::CAPACIDAD_NAVE) + " bichitos");
    etGenes_.setTexto("Genes: " + std::to_string(h.cantidadGenesDescubiertos()) +
                      "/" + std::to_string(NUM_GENES_HISTORIA) +
                      "  ·  Planetas: " + std::to_string(h.planetasVisitados()) + "/8");

    if (h.tieneGenPortador())
    {
        etPortador_.setTexto("Portador: ¡OBTENIDO!");
        etPortador_.setColor(sf::Color(255, 230, 85));
    }
    else
    {
        etPortador_.setTexto("Portador: Pendiente");
        etPortador_.setColor(sf::Color(255, 135, 130));
    }

    if (h.puedeVolverACasa())
        btnVolverACasa_->setColorTinte(sf::Color(255, 225, 85));
    else
        btnVolverACasa_->setColorTinte(sf::Color(135, 145, 165));

    if (h.sinSalida())
    {
        btnReiniciar_->setHabilitado(true);
        if (tiempoAviso_ <= 0.0f)
        {
            mensajeAviso_ = "Callejón sin salida: no quedan bichitos ni combustible suficiente";
            tiempoAviso_ = 3.2f;
        }
    }
}

void PantallaCabina::dibujar(sf::RenderTarget& destino)
{
    const float w = static_cast<float>(Config::ANCHO_VENTANA);
    const float h = static_cast<float>(Config::ALTO_VENTANA);
    const float cx = w / 2.0f;
    const auto& hst = app_.historia();
    const auto& fuente = app_.recursos().fuente();

    // =========================================================================
    // 1. PARABRISAS PANORÁMICO DE LA NAVE HACIA EL ESPACIO
    // =========================================================================
    sf::VertexArray fondo(sf::Quads, 4);
    fondo[0] = sf::Vertex(sf::Vector2f(0.0f, 0.0f), sf::Color(5, 8, 20));
    fondo[1] = sf::Vertex(sf::Vector2f(w, 0.0f), sf::Color(8, 13, 30));
    fondo[2] = sf::Vertex(sf::Vector2f(w, 435.0f), sf::Color(11, 28, 44));
    fondo[3] = sf::Vertex(sf::Vector2f(0.0f, 435.0f), sf::Color(7, 20, 36));
    destino.draw(fondo);

    sf::VertexArray espacioPx(sf::Quads);
    agregarQuad(espacioPx, 130.0f, 128.0f, 360.0f, 64.0f, sf::Color(45, 105, 150, 24));
    agregarQuad(espacioPx, 760.0f, 185.0f, 350.0f, 70.0f, sf::Color(115, 55, 148, 26));

    for (const auto& e : estrellas_)
    {
        const float brillo = 0.5f + 0.5f * std::sin(tiempo_ * 2.4f + e.fase);
        agregarQuad(espacioPx, snap(e.x, 2.0f), snap(e.y, 2.0f), e.tam, e.tam,
                    sf::Color(210, 235, 255, static_cast<sf::Uint8>(220.0f * brillo)));
    }
    destino.draw(espacioPx);

    // Planeta actual orbitando en el centro del parabrisas
    const sf::Texture& texPlaneta = app_.arte().planeta(hst.planetaActual());
    sf::Sprite spPlaneta(texPlaneta);
    spPlaneta.setOrigin(texPlaneta.getSize().x / 2.0f, texPlaneta.getSize().y / 2.0f);
    spPlaneta.setScale(5.6f, 5.6f);
    spPlaneta.setPosition(cx, 262.0f + snap(std::sin(tiempo_ * 1.4f) * 8.0f, 4.0f));
    destino.draw(spPlaneta);

    // Mini sonda orbitando alrededor del planeta
    const sf::Texture& texNave = app_.arte().nave();
    sf::Sprite spSat(texNave);
    spSat.setOrigin(texNave.getSize().x / 2.0f, texNave.getSize().y / 2.0f);
    spSat.setScale(2.0f, 2.0f);
    const float angOrb = tiempo_ * 0.9f;
    spSat.setPosition(cx + std::cos(angOrb) * 185.0f, 262.0f + std::sin(angOrb) * 62.0f);
    const float tangenteX = -std::sin(angOrb) * 185.0f;
    const float tangenteY = std::cos(angOrb) * 62.0f;
    spSat.setRotation(std::atan2(tangenteY, tangenteX) * 180.0f / 3.1415926535f);
    destino.draw(spSat);

    // =========================================================================
    // 2. ESTRUCTURA METÁLICA DE CABINA + EL TABLERITO INFERIOR (3 MÓDULOS)
    // =========================================================================
    sf::VertexArray cabina(sf::Quads);

    // Techo de la cabina
    agregarQuad(cabina, 0.0f, 0.0f, w, 34.0f, sf::Color(22, 32, 52));
    agregarQuad(cabina, 0.0f, 34.0f, w, 6.0f, sf::Color(58, 92, 128));
    agregarQuad(cabina, 0.0f, 40.0f, w, 4.0f, sf::Color(12, 18, 30));

    // Pilares laterales escalonados en pixel art
    for (int step = 0; step < 16; ++step)
    {
        const float y = 40.0f + step * 24.0f;
        const float wPilar = 24.0f + step * 3.0f;
        agregarQuad(cabina, 0.0f, y, wPilar, 24.0f, sf::Color(20, 29, 48));
        agregarQuad(cabina, wPilar, y, 6.0f, 24.0f, sf::Color(58, 92, 128));
        agregarQuad(cabina, w - wPilar, y, wPilar, 24.0f, sf::Color(20, 29, 48));
        agregarQuad(cabina, w - wPilar - 6.0f, y, 6.0f, 24.0f, sf::Color(58, 92, 128));
    }

    // LEDs del techo
    for (int i = 0; i < 6; ++i)
    {
        const bool on = ((static_cast<int>(tiempo_ * 2.5f) + i) % 3) != 0;
        const sf::Color led = (i % 2 == 0)
                                  ? (on ? sf::Color(85, 245, 210) : sf::Color(28, 82, 78))
                                  : (on ? sf::Color(255, 205, 80) : sf::Color(92, 72, 32));
        agregarQuad(cabina, 48.0f + i * 28.0f, 13.0f, 12.0f, 8.0f, led);
        agregarQuad(cabina, w - 60.0f - i * 28.0f, 13.0f, 12.0f, 8.0f, led);
    }

    // Visor holográfico superior para el título
    agregarQuad(cabina, cx - 350.0f, 52.0f, 700.0f, 60.0f, sf::Color(10, 24, 42, 145));
    agregarQuad(cabina, cx - 350.0f, 52.0f, 700.0f, 3.0f, sf::Color(80, 225, 210, 175));
    agregarQuad(cabina, cx - 350.0f, 109.0f, 700.0f, 3.0f, sf::Color(80, 225, 210, 175));

    // Consola inferior ("El Tablerito")
    const float yConsola = 424.0f;
    agregarQuad(cabina, 0.0f, yConsola, w, 8.0f, sf::Color(72, 112, 148));
    agregarQuad(cabina, 0.0f, yConsola + 8.0f, w, 6.0f, sf::Color(38, 60, 88));
    agregarQuad(cabina, 0.0f, yConsola + 14.0f, w, h - yConsola - 14.0f, sf::Color(18, 27, 44));

    for (int i = 0; i < 40; ++i)
    {
        const sf::Color cFranja = (i % 2 == 0) ? sf::Color(55, 195, 190, 120) : sf::Color(26, 42, 66);
        agregarQuad(cabina, i * 32.0f, yConsola + 14.0f, 24.0f, 4.0f, cFranja);
    }

    // Módulo Izquierdo (Radar + Astronauta + Estado)
    dibujarMarcoPixel(cabina, 26.0f, 450.0f, 308.0f, 242.0f,
                      sf::Color(11, 18, 32), sf::Color(56, 130, 155), sf::Color(24, 44, 68));
    dibujarMarcoPixel(cabina, 42.0f, 480.0f, 122.0f, 122.0f,
                      sf::Color(8, 28, 34), sf::Color(40, 155, 145), sf::Color(20, 75, 78));

    // Módulo Central (Botones del Tablero)
    dibujarMarcoPixel(cabina, 348.0f, 450.0f, 584.0f, 242.0f,
                      sf::Color(13, 21, 36), sf::Color(75, 195, 195), sf::Color(30, 62, 86));

    // Módulo Derecho (Osciloscopio + Medidor de Combustible + Palanca)
    dibujarMarcoPixel(cabina, 946.0f, 450.0f, 308.0f, 242.0f,
                      sf::Color(11, 18, 32), sf::Color(56, 130, 155), sf::Color(24, 44, 68));
    dibujarMarcoPixel(cabina, 964.0f, 480.0f, 200.0f, 84.0f,
                      sf::Color(8, 24, 38), sf::Color(65, 165, 205), sf::Color(22, 62, 88));

    // Onda bio-energética en el osciloscopio
    for (int px = 0; px < 44; ++px)
    {
        const float xOnda = 974.0f + px * 4.0f;
        const float yOnda = 522.0f + snap(std::sin(tiempo_ * 5.0f + px * 0.42f) * 20.0f, 4.0f);
        agregarQuad(cabina, xOnda, yOnda, 4.0f, 4.0f, sf::Color(85, 245, 215));
    }

    // Barras LED de combustible real hacia 500
    const float pct = std::clamp(hst.combustible() / EstadoHistoria::COMBUSTIBLE_META_CASA, 0.0f, 1.0f);
    const int ledsActivos = static_cast<int>(std::round(pct * 10.0f));
    for (int i = 0; i < 10; ++i)
    {
        const bool activo = (i < ledsActivos);
        sf::Color cLed = activo
                             ? (pct >= 1.0f ? sf::Color(255, 225, 75) : sf::Color(75, 235, 195))
                             : sf::Color(26, 38, 56);
        agregarQuad(cabina, 966.0f + i * 20.0f, 608.0f, 14.0f, 28.0f, cLed);
    }

    // Palanca de salto espacial en el borde derecho
    agregarQuad(cabina, 1188.0f, 488.0f, 16.0f, 148.0f, sf::Color(24, 36, 56));
    const float yPalanca = hst.puedeVolverACasa() ? 496.0f : (584.0f + snap(std::sin(tiempo_ * 1.4f) * 6.0f, 4.0f));
    const sf::Color cPalanca = hst.puedeVolverACasa() ? sf::Color(255, 215, 65) : sf::Color(235, 95, 85);
    agregarQuad(cabina, 1176.0f, yPalanca, 40.0f, 16.0f, cPalanca);
    agregarQuad(cabina, 1176.0f, yPalanca, 40.0f, 4.0f, sf::Color(255, 240, 190));

    destino.draw(cabina);

    // Radar 100% pixel art en el módulo izquierdo
    const float radCx = 103.0f;
    const float radCy = 541.0f;
    sf::VertexArray radarPx(sf::Quads);
    for (float r : {20.0f, 40.0f})
    {
        const int pasos = static_cast<int>(r * 1.1f);
        for (int k = 0; k < pasos; ++k)
        {
            const float ang = (static_cast<float>(k) / static_cast<float>(pasos)) * 6.283185f;
            agregarQuad(radarPx, snap(radCx + std::cos(ang) * r, 2.0f),
                        snap(radCy + std::sin(ang) * r, 2.0f), 2.0f, 2.0f, sf::Color(55, 195, 175, 155));
        }
    }
    const float angRad = tiempo_ * 1.8f;
    for (int s = 0; s < 22; ++s)
    {
        const float d = static_cast<float>(s) * 2.2f;
        agregarQuad(radarPx, snap(radCx + std::cos(angRad) * d, 2.0f),
                    snap(radCy + std::sin(angRad) * d, 2.0f), 2.0f, 2.0f, sf::Color(125, 255, 220, 225));
    }
    // Blips de planetas en el radar
    agregarQuad(radarPx, radCx - 22.0f, radCy - 14.0f, 4.0f, 4.0f, sf::Color(255, 230, 95, 230));
    agregarQuad(radarPx, radCx + 20.0f, radCy + 12.0f, 4.0f, 4.0f, sf::Color(115, 240, 255, 220));
    destino.draw(radarPx);

    // Astronauta pixel art junto al radar
    const sf::Texture& texAstro = app_.arte().astronauta();
    sf::Sprite spAstro(texAstro);
    spAstro.setOrigin(texAstro.getSize().x / 2.0f, texAstro.getSize().y / 2.0f);
    spAstro.setScale(4.0f, 4.0f);
    spAstro.setPosition(248.0f, 544.0f + snap(std::sin(tiempo_ * 2.2f) * 2.0f, 2.0f));
    destino.draw(spAstro);

    auto dibujarLabel = [&](const std::string& txt, float x, float y, sf::Color c, unsigned int sz = 10) {
        sf::Text t(utf8(txt), fuente, sz);
        t.setPosition(x, y);
        t.setFillColor(c);
        destino.draw(t);
    };

    dibujarLabel("RADAR ORBITAL", 42.0f, 460.0f, sf::Color(105, 235, 210));
    dibujarLabel("BIO-COMBUSTIBLE", 964.0f, 460.0f, sf::Color(115, 220, 250));
    dibujarLabel(hst.puedeVolverACasa() ? "SALTO: ¡LISTO!" : "SALTO: CARGANDO",
                 966.0f, 650.0f, hst.puedeVolverACasa() ? sf::Color(255, 230, 85) : sf::Color(150, 180, 205));

    // Textos y botones del tablero
    titulo_.dibujar(destino);
    subtitulo_.dibujar(destino);
    etPlaneta_.dibujar(destino);
    etCombustible_.dibujar(destino);
    etNave_.dibujar(destino);
    etGenes_.dibujar(destino);
    etPortador_.dibujar(destino);

    for (const auto& b : botones_)
        b->dibujar(destino);

    if (tiempoAviso_ > 0.0f)
    {
        sf::RectangleShape toast(sf::Vector2f(640.0f, 38.0f));
        toast.setOrigin(320.0f, 19.0f);
        toast.setPosition(cx, 396.0f);
        toast.setFillColor(sf::Color(45, 16, 24, 235));
        toast.setOutlineThickness(2.0f);
        toast.setOutlineColor(sf::Color(255, 110, 115));
        destino.draw(toast);

        sf::Text txt(utf8(mensajeAviso_), fuente, 13);
        txt.setFillColor(sf::Color(255, 225, 220));
        const sf::FloatRect b = txt.getLocalBounds();
        txt.setOrigin(b.left + b.width / 2.0f, b.top + b.height / 2.0f);
        txt.setPosition(cx, 396.0f);
        destino.draw(txt);
    }
}
