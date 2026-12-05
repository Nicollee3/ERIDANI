#include "gui/PantallaPlanetaHistoria.h"
#include "gui/Aplicacion.h"
#include "gui/Config.h"
#include <algorithm>
#include <iomanip>
#include <sstream>

namespace
{
    constexpr float X0 = Config::ANCHO_MUNDO;
    constexpr float CX = X0 + Config::ANCHO_BARRA / 2.0f;

    sf::String utf8(const std::string& texto)
    {
        return sf::String::fromUtf8(texto.begin(), texto.end());
    }
}

void PantallaPlanetaHistoria::establecerHerramienta(Herramienta herramienta)
{
    if (herramienta_ == herramienta && herramienta != Herramienta::Comida)
        herramienta = Herramienta::Comida;

    herramienta_ = herramienta;
    bichitosSeleccionados_.clear();
    motor_.limpiarSeleccionBichito();
    panelGenes_.cerrarSelector();

    const bool convirtiendo = herramienta_ == Herramienta::ConvertirFuel;
    if (convirtiendo)
        motor_.setPausa(true);
    etPausa_.setTexto(convirtiendo ? "SELECCION DE FUEL - PAUSA" : "PAUSA");
    btnComida_->setSeleccionado(herramienta_ == Herramienta::Comida);
    btnConvertirFuel_->setSeleccionado(convirtiendo);
    btnEliminarBichito_->setSeleccionado(herramienta_ == Herramienta::EliminarBichito);
    btnConfirmarFuel_->setHabilitado(convirtiendo && !bichitosSeleccionados_.empty());
    btnCancelarFuel_->setHabilitado(convirtiendo);
}

void PantallaPlanetaHistoria::alternarSeleccionBichito(int id)
{
    const auto iter = std::find(bichitosSeleccionados_.begin(), bichitosSeleccionados_.end(), id);
    if (iter == bichitosSeleccionados_.end())
        bichitosSeleccionados_.push_back(id);
    else
        bichitosSeleccionados_.erase(iter);

    btnConfirmarFuel_->setHabilitado(!bichitosSeleccionados_.empty());
}

void PantallaPlanetaHistoria::confirmarConversionFuel()
{
    if (herramienta_ != Herramienta::ConvertirFuel || bichitosSeleccionados_.empty())
        return;

    const float combustible = motor_.convertirBichitosAFuel(bichitosSeleccionados_);
    app_.historia().agregarCombustible(combustible);
    const int cantidad = static_cast<int>(bichitosSeleccionados_.size());
    establecerHerramienta(Herramienta::Comida);
    motor_.setPausa(true);
    mensajeAviso_ = std::to_string(cantidad) + " bichitos convertidos: +" +
                    std::to_string(static_cast<int>(std::round(combustible))) + " fuel";
    tiempoAviso_ = 3.0f;
}

void PantallaPlanetaHistoria::cancelarConversionFuel()
{
    if (herramienta_ != Herramienta::ConvertirFuel)
        return;

    establecerHerramienta(Herramienta::Comida);
    motor_.setPausa(true);
    mensajeAviso_ = "Selección cancelada; ningún bichito fue convertido";
    tiempoAviso_ = 2.5f;
}

