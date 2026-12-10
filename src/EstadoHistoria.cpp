/**
 * @file EstadoHistoria.cpp
 * @brief Implementación del estado persistente del Modo Historia (Misión Bio-Arca).
 * @details Construye los 8 exoplanetas con sus climas, configura las 14 rutas ponderadas
 *          en GrafoPlanetas, ejecuta BFS con cola con filosofía FIFO para escalar capacidades
 *          ecológicas y gestiona combustible, nave, genes descubiertos y detección sin salida.
 */
#include "EstadoHistoria.h"
#include "GeneradorId.h"
#include <algorithm>
#include <queue>

EstadoHistoria::EstadoHistoria()
    : planetaActual_(0),
      combustible_(65.0f),
      cargasComida_(CARGAS_COMIDA_MAXIMAS),
      temporizadorCargaComida_(0.0f),
      genesDescubiertos_{false, false, false, false, false, false, false},
      genSeleccionado_(GenHistoria::Ninguno),
      misionCompletada_(false),
      coloniaInicialTerraNovaConfigurada_(false)
{
    reiniciar();
}

void EstadoHistoria::reiniciar()
{
    GeneradorId::reiniciar();
    planetaActual_ = 0;
    combustible_ = 65.0f;
    cargasComida_ = CARGAS_COMIDA_MAXIMAS;
    temporizadorCargaComida_ = 0.0f;
    genesDescubiertos_.fill(false);
    genSeleccionado_ = GenHistoria::Ninguno;
    bichitosEnNave_.clear();
    misionCompletada_ = false;
    coloniaInicialTerraNovaConfigurada_ = false;
    registroGenetico_.limpiar();
    inicializarPlanetasYGrafo();
}

void EstadoHistoria::inicializarColoniaTerraNova(int cantidad)
{
    if (coloniaInicialTerraNovaConfigurada_)
        return;

    auto& colonia = planetas_[0].colonia;
    colonia.clear();
    const int cantidadInicial = std::clamp(cantidad, 1, 20);
    for (int i = 0; i < cantidadInicial; ++i)
    {
        BichitoGuardado b;
        b.id = GeneradorId::siguiente();
        b.vida = 70.0f + static_cast<float>(i % 5) * 6.0f;
        b.genoma = Genoma(120.0f, i < 3 ? GenEstatico::INMUNIDAD : GenEstatico::NINGUNO);
        colonia.push_back(b);
    }

    coloniaInicialTerraNovaConfigurada_ = true;
}

