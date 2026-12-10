/**
 * @file PantallaMapa.cpp
 * @brief Implementación del mapa galáctico interactivo con visualización de rutas óptimas de Dijkstra.
 */
#include "gui/PantallaMapa.h"
#include "gui/Aplicacion.h"
#include "gui/Config.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <sstream>

namespace
{
    sf::String utf8(const std::string& texto)
    {
        return sf::String::fromUtf8(texto.begin(), texto.end());
    }

    // Punto sobre curva cuadrática de Bézier (permite rodear visualmente agujeros negros / meteoritos)
    sf::Vector2f puntoBezier(sf::Vector2f p0, sf::Vector2f p1, sf::Vector2f p2, float t)
    {
        const float u = 1.0f - t;
        return sf::Vector2f(u * u * p0.x + 2.0f * u * t * p1.x + t * t * p2.x,
                            u * u * p0.y + 2.0f * u * t * p1.y + t * t * p2.y);
    }

    sf::Vector2f puntoControl(sf::Vector2f a, sf::Vector2f b, float curvatura)
    {
        const sf::Vector2f mid((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f);
        const float dx = b.x - a.x;
        const float dy = b.y - a.y;
        const float len = std::max(1.0f, std::sqrt(dx * dx + dy * dy));
        const float nx = -dy / len;
        const float ny = dx / len;
        return sf::Vector2f(mid.x + nx * curvatura, mid.y + ny * curvatura);
    }

    std::string envolverTexto(const std::string& texto, std::size_t maxChars)
    {
        std::string res;
        std::size_t linea = 0;
        std::istringstream iss(texto);
        std::string palabra;
        while (iss >> palabra)
        {
            if (linea > 0 && linea + 1 + palabra.size() > maxChars)
            {
                res += "\n";
                linea = 0;
            }
            if (linea > 0)
            {
                res += " ";
                ++linea;
            }
            res += palabra;
            linea += palabra.size();
        }
        return res;
    }
}

PantallaMapa::PantallaMapa(Aplicacion& app)
    : Pantalla(app),
      tiempo_(0.0f),
      planetaSeleccionado_(app.historia().planetaActual()),
      mostrarDijkstra_(false),
      tiempoAviso_(0.0f),
      btnViajar_(nullptr),
      btnDijkstra_(nullptr),
      titulo_(app.recursos(), "MAPA GALÁCTICO · GRAFO DE RUTAS", 22,
              sf::Vector2f(455.0f, 30.0f), Etiqueta::Alineacion::Centro),
      subtitulo_(app.recursos(), "Clic en un planeta para inspeccionar · Usa Dijkstra para ver el menor gasto de combustible", 12,
                 sf::Vector2f(455.0f, 58.0f), Etiqueta::Alineacion::Centro)
{
    titulo_.setColor(sf::Color(225, 248, 255));
    subtitulo_.setColor(sf::Color(115, 225, 205));

    for (int i = 0; i < 110; ++i)
    {
        Estrella e;
        e.x = 18.0f + static_cast<float>(std::rand() % 875);
        e.y = 82.0f + static_cast<float>(std::rand() % 615);
        e.tam = (i % 6 == 0) ? 4.0f : 2.0f;
        e.fase = static_cast<float>(std::rand() % 628) / 100.0f;
        estrellas_.push_back(e);
    }

    const float panelCx = 1090.0f;
    const sf::Vector2u tamBtn(74, 11); // 296x44 px

    btnDijkstra_ = new Boton(app.recursos(), "Ruta Óptima (Dijkstra)",
                             sf::Vector2f(panelCx, 540.0f), [this] { calcularDijkstra(); },
                             "ui/boton_mapa_dijkstra", tamBtn);
    btnDijkstra_->setColorTinte(sf::Color(255, 220, 95));
    botones_.emplace_back(btnDijkstra_);

    btnViajar_ = new Boton(app.recursos(), "Viajar a Planeta",
                           sf::Vector2f(panelCx, 598.0f), [this] { intentarViajarASeleccionado(); },
                           "ui/boton_mapa_viajar", tamBtn);
    btnViajar_->setColorTinte(sf::Color(110, 240, 195));
    botones_.emplace_back(btnViajar_);

    auto* btnCabina = new Boton(app.recursos(), "Volver a Cabina",
                                sf::Vector2f(panelCx, 656.0f), [this] { app_.irA(EstadoApp::CabinaNave); },
                                "ui/boton_mapa_volver", tamBtn);
    btnCabina->setColorTinte(sf::Color(175, 205, 235));
    botones_.emplace_back(btnCabina);
}

bool PantallaMapa::aristaEstaEnDijkstra(int u, int v) const
{
    if (!mostrarDijkstra_ || !resultadoDijkstra_.alcanzable || resultadoDijkstra_.camino.size() < 2)
        return false;

    for (std::size_t i = 0; i + 1 < resultadoDijkstra_.camino.size(); ++i)
    {
        const int a = resultadoDijkstra_.camino[i];
        const int b = resultadoDijkstra_.camino[i + 1];
        if ((a == u && b == v) || (a == v && b == u))
            return true;
    }
    return false;
}

void PantallaMapa::calcularDijkstra()
{
    const int origen = app_.historia().planetaActual();
    if (planetaSeleccionado_ == origen)
    {
        mostrarDijkstra_ = false;
        mensajeAviso_ = "Selecciona otro planeta para calcular la ruta óptima con Dijkstra";
        tiempoAviso_ = 2.6f;
        return;
    }

    resultadoDijkstra_ = app_.historia().grafo().dijkstra(origen, planetaSeleccionado_);
    mostrarDijkstra_ = resultadoDijkstra_.alcanzable;
    if (mostrarDijkstra_)
    {
        mensajeAviso_ = "Dijkstra: ruta mínima calculada (" + std::to_string(resultadoDijkstra_.costoTotal) + " fuel)";
        tiempoAviso_ = 3.2f;
    }
}

void PantallaMapa::intentarViajarASeleccionado()
{
    auto& h = app_.historia();
    const int origen = h.planetaActual();

    if (planetaSeleccionado_ == origen)
    {
        mensajeAviso_ = "Ya estás en órbita de " + h.planeta(origen).nombre;
        tiempoAviso_ = 2.2f;
        return;
    }

    int siguienteSalto = planetaSeleccionado_;
    AristaRuta arista;
    if (!h.grafo().obtenerArista(origen, planetaSeleccionado_, arista))
    {
        // Si no es vecino directo, pero Dijkstra está activo, permitimos dar el primer salto de la ruta
        if (mostrarDijkstra_ && resultadoDijkstra_.alcanzable && resultadoDijkstra_.camino.size() >= 2)
        {
            siguienteSalto = resultadoDijkstra_.camino[1];
            h.grafo().obtenerArista(origen, siguienteSalto, arista);
        }
        else
        {
            mensajeAviso_ = "No hay ruta directa. Elige un vecino conectado o usa Dijkstra.";
            tiempoAviso_ = 3.0f;
            return;
        }
    }

    if (h.combustible() + 0.001f < static_cast<float>(arista.costoCombustible))
    {
        mensajeAviso_ = "Combustible insuficiente (" + std::to_string(arista.costoCombustible) +
                        " necesarios). Baja al planeta para generar más.";
        tiempoAviso_ = 3.2f;
        return;
    }

    if (h.bichitosEnNave().empty() && h.planeta(siguienteSalto).colonia.empty())
    {
        mensajeAviso_ = "Advertencia: nave vacía y el destino no tiene colonia";
        tiempoAviso_ = 3.0f;
    }

    h.ejecutarViajeDirecto(siguienteSalto);

    DatosTransicion t;
    t.tipo = TipoTransicion::ViajeEspacial;
    t.destino = EstadoApp::CabinaNave;
    t.planetaOrigen = origen;
    t.planetaDestino = siguienteSalto;
    t.obstaculo = arista.obstaculo;
    t.titulo = "VIAJANDO A " + h.planeta(siguienteSalto).nombre;
    t.subtitulo = nombreObstaculo(arista.obstaculo) + " · -" + std::to_string(arista.costoCombustible) + " combustible";
    app_.irConTransicion(t);
}

void PantallaMapa::procesarEvento(const sf::Event& evento)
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
        const float mx = static_cast<float>(evento.mouseButton.x);
        const float my = static_cast<float>(evento.mouseButton.y);