PantallaPlanetaHistoria::PantallaPlanetaHistoria(Aplicacion& app)
    : Pantalla(app),
      poblacion_(),
    motor_(poblacion_, sf::Vector2f(Config::ANCHO_MUNDO, Config::ALTO_MUNDO),
           &app.historia().registroGenetico()),
      panelGenes_(app.recursos(), motor_, [this](GenEstatico g) {
          return app_.historia().tieneGenDescubierto(desdeGenEstatico(g)) &&
                 motor_.getNumBichitos() <
                     app_.historia().planetaActualDatos().capacidadMaxima;
      }, [this](GenEstatico gen) { return replicarGenDesdeMenu(gen); }),
      btnPausa_(nullptr),
      btnReplicar_(nullptr),
      btnSoltar_(nullptr),
      btnComida_(nullptr),
      btnConvertirFuel_(nullptr),
      btnEliminarBichito_(nullptr),
      btnConfirmarFuel_(nullptr),
      btnCancelarFuel_(nullptr),
      herramienta_(Herramienta::Comida),
      bichitosSeleccionados_(),
      etPausa_(app.recursos(), "PAUSA", 32, sf::Vector2f(Config::ANCHO_MUNDO / 2.0f, 40.0f),
               Etiqueta::Alineacion::Centro),
      etPlaneta_(app.recursos(), app.historia().planetaActualDatos().nombre, 19,
                 sf::Vector2f(CX, 22.0f), Etiqueta::Alineacion::Centro),
      etCombustible_(app.recursos(), "", 13, sf::Vector2f(X0 + 18.0f, 61.0f)),
      etCargasComida_(app.recursos(), "", 12, sf::Vector2f(X0 + 18.0f, 81.0f)),
      etColonia_(app.recursos(), "", 13, sf::Vector2f(X0 + 18.0f, 103.0f)),
      etNave_(app.recursos(), "", 13, sf::Vector2f(X0 + 18.0f, 123.0f)),
      etGenSel_(app.recursos(), "", 12, sf::Vector2f(X0 + 18.0f, 344.0f)),
      etDesastres_(app.recursos(), "HERRAMIENTAS DE COLONIA", 12, sf::Vector2f(CX, 446.0f),
                   Etiqueta::Alineacion::Centro),
      etFuelSeleccionado_(app.recursos(), "", 12, sf::Vector2f(CX, 590.0f),
                         Etiqueta::Alineacion::Centro),
      tiempoAviso_(0.0f)
{
    etPlaneta_.setColor(sf::Color(255, 232, 130));
    etCombustible_.setColor(sf::Color(100, 240, 205));
    etCargasComida_.setColor(sf::Color(150, 235, 165));
    etColonia_.setColor(sf::Color(145, 215, 255));
    etNave_.setColor(sf::Color(200, 185, 255));
    etGenSel_.setColor(sf::Color(255, 225, 120));
    etDesastres_.setColor(sf::Color(130, 225, 210));
    etFuelSeleccionado_.setColor(sf::Color(125, 245, 160));

    motor_.setBichitosIniciales(app.ajustes().bichitosIniciales);
    motor_.setAgentesCompetencia(app.ajustes().agentesCompetencia);
    motor_.setDuracionEstacion(app.ajustes().duracionEstacion);

    app.historia().inicializarColoniaTerraNova(app.ajustes().bichitosIniciales);
    const auto& p = app.historia().planetaActualDatos();
    motor_.cargarColoniaHistoria(p.colonia, p.desastresPropios, p.genNativo,
                                 p.capacidadMaxima, p.clima, p.nombre);

    const sf::Vector2u tamAncho(58, 9);
    const sf::Vector2u tamMedio(28, 9);

    btnPausa_ = new Boton(app.recursos(), "Pausar", sf::Vector2f(CX, 166.0f),
                          [this] {
                              if (herramienta_ == Herramienta::ConvertirFuel)
                                  motor_.setPausa(true);
                              else
                                  motor_.setPausa(!motor_.estaPausado());
                          },
                          "ui/boton_h_pausa", tamAncho);
    botones_.emplace_back(btnPausa_);

    auto* btnEmbarcar = new Boton(app.recursos(), "Embarcar 5", sf::Vector2f(CX - 60.0f, 220.0f),
                                  [this] { embarcarBichitos(); },
                                  "ui/boton_h_embarcar", tamMedio);
    btnEmbarcar->setColorTinte(sf::Color(115, 225, 255));
    botones_.emplace_back(btnEmbarcar);

    btnSoltar_ = new Boton(app.recursos(), "Soltar Nave", sf::Vector2f(CX + 60.0f, 220.0f),
                           [this] { desembarcarBichitos(); },
                           "ui/boton_h_soltar", tamMedio);
    btnSoltar_->setColorTinte(sf::Color(125, 245, 180));
    botones_.emplace_back(btnSoltar_);

    auto* btnAlmacen = new Boton(app.recursos(), "Almacén de Genes", sf::Vector2f(CX, 274.0f),
                                 [this] {
                                     guardarColonia();
                                     app_.irA(EstadoApp::AlmacenAstronauta);
                                 },
                                 "ui/boton_h_almacen", tamAncho);
    btnAlmacen->setColorTinte(sf::Color(200, 165, 255));
    botones_.emplace_back(btnAlmacen);

    btnReplicar_ = new Boton(app.recursos(), "Replicar Gen (-8 fuel)", sf::Vector2f(CX, 392.0f),
                             [this] { replicarGenSeleccionado(); },
                             "ui/boton_h_replicar", tamAncho);
    btnReplicar_->setColorTinte(sf::Color(255, 215, 105));
    botones_.emplace_back(btnReplicar_);

    btnComida_ = new Boton(app.recursos(), "Comida manual", sf::Vector2f(CX, 480.0f),
                           [this] { establecerHerramienta(Herramienta::Comida); },
                           "ui/boton_h_desastre", tamAncho);
    btnComida_->setColorTinte(sf::Color(125, 235, 165));
    botones_.emplace_back(btnComida_);

    btnConvertirFuel_ = new Boton(app.recursos(), "Convertir a Fuel", sf::Vector2f(CX, 520.0f),
                                  [this] { establecerHerramienta(Herramienta::ConvertirFuel); },
                                  "ui/boton_h_desastre", tamAncho);
    btnConvertirFuel_->setColorTinte(sf::Color(100, 235, 160));
    botones_.emplace_back(btnConvertirFuel_);

    btnEliminarBichito_ = new Boton(app.recursos(), "Eliminar Bichito", sf::Vector2f(CX, 560.0f),
                                    [this] { establecerHerramienta(Herramienta::EliminarBichito); },
                                    "ui/boton_h_desastre", tamAncho);
    btnEliminarBichito_->setColorTinte(sf::Color(255, 125, 125));
    botones_.emplace_back(btnEliminarBichito_);

    const sf::Vector2u tamConfirmar(28, 9);
    btnConfirmarFuel_ = new Boton(app.recursos(), "Confirmar Fuel", sf::Vector2f(CX - 62.0f, 624.0f),
                                  [this] { confirmarConversionFuel(); },
                                  "ui/boton_h_embarcar", tamConfirmar);
    btnConfirmarFuel_->setColorTinte(sf::Color(125, 245, 160));
    btnConfirmarFuel_->setHabilitado(false);
    botones_.emplace_back(btnConfirmarFuel_);

    btnCancelarFuel_ = new Boton(app.recursos(), "Cancelar", sf::Vector2f(CX + 62.0f, 624.0f),
                                 [this] { cancelarConversionFuel(); },
                                 "ui/boton_h_soltar", tamConfirmar);
    btnCancelarFuel_->setHabilitado(false);
    botones_.emplace_back(btnCancelarFuel_);

    auto* btnNave = new Boton(app.recursos(), "Volver a la Nave", sf::Vector2f(CX, 688.0f),
                              [this] { volverANave(); },
                              "ui/boton_h_nave", sf::Vector2u(58, 10));
    btnNave->setColorTinte(sf::Color(150, 210, 255));
    botones_.emplace_back(btnNave);

    establecerHerramienta(Herramienta::Comida);
}