void EstadoHistoria::inicializarPlanetasYGrafo()
{
    grafo_.limpiar();

    // 0. Terra Nova — Templado Equilibrado (referencia clásica)
    ClimaPlaneta c0;
    c0.nombreBioma = "Templado Equilibrado";
    c0.resumenClima = "Ciclo estándar con brote uniforme y desgaste moderado.";
    c0.multComida = {1.25f, 1.00f, 0.70f, 0.45f};
    c0.multDesgaste = {0.90f, 1.00f, 1.10f, 1.25f};
    c0.permiteDorada = {true, true, false, false};
    c0.etiquetaEstacion = {"Brote Templado", "Sol Estable", "Brisa Seca", "Helada Suave"};
    c0.maxComidaActiva = 80;
    c0.duracionEstacion = 11.0f;
    c0.patronComida = PatronComida::Uniforme;
    c0.efecto = EfectoAtmosferico::EstacionalClasico;
    c0.colorAcento = sf::Color(95, 225, 195);
    c0.tinteAtmosfera = sf::Color(0, 0, 0, 0);
    c0.colorParticula = sf::Color(220, 245, 240, 200);

    // 1. Tau Ceti — Rocoso Tectónico (comida en vetas/racimos)
    ClimaPlaneta c1;
    c1.nombreBioma = "Rocoso Tectónico";
    c1.resumenClima = "La comida aflora en racimos minerales; otoño muy fértil.";
    c1.multComida = {1.30f, 0.80f, 1.25f, 0.50f};
    c1.multDesgaste = {1.00f, 1.20f, 1.05f, 1.30f};
    c1.permiteDorada = {true, false, true, false};
    c1.etiquetaEstacion = {"Vetas Activas", "Polvo Árido", "Afloramiento", "Suelo Rígido"};
    c1.maxComidaActiva = 74;
    c1.duracionEstacion = 10.0f;
    c1.patronComida = PatronComida::Racimos;
    c1.efecto = EfectoAtmosferico::PolvoMineral;
    c1.colorAcento = sf::Color(225, 180, 110);
    c1.tinteAtmosfera = sf::Color(52, 40, 26, 26);
    c1.colorParticula = sf::Color(225, 198, 150, 185);

    // 2. Thalassa — Oceánico de Mareas (comida alterna costa Oeste / Este)
    ClimaPlaneta c2;
    c2.nombreBioma = "Oceánico de Mareas";
    c2.resumenClima = "Las mareas desplazan la comida entre Oeste y Este cada ciclo.";
    c2.multComida = {1.40f, 1.05f, 0.90f, 1.15f};
    c2.multDesgaste = {0.95f, 1.15f, 1.25f, 1.10f};
    c2.permiteDorada = {true, false, false, true};
    c2.etiquetaEstacion = {"Marea Oeste", "Oleaje Cálido", "Marea Este", "Corriente Rica"};
    c2.maxComidaActiva = 86;
    c2.duracionEstacion = 11.0f;
    c2.patronComida = PatronComida::Mareas;
    c2.efecto = EfectoAtmosferico::LluviaOceanica;
    c2.colorAcento = sf::Color(85, 210, 235);
    c2.tinteAtmosfera = sf::Color(14, 48, 66, 30);
    c2.colorParticula = sf::Color(145, 230, 248, 195);

    // 3. Astra Tauri — Desierto Solar (estaciones invertidas + oasis central)
    ClimaPlaneta c3;
    c3.nombreBioma = "Desierto Solar";
    c3.resumenClima = "Oasis central fértil; el verano seca todo y el invierno alivia.";
    c3.multComida = {0.90f, 0.35f, 0.75f, 1.25f};
    c3.multDesgaste = {1.15f, 1.65f, 1.20f, 0.80f};
    c3.permiteDorada = {false, false, true, true};
    c3.etiquetaEstacion = {"Oasis Templado", "Sequía Solar", "Ocaso Fértil", "Tregua Nocturna"};
    c3.maxComidaActiva = 48;
    c3.duracionEstacion = 9.0f;
    c3.patronComida = PatronComida::OasisCentral;
    c3.efecto = EfectoAtmosferico::ArenaSolar;
    c3.colorAcento = sf::Color(240, 188, 92);
    c3.tinteAtmosfera = sf::Color(68, 44, 18, 28);
    c3.colorParticula = sf::Color(242, 204, 130, 190);

    // 4. Ignis Draconis — Volcánico Activo (núcleo central estéril + brasas ascendentes)
    ClimaPlaneta c4;
    c4.nombreBioma = "Volcánico Activo";
    c4.resumenClima = "El núcleo central quema la comida; solo brota en la periferia.";
    c4.multComida = {0.95f, 0.65f, 0.85f, 0.70f};
    c4.multDesgaste = {1.25f, 1.55f, 1.35f, 1.20f};
    c4.permiteDorada = {true, true, true, false};
    c4.etiquetaEstacion = {"Corteza Activa", "Núcleo Ardiente", "Ceniza Densa", "Basalto Tibio"};
    c4.maxComidaActiva = 62;
    c4.duracionEstacion = 7.5f;
    c4.patronComida = PatronComida::BordesSeguros;
    c4.efecto = EfectoAtmosferico::BrasasAscendentes;
    c4.colorAcento = sf::Color(235, 118, 82);
    c4.tinteAtmosfera = sf::Color(58, 22, 16, 28);
    c4.colorParticula = sf::Color(250, 148, 86, 205);

    // 5. Cryos Borealis — Glacial Criogénico (escasa comida, pero frío conserva vida)
    ClimaPlaneta c5;
    c5.nombreBioma = "Glacial Criogénico";
    c5.resumenClima = "Comida escasa y estaciones largas, pero el frío frena el desgaste.";
    c5.multComida = {0.95f, 0.75f, 0.50f, 0.35f};
    c5.multDesgaste = {0.70f, 0.75f, 0.65f, 0.55f};
    c5.permiteDorada = {true, false, false, false};
    c5.etiquetaEstacion = {"Deshielo Breve", "Sol Polar", "Escarcha Alta", "Crio-Letargo"};
    c5.maxComidaActiva = 44;
    c5.duracionEstacion = 15.0f;
    c5.patronComida = PatronComida::Uniforme;
    c5.efecto = EfectoAtmosferico::EscarchaBoreal;
    c5.colorAcento = sf::Color(135, 215, 245);
    c5.tinteAtmosfera = sf::Color(20, 44, 70, 32);
    c5.colorParticula = sf::Color(215, 244, 255, 205);

    // 6. Aetheris — Anillos Gravitacionales (comida en anillo orbital + doradas todo el año)
    ClimaPlaneta c6;
    c6.nombreBioma = "Anillos Gravitacionales";
    c6.resumenClima = "La comida cae en un aro orbital con abundantes frutos dorados.";
    c6.multComida = {1.35f, 1.25f, 1.10f, 0.90f};
    c6.multDesgaste = {0.90f, 1.05f, 1.15f, 1.00f};
    c6.permiteDorada = {true, true, true, true};
    c6.etiquetaEstacion = {"Alineación Alta", "Órbita Fértil", "Deriva Suave", "Eco de Anillos"};
    c6.maxComidaActiva = 88;
    c6.duracionEstacion = 10.0f;
    c6.patronComida = PatronComida::AnilloOrbital;
    c6.efecto = EfectoAtmosferico::GravedadAnillos;
    c6.colorAcento = sf::Color(188, 152, 240);
    c6.tinteAtmosfera = sf::Color(32, 22, 54, 28);
    c6.colorParticula = sf::Color(208, 182, 250, 195);

    // 7. Eridani IX — Frontera Astrofágica (pulsos rápidos extremos)
    ClimaPlaneta c7;
    c7.nombreBioma = "Frontera Astrofágica";
    c7.resumenClima = "Ciclos frenéticos: pulsos de abundancia seguidos de hambruna.";
    c7.multComida = {1.80f, 1.20f, 0.45f, 0.28f};
    c7.multDesgaste = {1.15f, 1.35f, 1.55f, 1.65f};
    c7.permiteDorada = {true, true, false, false};
    c7.etiquetaEstacion = {"Pulso Fértil", "Flujo Solar", "Vacío Denso", "Hambruna Crítica"};
    c7.maxComidaActiva = 68;
    c7.duracionEstacion = 6.5f;
    c7.patronComida = PatronComida::Pulsos;
    c7.efecto = EfectoAtmosferico::ChispasAstrofagas;
    c7.colorAcento = sf::Color(238, 198, 108);
    c7.tinteAtmosfera = sf::Color(30, 16, 42, 32);
    c7.colorParticula = sf::Color(248, 214, 130, 200);

    planetas_[0] = {
        0, "Terra Nova", "Órbita de Partida · Templado",
        "Tu base de aterrizaje inicial. Ecosistema estable ideal para cultivar los primeros bichitos bio-combustibles.",
        "Eclipse Cósmico · Lluvia de Cometas",
        sf::Vector2f(120.0f, 360.0f),
        GenHistoria::Inmunidad,
        {TipoDesastre::EclipseCosmico, TipoDesastre::LluviaCometas},
        true,
        {},
        c0
    };

    planetas_[1] = {
        1, "Tau Ceti", "Mundo Rocoso · Cinturón Tectónico",
        "Superficie rica en minerales metálicos golpeada por mega-sismos y lluvias de meteoritos.",
        "Mega-Sismo · Meteoritos",
        sf::Vector2f(285.0f, 185.0f),
        GenHistoria::Mitosis,
        {TipoDesastre::SismoTectonico, TipoDesastre::Meteoritos},
        false,
        {},
        c1
    };

    planetas_[2] = {
        2, "Thalassa", "Mundo Oceánico · Mareas Extremas",
        "Océanos profundos azotados por tsunamis abisales y lluvias ácidas constantes.",
        "Tsunami Abisal · Lluvia Ácida",
        sf::Vector2f(295.0f, 535.0f),
        GenHistoria::Vampirismo,
        {TipoDesastre::TsunamiAbisal, TipoDesastre::LluviaAcida},
        false,
        {},
        c2
    };

    planetas_[3] = {
        3, "Astra Tauri", "Desierto Solar · Alta Radiación",
        "Cercano a una estrella gigante naranja. Las tormentas solares y de arena estelar dominan el cielo.",
        "Tormenta Arena · Tormenta Solar",
        sf::Vector2f(475.0f, 155.0f),
        GenHistoria::Teletransporte,
        {TipoDesastre::TormentaArenaSolar, TipoDesastre::TormentaSolar},
        false,
        {},
        c3
    };

    planetas_[4] = {
        4, "Ignis Draconis", "Mundo Volcánico · Núcleo Activo",
        "Corteza fracturada con ríos de magma y lluvias incandescentes desde sus volcanes.",
        "Lluvia de Magma · Erupción Volcánica",
        sf::Vector2f(485.0f, 370.0f),
        GenHistoria::Canibalismo,
        {TipoDesastre::LluviaMagma, TipoDesastre::ErupcionVolcanica},
        false,
        {},
        c4
    };

    planetas_[5] = {
        5, "Cryos Borealis", "Mundo Helado · Polos Magnéticos",
        "Manto de hielo brillante bajo ventiscas criogénicas y tormentas electromagnéticas.",
        "Ventisca Crio · Tormenta Magnética",
        sf::Vector2f(500.0f, 565.0f),
        GenHistoria::Inmortal,
        {TipoDesastre::VentiscaCriogenica, TipoDesastre::TormentaMagnetica},
        false,
        {},
        c5
    };

    planetas_[6] = {
        6, "Aetheris", "Anomalía Gravitacional · Anillos",
        "Planeta rodeado de anillos cristalinos que caen en lluvias violentas y pulsos de gravedad.",
        "Caída de Anillos · Pulso Gravitacional",
        sf::Vector2f(675.0f, 250.0f),
        GenHistoria::Mitosis,
        {TipoDesastre::CaidaAnillos, TipoDesastre::PulsoGravitacional},
        false,
        {},
        c6
    };

    planetas_[7] = {
        7, "Eridani IX", "Frontera Astrofágica · Planeta Final",
        "Mundo extremo donde surge el Gen Portador entre pulsos de supernova y micro-singularidades.",
        "Pulso Supernova · Micro-Singularidad",
        sf::Vector2f(800.0f, 445.0f),
        GenHistoria::PortadorAstrofago,
        {TipoDesastre::PulsoSupernova, TipoDesastre::MicroSingularidad},
        false,
        {},
        c7
    };

    // Grafo ponderado con obstáculos galácticos (agujeros negros requieren desvío caro!)
    grafo_.agregarAristaBidireccional(0, 1, 24, ObstaculoRuta::Despejado, 0.0f);
    grafo_.agregarAristaBidireccional(0, 2, 32, ObstaculoRuta::Meteoritos, 22.0f);
    grafo_.agregarAristaBidireccional(0, 4, 88, ObstaculoRuta::AgujeroNegro, -55.0f);

    grafo_.agregarAristaBidireccional(1, 3, 28, ObstaculoRuta::TormentaSolar, -24.0f);
    grafo_.agregarAristaBidireccional(1, 4, 34, ObstaculoRuta::Meteoritos, 18.0f);

    grafo_.agregarAristaBidireccional(2, 4, 26, ObstaculoRuta::Despejado, 0.0f);
    grafo_.agregarAristaBidireccional(2, 5, 30, ObstaculoRuta::NebulosaRadiacion, 26.0f);

    grafo_.agregarAristaBidireccional(3, 6, 36, ObstaculoRuta::Meteoritos, -22.0f);
    grafo_.agregarAristaBidireccional(3, 4, 22, ObstaculoRuta::Despejado, 0.0f);

    grafo_.agregarAristaBidireccional(4, 5, 25, ObstaculoRuta::Despejado, 0.0f);
    grafo_.agregarAristaBidireccional(4, 6, 48, ObstaculoRuta::NebulosaRadiacion, -24.0f);
    grafo_.agregarAristaBidireccional(4, 7, 115, ObstaculoRuta::AgujeroNegro, 58.0f);

    grafo_.agregarAristaBidireccional(5, 7, 54, ObstaculoRuta::TormentaSolar, 32.0f);
    grafo_.agregarAristaBidireccional(6, 7, 32, ObstaculoRuta::Meteoritos, -20.0f);

    std::array<int, NUM_PLANETAS> saltos;
    saltos.fill(-1);
    std::queue<int> pendientes;
    saltos[0] = 0;
    pendientes.push(0);
    while (!pendientes.empty())
    {
        const int origen = pendientes.front();
        pendientes.pop();
        const auto& vecinos = grafo_.vecinosDe(origen);
        for (int i = 0; i < vecinos.longitud(); ++i)
        {
            const int destino = vecinos.obtener(i).destino;
            if (saltos[static_cast<std::size_t>(destino)] != -1)
                continue;
            saltos[static_cast<std::size_t>(destino)] =
                saltos[static_cast<std::size_t>(origen)] + 1;
            pendientes.push(destino);
        }
    }

    for (auto& planeta : planetas_)
        planeta.capacidadMaxima = 20 + 10 * std::max(0, saltos[static_cast<std::size_t>(planeta.id)]);
}