        for (int i = 0; i < EstadoHistoria::NUM_PLANETAS; ++i)
        {
            const sf::Vector2f pos = app_.historia().planeta(i).posMapa;
            const float dx = mx - pos.x;
            const float dy = my - pos.y;
            if (dx * dx + dy * dy <= 42.0f * 42.0f)
            {
                planetaSeleccionado_ = i;
                mostrarDijkstra_ = false;
                break;
            }
        }
    }
}

void PantallaMapa::actualizar(float dt)
{
    tiempo_ += dt;
    if (tiempoAviso_ > 0.0f)
        tiempoAviso_ = std::max(0.0f, tiempoAviso_ - dt);

    const auto& h = app_.historia();
    AristaRuta arista;
    if (planetaSeleccionado_ == h.planetaActual())
    {
        btnViajar_->setTexto("En Órbita Actual");
        btnViajar_->setColorTinte(sf::Color(145, 160, 180));
    }
    else if (h.grafo().obtenerArista(h.planetaActual(), planetaSeleccionado_, arista))
    {
        btnViajar_->setTexto("Viajar (-" + std::to_string(arista.costoCombustible) + " fuel)");
        btnViajar_->setColorTinte(h.combustible() >= static_cast<float>(arista.costoCombustible)
                                      ? sf::Color(105, 245, 190)
                                      : sf::Color(245, 125, 125));
    }
    else if (mostrarDijkstra_ && resultadoDijkstra_.alcanzable && resultadoDijkstra_.camino.size() >= 2)
    {
        const int sig = resultadoDijkstra_.camino[1];
        h.grafo().obtenerArista(h.planetaActual(), sig, arista);
        btnViajar_->setTexto("Ir a " + h.planeta(sig).nombre + " (-" + std::to_string(arista.costoCombustible) + ")");
        btnViajar_->setColorTinte(sf::Color(255, 225, 95));
    }
    else
    {
        btnViajar_->setTexto("Sin Ruta Directa");
        btnViajar_->setColorTinte(sf::Color(150, 155, 175));
    }
}