void PantallaPlanetaHistoria::guardarColonia()
{
    app_.historia().planetaActualDatos().colonia = motor_.exportarColoniaHistoria();
}

void PantallaPlanetaHistoria::embarcarBichitos()
{
    auto& h = app_.historia();
    const int espacio = h.espacioLibreNave();
    if (espacio <= 0)
    {
        mensajeAviso_ = "La cápsula de migración está llena (20/20)";
        tiempoAviso_ = 2.6f;
        return;
    }

    const int pedir = std::min(5, espacio);
    auto sacados = motor_.extraerBichitosParaNave(pedir);
    if (sacados.empty())
    {
        mensajeAviso_ = "No hay bichitos disponibles para embarcar";
        tiempoAviso_ = 2.4f;
        return;
    }

    for (const auto& b : sacados)
        h.embarcarBichito(b);

    guardarColonia();

    DatosTransicion t;
    t.tipo = TipoTransicion::MigracionBichitos;
    t.destino = EstadoApp::PlanetaHistoria;
    t.planetaOrigen = h.planetaActual();
    t.planetaDestino = h.planetaActual();
    t.cantidadBichitos = static_cast<int>(sacados.size());
    t.titulo = "MIGRANDO BICHITOS A LA NAVE";
    t.subtitulo = std::to_string(sacados.size()) + " bichitos embarcados en la cápsula espacial";
    app_.irConTransicion(t);
}