int EstadoHistoria::planetasVisitados() const
{
    int cuenta = 0;
    for (const auto& p : planetas_)
        if (p.visitado)
            ++cuenta;
    return cuenta;
}

void EstadoHistoria::agregarCombustible(float delta)
{
    combustible_ = std::clamp(combustible_ + delta, 0.0f, COMBUSTIBLE_MAXIMO);
}

bool EstadoHistoria::gastarCombustible(float cantidad)
{
    if (combustible_ + 0.001f < cantidad)
        return false;
    combustible_ = std::max(0.0f, combustible_ - cantidad);
    return true;
}

bool EstadoHistoria::consumirCargaComida()
{
    if (cargasComida_ <= 0)
        return false;
    --cargasComida_;
    return true;
}

void EstadoHistoria::actualizarCargasComida(float dt)
{
    if (dt <= 0.0f || cargasComida_ >= CARGAS_COMIDA_MAXIMAS)
        return;

    temporizadorCargaComida_ += dt;
    while (temporizadorCargaComida_ >= SEGUNDOS_POR_CARGA_COMIDA &&
           cargasComida_ < CARGAS_COMIDA_MAXIMAS)
    {
        temporizadorCargaComida_ -= SEGUNDOS_POR_CARGA_COMIDA;
        ++cargasComida_;
    }
    if (cargasComida_ >= CARGAS_COMIDA_MAXIMAS)
        temporizadorCargaComida_ = 0.0f;
}