void PantallaMapa::dibujar(sf::RenderTarget& destino)
{
    const float w = static_cast<float>(Config::ANCHO_VENTANA);
    const float h = static_cast<float>(Config::ALTO_VENTANA);
    const auto& hst = app_.historia();
    const auto& grafo = hst.grafo();
    const auto& fuente = app_.recursos().fuente();

    // 1. Fondo espacial del mapa
    sf::RectangleShape fondo(sf::Vector2f(w, h));
    fondo.setFillColor(sf::Color(8, 12, 26));
    destino.draw(fondo);

    // Marco izquierdo (carta estelar)
    sf::RectangleShape carta(sf::Vector2f(884.0f, 622.0f));
    carta.setPosition(14.0f, 80.0f);
    carta.setFillColor(sf::Color(6, 10, 22));
    carta.setOutlineThickness(3.0f);
    carta.setOutlineColor(sf::Color(55, 130, 165));
    destino.draw(carta);

    // Estrellas pixeladas
    for (const auto& e : estrellas_)
    {
        const float brillo = 0.5f + 0.5f * std::sin(tiempo_ * 2.2f + e.fase);
        sf::RectangleShape s(sf::Vector2f(e.tam, e.tam));
        s.setPosition(std::round(e.x), std::round(e.y));
        s.setFillColor(sf::Color(195, 225, 255, static_cast<sf::Uint8>(195.0f * brillo)));
        destino.draw(s);
    }

    // 2. Dibujar aristas (rutas entre planetas) sin duplicar (u < v)
    for (int u = 0; u < grafo.cantidadNodos(); ++u)
    {
        const auto& vecinos = grafo.vecinosDe(u);
        for (int i = 0; i < vecinos.longitud(); ++i)
        {
            const AristaRuta a = vecinos.obtener(i);
            const int v = a.destino;
            if (u >= v)
                continue;

            const sf::Vector2f p0 = hst.planeta(u).posMapa;
            const sf::Vector2f p2 = hst.planeta(v).posMapa;
            const sf::Vector2f ctrl = puntoControl(p0, p2, a.curvatura);
            const bool enDijkstra = aristaEstaEnDijkstra(u, v);
            const bool esVecinoActual = (u == hst.planetaActual() || v == hst.planetaActual());

            sf::Color colorRuta = enDijkstra     ? sf::Color(255, 225, 75)
                                : esVecinoActual ? sf::Color(90, 220, 210, 210)
                                                 : sf::Color(80, 115, 155, 145);

            // Puntos pixelados a lo largo de la curva
            const int pasos = 26;
            const float tamPunto = enDijkstra ? 6.0f : 4.0f;
            for (int k = 2; k <= pasos - 2; ++k)
            {
                const float t = static_cast<float>(k) / static_cast<float>(pasos);
                const sf::Vector2f pt = puntoBezier(p0, ctrl, p2, t);
                sf::RectangleShape dot(sf::Vector2f(tamPunto, tamPunto));
                dot.setOrigin(tamPunto / 2.0f, tamPunto / 2.0f);
                dot.setPosition(std::round(pt.x), std::round(pt.y));
                dot.setFillColor(colorRuta);
                destino.draw(dot);
            }

            // Icono pixel art del obstáculo (si hay) cerca del punto medio
            const sf::Vector2f medioCurva = puntoBezier(p0, ctrl, p2, 0.5f);
            if (a.obstaculo != ObstaculoRuta::Despejado)
            {
                // El obstáculo se dibuja en el interior de la curva (la ruta lo rodea!)
                const sf::Vector2f medioRecto((p0.x + p2.x) * 0.5f, (p0.y + p2.y) * 0.5f);
                const sf::Vector2f posObs = (a.obstaculo == ObstaculoRuta::AgujeroNegro)
                                                ? medioRecto
                                                : sf::Vector2f((medioRecto.x + medioCurva.x) * 0.5f,
                                                               (medioRecto.y + medioCurva.y) * 0.5f);

                const sf::Texture& texObs = app_.arte().obstaculo(a.obstaculo);
                sf::Sprite spObs(texObs);
                spObs.setOrigin(texObs.getSize().x / 2.0f, texObs.getSize().y / 2.0f);
                spObs.setScale(1.65f, 1.65f);
                spObs.setPosition(std::round(posObs.x), std::round(posObs.y));
                destino.draw(spObs);
            }

            // Insignia con el costo de combustible en la ruta
            sf::RectangleShape badge(sf::Vector2f(36.0f, 18.0f));
            badge.setOrigin(18.0f, 9.0f);
            badge.setPosition(std::round(medioCurva.x), std::round(medioCurva.y));
            badge.setFillColor(enDijkstra ? sf::Color(55, 42, 10, 235) : sf::Color(12, 20, 38, 225));
            badge.setOutlineThickness(1.5f);
            badge.setOutlineColor(colorRuta);
            destino.draw(badge);

            sf::Text txtCosto(std::to_string(a.costoCombustible), fuente, 11);
            txtCosto.setFillColor(enDijkstra ? sf::Color(255, 235, 110) : sf::Color(220, 240, 255));
            const sf::FloatRect tb = txtCosto.getLocalBounds();
            txtCosto.setOrigin(tb.left + tb.width / 2.0f, tb.top + tb.height / 2.0f);
            txtCosto.setPosition(std::round(medioCurva.x), std::round(medioCurva.y));
            destino.draw(txtCosto);
        }
    }

    // 3. Dibujar los 8 planetas en pixel art
    for (int i = 0; i < EstadoHistoria::NUM_PLANETAS; ++i)
    {
        const auto& p = hst.planeta(i);
        const bool esActual = (i == hst.planetaActual());
        const bool esSel = (i == planetaSeleccionado_);

        if (esSel || esActual)
        {
            const float radio = 34.0f + std::sin(tiempo_ * 5.0f) * 2.5f;
            const sf::Color cAnillo = esSel ? sf::Color(255, 225, 85) : sf::Color(90, 245, 210);
            const int pasos = 24;
            for (int k = 0; k < pasos; ++k)
            {
                const float ang = (static_cast<float>(k) / static_cast<float>(pasos)) * 6.283185f + tiempo_ * 0.8f;
                sf::RectangleShape pxAnillo(sf::Vector2f(4.0f, 4.0f));
                pxAnillo.setPosition(std::floor((p.posMapa.x + std::cos(ang) * radio) / 4.0f) * 4.0f,
                                     std::floor((p.posMapa.y + std::sin(ang) * radio) / 4.0f) * 4.0f);
                pxAnillo.setFillColor(cAnillo);
                destino.draw(pxAnillo);
            }
        }

        const sf::Texture& tex = app_.arte().planeta(i);
        sf::Sprite sp(tex);
        sp.setOrigin(tex.getSize().x / 2.0f, tex.getSize().y / 2.0f);
        sp.setScale(1.75f, 1.75f);
        sp.setPosition(std::round(p.posMapa.x), std::round(p.posMapa.y));
        destino.draw(sp);

        // Nombre debajo del planeta
        sf::Text nom(utf8(p.nombre), fuente, 12);
        nom.setFillColor(esSel ? sf::Color(255, 235, 125)
                       : esActual ? sf::Color(115, 245, 215)
                                  : sf::Color(210, 228, 245));
        const sf::FloatRect nb = nom.getLocalBounds();
        nom.setOrigin(nb.left + nb.width / 2.0f, 0.0f);
        nom.setPosition(std::round(p.posMapa.x), std::round(p.posMapa.y + 34.0f));
        destino.draw(nom);

        // Nave pixel art orbitando el planeta actual
        if (esActual)
        {
            const sf::Texture& texNave = app_.arte().nave();
            sf::Sprite spNave(texNave);
            spNave.setOrigin(texNave.getSize().x / 2.0f, texNave.getSize().y / 2.0f);
            spNave.setScale(1.5f, 1.5f);
            const float angOrb = tiempo_ * 2.2f;
            spNave.setPosition(std::round(p.posMapa.x + std::cos(angOrb) * 38.0f),
                               std::round(p.posMapa.y + std::sin(angOrb) * 26.0f));
            const float tangenteX = -std::sin(angOrb) * 38.0f;
            const float tangenteY = std::cos(angOrb) * 26.0f;
            spNave.setRotation(std::atan2(tangenteY, tangenteX) * 180.0f / 3.1415926535f);
            destino.draw(spNave);
        }
    }

    // Leyenda compacta abajo en la carta estelar
    sf::Text leyenda(utf8("Obstáculos: Meteoritos / Agujero Negro (desvío caro) / Nebulosa / Tormenta Solar"), fuente, 11);
    leyenda.setPosition(28.0f, 678.0f);
    leyenda.setFillColor(sf::Color(150, 178, 208));
    destino.draw(leyenda);

    // 4. Panel derecho: Ficha de características del planeta seleccionado
    sf::RectangleShape panel(sf::Vector2f(356.0f, 622.0f));
    panel.setPosition(912.0f, 80.0f);
    panel.setFillColor(sf::Color(13, 21, 38));
    panel.setOutlineThickness(3.0f);
    panel.setOutlineColor(sf::Color(70, 175, 195));
    destino.draw(panel);

    const auto& ps = hst.planeta(planetaSeleccionado_);
    const sf::Texture& texPreview = app_.arte().planeta(planetaSeleccionado_);
    sf::Sprite spPrev(texPreview);
    spPrev.setOrigin(texPreview.getSize().x / 2.0f, texPreview.getSize().y / 2.0f);
    spPrev.setScale(2.7f, 2.7f);
    spPrev.setPosition(1090.0f, 146.0f);
    destino.draw(spPrev);

    sf::Text txtNom(utf8(ps.nombre), fuente, 20);
    txtNom.setFillColor(sf::Color(245, 250, 255));
    const sf::FloatRect tbNom = txtNom.getLocalBounds();
    txtNom.setOrigin(tbNom.left + tbNom.width / 2.0f, 0.0f);
    txtNom.setPosition(1090.0f, 204.0f);
    destino.draw(txtNom);

    sf::Text txtSub(utf8(ps.subtitulo), fuente, 11);
    txtSub.setFillColor(sf::Color(115, 230, 205));
    const sf::FloatRect tbSub = txtSub.getLocalBounds();
    txtSub.setOrigin(tbSub.left + tbSub.width / 2.0f, 0.0f);
    txtSub.setPosition(1090.0f, 232.0f);
    destino.draw(txtSub);

    sf::Text txtDesc(utf8(envolverTexto(ps.descripcion, 34)), fuente, 11);
    txtDesc.setFillColor(sf::Color(200, 218, 235));
    txtDesc.setPosition(930.0f, 260.0f);
    destino.draw(txtDesc);

    const InfoGenHistoria infoGen = infoDeGenHistoria(ps.genNativo);
    sf::Text txtInfo(utf8(
        "Eventos naturales:\n  " + ps.peligrosTexto +
        "\n\nGen nativo: " + infoGen.nombre +
        "\nColonia guardada: " + std::to_string(ps.colonia.size()) + " bichitos" +
        "\nTu combustible: " + std::to_string(static_cast<int>(hst.combustible())) + " fuel"),
        fuente, 11);
    txtInfo.setFillColor(sf::Color(225, 236, 248));
    txtInfo.setPosition(930.0f, 342.0f);
    destino.draw(txtInfo);

    if (mostrarDijkstra_ && resultadoDijkstra_.alcanzable)
    {
        std::string rutaTxt = "Dijkstra (" + std::to_string(resultadoDijkstra_.costoTotal) + " fuel):\n";
        for (std::size_t i = 0; i < resultadoDijkstra_.camino.size(); ++i)
        {
            rutaTxt += hst.planeta(resultadoDijkstra_.camino[i]).nombre;
            if (i + 1 < resultadoDijkstra_.camino.size())
                rutaTxt += " -> ";
        }
        sf::Text txtDijk(utf8(envolverTexto(rutaTxt, 34)), fuente, 11);
        txtDijk.setFillColor(sf::Color(255, 230, 95));
        txtDijk.setPosition(930.0f, 456.0f);
        destino.draw(txtDijk);
    }

    titulo_.dibujar(destino);
    subtitulo_.dibujar(destino);
    for (const auto& b : botones_)
        b->dibujar(destino);

    if (tiempoAviso_ > 0.0f)
    {
        sf::RectangleShape toast(sf::Vector2f(640.0f, 34.0f));
        toast.setOrigin(320.0f, 17.0f);
        toast.setPosition(456.0f, 106.0f);
        toast.setFillColor(sf::Color(16, 28, 48, 235));
        toast.setOutlineThickness(2.0f);
        toast.setOutlineColor(sf::Color(255, 220, 90));
        destino.draw(toast);

        sf::Text txt(utf8(mensajeAviso_), fuente, 12);
        txt.setFillColor(sf::Color(255, 240, 175));
        const sf::FloatRect b = txt.getLocalBounds();
        txt.setOrigin(b.left + b.width / 2.0f, b.top + b.height / 2.0f);
        txt.setPosition(456.0f, 106.0f);
        destino.draw(txt);
    }
}