void PantallaPlanetaHistoria::desembarcarBichitos()
{
    auto& h = app_.historia();
    const int espacios = std::max(0, h.planetaActualDatos().capacidadMaxima -
                                     motor_.getNumBichitos());
    if (espacios == 0)
    {
        mensajeAviso_ = "Población máxima alcanzada en este planeta";
        tiempoAviso_ = 2.4f;
        return;
    }

    auto llegados = h.desembarcar(espacios);
    if (llegados.empty())
    {
        mensajeAviso_ = "No llevas bichitos en la cápsula de la nave";
        tiempoAviso_ = 2.4f;
        return;
    }

    for (const auto& b : llegados)
        motor_.agregarBichitoHistoria(b);

    guardarColonia();
    mensajeAviso_ = "¡" + std::to_string(llegados.size()) + " bichitos migrados a " +
                    h.planetaActualDatos().nombre + "!";
    tiempoAviso_ = 2.8f;
}

void PantallaPlanetaHistoria::replicarGenSeleccionado()
{
    auto& h = app_.historia();
    if (motor_.getNumBichitos() == 0)
    {
        mensajeAviso_ = "Desembarca bichitos de la nave antes de fundar una colonia";
        tiempoAviso_ = 2.6f;
        return;
    }

    if (motor_.getNumBichitos() >= h.planetaActualDatos().capacidadMaxima)
    {
        mensajeAviso_ = "Población máxima alcanzada en este planeta";
        tiempoAviso_ = 2.6f;
        return;
    }

    const GenHistoria g = h.genSeleccionadoReplicar();
    if (g == GenHistoria::Ninguno)
    {
        mensajeAviso_ = "Primero descubre o selecciona un gen en el Almacén";
        tiempoAviso_ = 2.6f;
        return;
    }

    if (!h.gastarCombustible(EstadoHistoria::COSTO_REPLICAR_GEN))
    {
        mensajeAviso_ = "Necesitas 8 de combustible para replicar un gen";
        tiempoAviso_ = 2.6f;
        return;
    }

    motor_.agregarBichitoHistoria(g);
    mensajeAviso_ = "Gen " + std::string(infoDeGenHistoria(g).nombre) + " replicado en la colonia";
    tiempoAviso_ = 2.5f;
}

bool PantallaPlanetaHistoria::replicarGenDesdeMenu(GenEstatico gen)
{
    auto& h = app_.historia();
    if (motor_.getNumBichitos() == 0)
    {
        mensajeAviso_ = "Desembarca bichitos de la nave antes de fundar una colonia";
        tiempoAviso_ = 2.6f;
        return false;
    }

    if (motor_.getNumBichitos() >= h.planetaActualDatos().capacidadMaxima)
    {
        mensajeAviso_ = "Población máxima alcanzada en este planeta";
        tiempoAviso_ = 2.6f;
        return false;
    }

    if (!h.gastarCombustible(EstadoHistoria::COSTO_REPLICAR_GEN))
    {
        mensajeAviso_ = "Necesitas " +
                        std::to_string(static_cast<int>(EstadoHistoria::COSTO_REPLICAR_GEN)) +
                        " de fuel para replicar ese gen";
        tiempoAviso_ = 2.6f;
        return false;
    }

    motor_.agregarBichito(gen);
    mensajeAviso_ = "Gen " + std::string(infoDeGenHistoria(desdeGenEstatico(gen)).nombre) +
                    " replicado: -" +
                    std::to_string(static_cast<int>(EstadoHistoria::COSTO_REPLICAR_GEN)) +
                    " fuel";
    tiempoAviso_ = 2.5f;
    return true;
}

void PantallaPlanetaHistoria::volverANave()
{
    guardarColonia();
    DatosTransicion t;
    t.tipo = TipoTransicion::Despegue;
    t.destino = EstadoApp::CabinaNave;
    t.planetaOrigen = app_.historia().planetaActual();
    t.planetaDestino = app_.historia().planetaActual();
    t.titulo = "DESPEGANDO HACIA LA ÓRBITA";
    t.subtitulo = "Colonia guardada en " + app_.historia().planetaActualDatos().nombre;
    app_.irConTransicion(t);
}