bool EstadoHistoria::sinSalida() const
{
    for (const auto& planeta : planetas_)
        if (!planeta.colonia.empty())
            return false;

    if (!bichitosEnNave_.empty())
        return false;

    int costoMinimo = 999999;
    for (int destino = 0; destino < NUM_PLANETAS; ++destino)
    {
        if (destino == planetaActual_)
            continue;
        AristaRuta arista;
        if (grafo_.obtenerArista(planetaActual_, destino, arista))
            costoMinimo = std::min(costoMinimo, arista.costoCombustible);
    }
    return costoMinimo != 999999 && combustible_ + 0.001f < static_cast<float>(costoMinimo);
}

bool EstadoHistoria::puedeViajarDirecto(int destino, AristaRuta* aristaOut) const
{
    AristaRuta arista;
    if (!grafo_.obtenerArista(planetaActual_, destino, arista))
        return false;
    if (aristaOut)
        *aristaOut = arista;
    return combustible_ + 0.001f >= static_cast<float>(arista.costoCombustible);
}

bool EstadoHistoria::ejecutarViajeDirecto(int destino)
{
    AristaRuta arista;
    if (!puedeViajarDirecto(destino, &arista))
        return false;

    gastarCombustible(static_cast<float>(arista.costoCombustible));
    planetaActual_ = destino;
    planetas_[destino].visitado = true;
    return true;
}

