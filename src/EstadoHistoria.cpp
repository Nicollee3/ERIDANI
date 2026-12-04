#include "EstadoHistoria.h"
#include <algorithm>

EstadoHistoria::EstadoHistoria()
    : planetaActual_(0),
      combustible_(65.0f),
      genesDescubiertos_{false, false, false, false, false, false, false},
      genSeleccionado_(GenHistoria::Ninguno),
      misionCompletada_(false)
{
    reiniciar();
}

void EstadoHistoria::reiniciar()
{
    planetaActual_ = 0;
    combustible_ = 65.0f;
    genesDescubiertos_.fill(false);
    genSeleccionado_ = GenHistoria::Ninguno;
    bichitosEnNave_.clear();
    misionCompletada_ = false;
    inicializarPlanetasYGrafo();
}

void EstadoHistoria::inicializarPlanetasYGrafo()
{
    grafo_.limpiar();

    planetas_[0] = {
        0, "Terra Nova", "Órbita de Partida · Templado",
        "Tu base de aterrizaje inicial. Ecosistema estable ideal para cultivar los primeros bichitos bio-combustibles.",
        "Eclipse Cósmico · Lluvia de Cometas",
        sf::Vector2f(120.0f, 360.0f),
        GenHistoria::Inmunidad,
        {TipoDesastre::EclipseCosmico, TipoDesastre::LluviaCometas},
        true,
        {}
    };

    planetas_[1] = {
        1, "Tau Ceti", "Mundo Rocoso · Cinturón Tectónico",
        "Superficie rica en minerales metálicos golpeada por mega-sismos y lluvias de meteoritos.",
        "Mega-Sismo · Meteoritos",
        sf::Vector2f(285.0f, 185.0f),
        GenHistoria::Mitosis,
        {TipoDesastre::SismoTectonico, TipoDesastre::Meteoritos},
        false,
        {}
    };

    planetas_[2] = {
        2, "Thalassa", "Mundo Oceánico · Mareas Extremas",
        "Océanos profundos azotados por tsunamis abisales y lluvias ácidas constantes.",
        "Tsunami Abisal · Lluvia Ácida",
        sf::Vector2f(295.0f, 535.0f),
        GenHistoria::Vampirismo,
        {TipoDesastre::TsunamiAbisal, TipoDesastre::LluviaAcida},
        false,
        {}
    };

    planetas_[3] = {
        3, "Astra Tauri", "Desierto Solar · Alta Radiación",
        "Cercano a una estrella gigante naranja. Las tormentas solares y de arena estelar dominan el cielo.",
        "Tormenta Arena · Tormenta Solar",
        sf::Vector2f(475.0f, 155.0f),
        GenHistoria::Teletransporte,
        {TipoDesastre::TormentaArenaSolar, TipoDesastre::TormentaSolar},
        false,
        {}
    };

    planetas_[4] = {
        4, "Ignis Draconis", "Mundo Volcánico · Núcleo Activo",
        "Corteza fracturada con ríos de magma y lluvias incandescentes desde sus volcanes.",
        "Lluvia de Magma · Erupción Volcánica",
        sf::Vector2f(485.0f, 370.0f),
        GenHistoria::Canibalismo,
        {TipoDesastre::LluviaMagma, TipoDesastre::ErupcionVolcanica},
        false,
        {}
    };

    planetas_[5] = {
        5, "Cryos Borealis", "Mundo Helado · Polos Magnéticos",
        "Manto de hielo brillante bajo ventiscas criogénicas y tormentas electromagnéticas.",
        "Ventisca Crio · Tormenta Magnética",
        sf::Vector2f(500.0f, 565.0f),
        GenHistoria::Inmortal,
        {TipoDesastre::VentiscaCriogenica, TipoDesastre::TormentaMagnetica},
        false,
        {}
    };

    planetas_[6] = {
        6, "Aetheris", "Anomalía Gravitacional · Anillos",
        "Planeta rodeado de anillos cristalinos que caen en lluvias violentas y pulsos de gravedad.",
        "Caída de Anillos · Pulso Gravitacional",
        sf::Vector2f(675.0f, 250.0f),
        GenHistoria::Mitosis,
        {TipoDesastre::CaidaAnillos, TipoDesastre::PulsoGravitacional},
        false,
        {}
    };

    planetas_[7] = {
        7, "Eridani IX", "Frontera Astrofágica · Planeta Final",
        "Mundo extremo donde surge el Gen Portador entre pulsos de supernova y micro-singularidades.",
        "Pulso Supernova · Micro-Singularidad",
        sf::Vector2f(800.0f, 445.0f),
        GenHistoria::PortadorAstrofago,
        {TipoDesastre::PulsoSupernova, TipoDesastre::MicroSingularidad},
        false,
        {}
    };

    // Colonia inicial en Terra Nova
    for (int i = 0; i < 18; ++i)
    {
        GenEstatico g = (i < 3) ? GenEstatico::INMUNIDAD : GenEstatico::NINGUNO;
        planetas_[0].colonia.push_back({70.0f + static_cast<float>(i % 5) * 6.0f, Genoma(120.0f, g), false});
    }

    // Colonias silvestres iniciales en los otros 7 planetas
    for (int p = 1; p < NUM_PLANETAS; ++p)
    {
        const int base = (p == 7) ? 9 : 11;
        const InfoGenHistoria info = infoDeGenHistoria(planetas_[p].genNativo);
        for (int i = 0; i < base; ++i)
        {
            const bool tieneNativo = (i < 2);
            const GenEstatico gReal = (tieneNativo && !info.esPortadorFinal) ? info.genReal : GenEstatico::NINGUNO;
            const bool portador = (tieneNativo && info.esPortadorFinal);
            planetas_[p].colonia.push_back({65.0f + static_cast<float>(i % 4) * 6.0f, Genoma(120.0f, gReal), portador});
        }
    }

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
    std::vector<BichitoGuardado> salientes = std::move(bichitosEnNave_);
    bichitosEnNave_.clear();
    return salientes;
}

bool EstadoHistoria::puedeVolverACasa() const
{
    return combustible_ >= COMBUSTIBLE_META_CASA && tieneGenPortador();
}