void PantallaPlanetaHistoria::procesarEvento(const sf::Event& evento)
{
    if (evento.type == sf::Event::KeyPressed)
    {
        if (evento.key.code == sf::Keyboard::Escape)
        {
            if (herramienta_ == Herramienta::ConvertirFuel)
            {
                cancelarConversionFuel();
                return;
            }
            if (herramienta_ == Herramienta::EliminarBichito)
            {
                establecerHerramienta(Herramienta::Comida);
                return;
            }
            if (motor_.cerrarArbolGenetico())
                return;
            if (panelGenes_.cerrarSelector())
                return;
            volverANave();
            return;
        }
        if (evento.key.code == sf::Keyboard::Space)
        {
            if (herramienta_ == Herramienta::ConvertirFuel)
                return;
            motor_.setPausa(!motor_.estaPausado());
        }
    }

    if (motor_.arbolGeneticoAbierto())
    {
        motor_.procesarEvento(evento);
        return;
    }
    if (panelGenes_.procesarEvento(evento))
        return;

    for (auto& b : botones_)
        b->procesarEvento(evento);

    if (evento.type == sf::Event::MouseButtonPressed &&
        evento.mouseButton.button == sf::Mouse::Left &&
        static_cast<float>(evento.mouseButton.x) < Config::ANCHO_MUNDO &&
        static_cast<float>(evento.mouseButton.y) < Config::ALTO_MUNDO)
    {
        const float x = static_cast<float>(evento.mouseButton.x);
        const float y = static_cast<float>(evento.mouseButton.y);
        const int id = motor_.buscarBichito(x, y);

        if (herramienta_ == Herramienta::ConvertirFuel)
        {
            if (id >= 0)
                alternarSeleccionBichito(id);
            return;
        }
        if (herramienta_ == Herramienta::EliminarBichito)
        {
            if (id >= 0 && motor_.sacrificarBichito(id))
            {
                mensajeAviso_ = "Bichito eliminado sin obtener fuel";
                tiempoAviso_ = 2.0f;
            }
            return;
        }
        if (id < 0)
        {
            if (motor_.clicEnPanelGenetica(x, y))
            {
                motor_.procesarEvento(evento);
                return;
            }
            if (app_.historia().consumirCargaComida())
                motor_.procesarEvento(evento);
            else
            {
                mensajeAviso_ = "No quedan cargas de comida manual";
                tiempoAviso_ = 2.0f;
            }
            return;
        }
    }
    motor_.procesarEvento(evento);
}

void PantallaPlanetaHistoria::actualizar(float dt)
{
    if (tiempoAviso_ > 0.0f)
        tiempoAviso_ = std::max(0.0f, tiempoAviso_ - dt);

    app_.historia().actualizarCargasComida(dt);
    motor_.actualizar(dt);

    std::string nuevoGen;
    if (motor_.actualizarMutacionesHistoria(dt, app_.historia(), nuevoGen))
    {
        mensajeAviso_ = "¡NUEVO GEN EN ALMACÉN: " + nuevoGen + "!";
        tiempoAviso_ = 4.0f;
    }

    const auto& h = app_.historia();
    std::ostringstream ossFuel;
    ossFuel << "Fuel: " << std::fixed << std::setprecision(1) << h.combustible()
            << " / " << static_cast<int>(EstadoHistoria::COMBUSTIBLE_META_CASA);
    etCombustible_.setTexto(ossFuel.str());

    std::ostringstream ossComida;
    ossComida << "Comidas disponibles: " << h.cargasComida() << "/"
              << EstadoHistoria::CARGAS_COMIDA_MAXIMAS;
    etCargasComida_.setTexto(ossComida.str());

    etColonia_.setTexto("Población: " + std::to_string(motor_.getNumBichitos()) + " / " +
                        std::to_string(h.planetaActualDatos().capacidadMaxima));
    etNave_.setTexto("En nave: " + std::to_string(h.bichitosEnNave().size()) + "/" +
                     std::to_string(EstadoHistoria::CAPACIDAD_NAVE));

    const GenHistoria gSel = h.genSeleccionadoReplicar();
    etGenSel_.setTexto(std::string("Gen activo: ") +
                       (gSel == GenHistoria::Ninguno ? "Ninguno" : infoDeGenHistoria(gSel).nombre));

    std::ostringstream ossSeleccion;
    if (herramienta_ == Herramienta::ConvertirFuel)
    {
        ossSeleccion << "Seleccion: " << bichitosSeleccionados_.size() << " | Fuel: +"
                     << std::fixed << std::setprecision(1)
                     << motor_.calcularFuelConversion(bichitosSeleccionados_);
    }
    else if (herramienta_ == Herramienta::EliminarBichito)
        ossSeleccion << "Cursor: eliminar bichito (sin fuel)";
    else
        ossSeleccion << "Cursor: colocar comida manual";
    etFuelSeleccionado_.setTexto(ossSeleccion.str());
    btnConfirmarFuel_->setHabilitado(
        herramienta_ == Herramienta::ConvertirFuel && !bichitosSeleccionados_.empty());
    btnCancelarFuel_->setHabilitado(herramienta_ == Herramienta::ConvertirFuel);

    if (motor_.estaPausado())
    {
        btnPausa_->setTexto(herramienta_ == Herramienta::ConvertirFuel
                                ? "Pausa selección"
                                : "Reanudar");
        btnPausa_->setColorTinte(sf::Color(125, 235, 180));
    }
    else
    {
        btnPausa_->setTexto("Pausar");
        btnPausa_->setColorTinte(sf::Color(250, 210, 125));
    }
}