bool EstadoHistoria::tieneGenDescubierto(GenHistoria gen) const
{
    const int idx = indiceDeGenHistoria(gen);
    if (idx < 0)
        return false;
    return genesDescubiertos_[static_cast<std::size_t>(idx)];
}

bool EstadoHistoria::descubrirGen(GenHistoria gen)
{
    const int idx = indiceDeGenHistoria(gen);
    if (idx < 0)
        return false;
    if (genesDescubiertos_[static_cast<std::size_t>(idx)])
        return false;

    genesDescubiertos_[static_cast<std::size_t>(idx)] = true;
    if (genSeleccionado_ == GenHistoria::Ninguno)
        genSeleccionado_ = gen;
    return true;
}

int EstadoHistoria::cantidadGenesDescubiertos() const
{
    int cuenta = 0;
    for (bool b : genesDescubiertos_)
        if (b)
            ++cuenta;
    return cuenta;
}

void EstadoHistoria::setGenSeleccionadoReplicar(GenHistoria gen)
{
    if (gen == GenHistoria::Ninguno || tieneGenDescubierto(gen))
        genSeleccionado_ = gen;
}

bool EstadoHistoria::embarcarBichito(const BichitoGuardado& b)
{
    if (static_cast<int>(bichitosEnNave_.size()) >= CAPACIDAD_NAVE)
        return false;
    bichitosEnNave_.push_back(b);
    if (b.esPortador)
        descubrirGen(GenHistoria::PortadorAstrofago);
    if (b.genoma.genEstatico1 != GenEstatico::NINGUNO)
        descubrirGen(desdeGenEstatico(b.genoma.genEstatico1));
    if (b.genoma.genEstatico2 != GenEstatico::NINGUNO)
        descubrirGen(desdeGenEstatico(b.genoma.genEstatico2));
    return true;
}

std::vector<BichitoGuardado> EstadoHistoria::desembarcarTodos()
{
    return desembarcar(static_cast<int>(bichitosEnNave_.size()));
}

std::vector<BichitoGuardado> EstadoHistoria::desembarcar(int maximo)
{
    const int cantidad = std::clamp(maximo, 0, static_cast<int>(bichitosEnNave_.size()));
    std::vector<BichitoGuardado> salientes;
    salientes.reserve(static_cast<std::size_t>(cantidad));
    for (int i = 0; i < cantidad; ++i)
    {
        salientes.push_back(bichitosEnNave_.front());
        bichitosEnNave_.erase(bichitosEnNave_.begin());
    }
    return salientes;
}

bool EstadoHistoria::puedeVolverACasa() const
{
    return combustible_ >= COMBUSTIBLE_META_CASA && tieneGenPortador();
}