void PantallaPlanetaHistoria::dibujar(sf::RenderTarget& destino)
{
    motor_.dibujar(destino, app_.recursos(), app_.ajustes().mostrarGrafoComida,
                   bichitosSeleccionados_);
    if (motor_.estaPausado())
        etPausa_.dibujar(destino);
    panelGenes_.dibujar(destino);

    sf::RectangleShape panel(sf::Vector2f(Config::ANCHO_BARRA, Config::ALTO_MUNDO));
    panel.setPosition(X0, 0.0f);
    panel.setFillColor(sf::Color(14, 21, 36));
    destino.draw(panel);

    sf::RectangleShape sep(sf::Vector2f(2.0f, Config::ALTO_MUNDO));
    sep.setPosition(X0, 0.0f);
    sep.setFillColor(sf::Color(75, 200, 195, 160));
    destino.draw(sep);

    auto tarjeta = [&](float y, float alto, sf::Color borde) {
        sf::RectangleShape r(sf::Vector2f(Config::ANCHO_BARRA - 24.0f, alto));
        r.setPosition(X0 + 12.0f, y);
        r.setFillColor(sf::Color(9, 15, 28, 210));
        r.setOutlineThickness(1.5f);
        r.setOutlineColor(borde);
        destino.draw(r);
    };

    tarjeta(44.0f, 94.0f, sf::Color(70, 180, 190, 130));
    tarjeta(144.0f, 162.0f, sf::Color(85, 120, 175, 120));
    tarjeta(330.0f, 94.0f, sf::Color(215, 185, 85, 130));
    tarjeta(432.0f, 220.0f, sf::Color(85, 185, 130, 145));

    etPlaneta_.dibujar(destino);
    etCombustible_.dibujar(destino);
    etCargasComida_.dibujar(destino);
    etColonia_.dibujar(destino);
    etNave_.dibujar(destino);
    etGenSel_.dibujar(destino);
    etDesastres_.dibujar(destino);
    etFuelSeleccionado_.dibujar(destino);

    for (const auto& b : botones_)
        b->dibujar(destino);

    if (tiempoAviso_ > 0.0f)
    {
        sf::RectangleShape toast(sf::Vector2f(540.0f, 38.0f));
        toast.setOrigin(270.0f, 19.0f);
        toast.setPosition(Config::ANCHO_MUNDO / 2.0f, 675.0f);
        toast.setFillColor(sf::Color(14, 28, 46, 238));
        toast.setOutlineThickness(2.5f);
        toast.setOutlineColor(sf::Color(255, 225, 85));
        destino.draw(toast);

        sf::Text txt(utf8(mensajeAviso_), app_.recursos().fuente(), 13);
        txt.setFillColor(sf::Color(255, 240, 165));
        const sf::FloatRect b = txt.getLocalBounds();
        txt.setOrigin(b.left + b.width / 2.0f, b.top + b.height / 2.0f);
        txt.setPosition(Config::ANCHO_MUNDO / 2.0f, 675.0f);
        destino.draw(txt);
    }
}
