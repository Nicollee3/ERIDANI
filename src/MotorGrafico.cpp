/**
 * @file MotorGrafico.cpp
 * @brief Implementación del motor de simulación en tiempo real y renderizado pixel art en SFML.
 * @details Coordina la actualización a 60 FPS de ArregloDinamico, Diccionario, RTree,
 *          GrafoComida (Kruskal y Dijkstra), ColaCircular, ColaPrioridadVejez, ENTROPÍA
 *          y RegistroGenetico, además de las animaciones climáticas y cataclismos.
 */
#include "MotorGrafico.h"
#include "gui/Config.h"
#include "EstadoHistoria.h"
#include "GeneradorId.h"
#include "gui/Config.h"
#include "gui/GestorRecursos.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

namespace
{
    std::string enMinusculas(std::string s)
    {
        std::transform(s.begin(), s.end(), s.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return s;
    }

    sf::Color colorFondoEstacion(const std::string& estacion)
    {
        if (estacion == "primavera") return sf::Color(34, 60, 40);
        if (estacion == "verano")    return sf::Color(60, 58, 30);
        if (estacion == "otono")     return sf::Color(66, 44, 28);
        if (estacion == "invierno")  return sf::Color(36, 46, 66);
        return sf::Color(30, 30, 35);
    }

    sf::Color colorComida(int prioridad)
    {
        if (prioridad == 1) return sf::Color(255, 215, 0);
        if (prioridad == 2) return sf::Color(90, 200, 90);
        return sf::Color(150, 110, 70);
    }

    Genoma generarGenomaInicial()
    {
        return Genoma(120.0f);
    }

    sf::Color colorPorGenoma(const Genoma& g)
    {
        auto tiene = [&](GenEstatico buscado) {
            return g.genEstatico1 == buscado || g.genEstatico2 == buscado;
        };

        if (tiene(GenEstatico::CANIBALISMO)) return sf::Color(32, 110, 165);
        return sf::Color(70, 190, 255);
    }

    constexpr int POBLACION_INICIAL_GENERAL = 10;
    constexpr float PROBABILIDAD_MUTACION_GEN_ESTATICO = 0.05f;
    constexpr std::array<GenEstatico, 6> GENES_ESTATICOS = {
        GenEstatico::INMUNIDAD,
        GenEstatico::CANIBALISMO,
        GenEstatico::VAMPIRISMO,
        GenEstatico::TELETRANSPORTARSE,
        GenEstatico::INMORTAL,
        GenEstatico::MITOSIS
    };

    sf::String utf8(const std::string& texto)
    {
        return sf::String::fromUtf8(texto.begin(), texto.end());
    }

    std::string fmtMult(float v)
    {
        std::ostringstream oss;
        oss << "x" << std::fixed << std::setprecision(1) << v;
        return oss.str();
    }

    BichitoGuardado guardarBichitoHistoria(const Bichito& bichito)
    {
        BichitoGuardado guardado;
        guardado.id = bichito.getId();
        guardado.vida = bichito.getVida();
        guardado.edadActual = bichito.getEdadActual();
        guardado.genoma = bichito.getGenetica();
        guardado.generacion = bichito.getGeneracion();
        guardado.idPadre = bichito.getIdPadre();
        guardado.idMadre = bichito.getIdMadre();
        guardado.nacidoPorMitosis = bichito.nacioPorMitosis();
        guardado.esPortador = bichito.esPortador();
        guardado.cooldownReproduccion = bichito.getCooldownReproduccion();
        return guardado;
    }

    Bichito restaurarBichitoHistoria(const BichitoGuardado& guardado, float x, float y)
    {
        const int id = guardado.id >= 0 ? guardado.id : GeneradorId::siguiente();
        GeneradorId::reservar(id);
        Bichito bichito(id, guardado.vida, x, y, guardado.genoma);
        bichito.setEdadActual(guardado.edadActual);
        bichito.setGeneracion(guardado.generacion);
        bichito.setPadres(guardado.idPadre, guardado.idMadre, guardado.nacidoPorMitosis);
        bichito.setPortador(guardado.esPortador);
        bichito.setCooldownReproduccion(guardado.cooldownReproduccion);
        return bichito;
    }

    sf::Color colorDesastre(TipoDesastre tipo)
    {
        switch (tipo)
        {
        case TipoDesastre::Meteoritos:         return sf::Color(255, 115, 35);
        case TipoDesastre::LluviaAcida:        return sf::Color(125, 245, 75);
        case TipoDesastre::TormentaSolar:      return sf::Color(255, 225, 65);
        case TipoDesastre::ErupcionVolcanica:  return sf::Color(255, 78, 35);
        case TipoDesastre::TormentaMagnetica:  return sf::Color(115, 235, 255);
        case TipoDesastre::PulsoGravitacional: return sf::Color(185, 110, 255);
        case TipoDesastre::EclipseCosmico:     return sf::Color(165, 130, 255);
        case TipoDesastre::SismoTectonico:     return sf::Color(220, 155, 90);
        case TipoDesastre::TsunamiAbisal:      return sf::Color(55, 215, 235);
        case TipoDesastre::TormentaArenaSolar: return sf::Color(245, 185, 75);
        case TipoDesastre::LluviaMagma:        return sf::Color(255, 95, 45);
        case TipoDesastre::VentiscaCriogenica: return sf::Color(165, 240, 255);
        case TipoDesastre::CaidaAnillos:       return sf::Color(215, 165, 255);
        case TipoDesastre::PulsoSupernova:     return sf::Color(255, 230, 105);
        case TipoDesastre::MicroSingularidad:  return sf::Color(240, 95, 255);
        case TipoDesastre::LluviaCometas:      return sf::Color(115, 245, 255);
        case TipoDesastre::Sobrepoblacion:     return sf::Color(225, 50, 70);
        case TipoDesastre::Ninguno:
        default:                               return sf::Color::White;
        }
    }

    std::string tituloImpactante(TipoDesastre tipo)
    {
        switch (tipo)
        {
        case TipoDesastre::Meteoritos:         return "LLUVIA DE METEORITOS";
        case TipoDesastre::LluviaAcida:        return "LLUVIA ÁCIDA";
        case TipoDesastre::TormentaSolar:      return "TORMENTA SOLAR";
        case TipoDesastre::ErupcionVolcanica:  return "ERUPCIÓN VOLCÁNICA";
        case TipoDesastre::TormentaMagnetica:  return "TORMENTA MAGNÉTICA";
        case TipoDesastre::PulsoGravitacional: return "PULSO GRAVITACIONAL";
        case TipoDesastre::EclipseCosmico:     return "ECLIPSE CÓSMICO";
        case TipoDesastre::SismoTectonico:     return "MEGA-TERREMOTO";
        case TipoDesastre::TsunamiAbisal:      return "TSUNAMI ABISAL";
        case TipoDesastre::TormentaArenaSolar: return "TORMENTA DE ARENA SOLAR";
        case TipoDesastre::LluviaMagma:        return "LLUVIA DE MAGMA";
        case TipoDesastre::VentiscaCriogenica: return "VENTISCA CRIOGÉNICA";
        case TipoDesastre::CaidaAnillos:       return "CAÍDA DE ANILLOS";
        case TipoDesastre::PulsoSupernova:     return "PULSO DE SUPERNOVA";
        case TipoDesastre::MicroSingularidad:  return "MICRO-SINGULARIDAD";
        case TipoDesastre::LluviaCometas:      return "LLUVIA DE COMETAS";
        case TipoDesastre::Sobrepoblacion:     return "SOBREPOBLACIÓN";
        case TipoDesastre::Ninguno:
        default:                               return "";
        }
    }
}

MotorGrafico::MotorGrafico(ArregloDinamico<Bichito>& _poblacion, sf::Vector2f _tamanoMundo,
                           RegistroGenetico* registroCompartido)
    : tamanoMundo(_tamanoMundo),
    poblacion(_poblacion),
    registroGeneticoLocal(),
    registroGenetico(registroCompartido != nullptr ? registroCompartido : &registroGeneticoLocal),
    tiempoSimulacion(0.0f),
    muertesHambre(0),
    muertesVejez(0),
    bolsaComida{{1, 2, 2, 3, 3, 3, 3, 3, 3, 3}},
    indiceBolsaComida(0),
    tiempoCambioEstacion(10.0f),
    duracionEstacionBase(10.0f),
    temporizadorEstacion(0.0f),
    modoActual(ModoSimulacion::Normal),
    temporizadorComida(0.0f),
    intervaloComida(2.0f),
    tiempoAlertaDesastre(0.0f),
    duracionAlertaDesastre(4.2f),
    tiempoVisual(0.0f),
    climaActual(ClimaPlaneta::porDefecto()),
    climaPlanetaActivo(false),
    nombrePlanetaActual(""),
    tiempoBannerEntrada(0.0f),
    duracionBannerEntrada(3.6f),
    pausado(true),
    velocidadSim(1.0f),
    prioridadComida(1),
    capacidadPoblacionHistoria(0),
    agentesCompetencia(5),
    bichitosIniciales(POBLACION_INICIAL_GENERAL),
    idBichitoSeleccionado(-1),
    genNativoPlaneta(GenHistoria::Ninguno),
    temporizadorMutacionHistoria(0.0f)
{
    mezclarBolsaComida();
    inicializarParticulasClima();
}

void MotorGrafico::setVelocidad(float v)
{
    velocidadSim = std::max(0.25f, std::min(v, 4.0f));
}

void MotorGrafico::setPrioridadComida(int p)
{
    if (p >= 1 && p <= 3) prioridadComida = p;
}

bool MotorGrafico::tieneGenRegistrado(GenEstatico gen) const
{
    return gen != GenEstatico::NINGUNO &&
           registroGenetico->arbol(gen).cantidadPortadores() > 0;
}

bool MotorGrafico::abrirArbolGenetico(GenEstatico gen)
{
    return panelGenetica.abrirArbol(gen, *registroGenetico);
}

void MotorGrafico::agregarComida(float x, float y, int prioridad, int puntosVida,
                                 OrigenComida origen)
{
    static int idComida = 1;

    Comida c(idComida++, prioridad, puntosVida, x, y, origen);
    comidasActivas.generar(c);
    indicesComida.insertar(c.getId(), comidasActivas.longitud() - 1);
    grafoSucio = true;
}

void MotorGrafico::agregarBichitoAlFinal(Bichito bichito, bool permitirFundadorAdicional,
                                         bool permitirMutacion)
{
    if (climaPlanetaActivo && capacidadPoblacionHistoria > 0 &&
        poblacion.longitud() >= capacidadPoblacionHistoria)
        return;

    if (indicesBichitos.contiene(bichito.getId()))
    {
        bichito.setId(GeneradorId::siguiente());
    }
    else
    {
        GeneradorId::reservar(bichito.getId());
    }

    if (permitirMutacion)
        intentarMutarGenEstatico(bichito);
    poblacion.generar(bichito);
    indicesBichitos.insertar(bichito.getId(), poblacion.longitud() - 1);
    registrarEnColaVejez(bichito);
    registrarEnArbolGenealogico(bichito, permitirFundadorAdicional);
}

void MotorGrafico::eliminarBichitoEn(int indice, bool retirarDeCola, bool registrarMuerte)
{
    const int ultimoIndice = poblacion.longitud() - 1;
    const Bichito &eliminado = poblacion.obtenerRef(indice);
    const int idEliminado = eliminado.getId();
    const int idMovido = indice != ultimoIndice ? poblacion.obtenerRef(ultimoIndice).getId() : -1;

    if (retirarDeCola && eliminado.estaCondenado())
    {
    }
    if (registrarMuerte)
    {
        registroGenetico->registrarMuerte(idEliminado);
        panelGenetica.marcarFallecido(idEliminado);
    }
    indicesBichitos.eliminar(idEliminado);
    poblacion.morir(indice);
    if (indice != ultimoIndice)
    {
        indicesBichitos.insertar(idMovido, indice);
    }
}

void MotorGrafico::eliminarBichitoPorId(int id)
{
    int indice = -1;
    if (!indicesBichitos.buscar(id, indice))
    {
        return;
    }
    eliminarBichitoEn(indice);
}

ResultadoDesastre MotorGrafico::activarDesastre(TipoDesastre tipo)
{
    ResultadoDesastre res = motorDesastres.ejecutarDesastre(
        tipo, poblacion, [this](int id) { eliminarBichitoPorId(id); }, true);
    if (res.bajasReales > 0)
    {
        mostrarAlertaDesastre(res);
    }
    return res;
}

void MotorGrafico::vaciarPoblacion()
{
    poblacion.vaciar();
    indicesBichitos.vaciar();
    colaVejez.vaciar();
    if (registroGenetico == &registroGeneticoLocal)
    {
        registroGenetico->limpiar();
        GeneradorId::reiniciar();
    }
    panelGenetica.cerrar();
    tiempoSimulacion = 0.0f;
    muertesHambre = 0;
    muertesVejez = 0;
    idBichitoSeleccionado = -1;
}

void MotorGrafico::registrarEnColaVejez(const Bichito& bichito)
{
    if (bichito.esInmortal())
        return;

    const float aniosRestantes = std::max(0.0f, bichito.getEdadMaxima() - bichito.getEdadActual());
    const float segundosRestantes = aniosRestantes / Balance::ANIOS_POR_SEGUNDO;
    colaVejez.insertar(bichito.getId(), tiempoSimulacion + segundosRestantes, bichito.getEdadMaxima());
}

void MotorGrafico::registrarEnArbolGenealogico(const Bichito& bichito,
                                               bool permitirFundadorAdicional)
{
    registroGenetico->registrarBichito(
        bichito.getId(), bichito.getIdPadre(), bichito.getIdMadre(),
        bichito.getGeneracion(), bichito.nacioPorMitosis(), bichito.getGenetica(),
        permitirFundadorAdicional);
}

void MotorGrafico::intentarMutarGenEstatico(Bichito& bichito)
{
    if (bichito.getGeneracion() <= 1 ||
        static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX) >=
            PROBABILIDAD_MUTACION_GEN_ESTATICO)
        return;

    std::array<GenEstatico, GENES_ESTATICOS.size()> disponibles{};
    std::size_t cantidadDisponibles = 0;
    for (GenEstatico gen : GENES_ESTATICOS)
    {
        if (registroGenetico->puedeMutar(gen) && !bichito.tieneGen(gen))
            disponibles[cantidadDisponibles++] = gen;
    }

    if (cantidadDisponibles == 0)
        return;

    const std::size_t indice = static_cast<std::size_t>(std::rand()) % cantidadDisponibles;
    bichito.agregarGenEstatico(disponibles[indice]);
}

void MotorGrafico::procesarMuertesPorHambre()
{
    for (int i = poblacion.longitud() - 1; i >= 0; --i)
    {
        const Bichito& b = poblacion.obtenerRef(i);
        if (b.murioDeHambre())
        {
            ++muertesHambre;
            agregarComida(b.getX(), b.getY(), 2, 30, OrigenComida::Cadaver);
            eliminarBichitoEn(i);
        }
    }
}

void MotorGrafico::procesarMuertesPorVejez()
{
    EntradaVejez tope;
    while (colaVejez.ver_primero(tope) && tope.tiempoMuerte <= tiempoSimulacion)
    {
        colaVejez.eliminar_primero(tope);

        int indice = -1;
        if (!indicesBichitos.buscar(tope.id, indice))
            continue;

        const Bichito& b = poblacion.obtenerRef(indice);
        if (b.esInmortal())
            continue;
        const double muerteEsperada = tiempoSimulacion +
            std::max(0.0f, b.getEdadMaxima() - b.getEdadActual()) / Balance::ANIOS_POR_SEGUNDO;
        if (b.getEdadActual() < b.getEdadMaxima() &&
            muerteEsperada - tope.tiempoMuerte > 0.05f)
        {
            colaVejez.insertar(tope.id, muerteEsperada, b.getEdadMaxima());
            continue;
        }

        ++muertesVejez;
        agregarComida(b.getX(), b.getY(), 2, 30, OrigenComida::Cadaver);
        eliminarBichitoEn(indice);
    }
}


void MotorGrafico::eliminarComidaEn(int indice)
{
    const int ultimoIndice = comidasActivas.longitud() - 1;
    const int idEliminado = comidasActivas.obtenerRef(indice).getId();
    const int idMovido = indice != ultimoIndice ? comidasActivas.obtenerRef(ultimoIndice).getId() : -1;

    indicesComida.eliminar(idEliminado);
    comidasActivas.morir(indice);
    if (indice != ultimoIndice)
    {
        indicesComida.insertar(idMovido, indice);
    }
    grafoSucio = true;
}

void MotorGrafico::vaciarComidas()
{
    comidasActivas.vaciar();
    indicesComida.vaciar();
    grafoComida.limpiar();
    grafoSucio = true;
}

void MotorGrafico::agregarBichito(GenEstatico gen)
{
    const int rangoX = std::max(1, static_cast<int>(tamanoMundo.x) - 80);
    const int rangoY = std::max(1, static_cast<int>(tamanoMundo.y) - 80);
    const float x = 40.0f + static_cast<float>(std::rand() % rangoX);
    const float y = 40.0f + static_cast<float>(std::rand() % rangoY);

    const Genoma genoma = gen == GenEstatico::NINGUNO
        ? generarGenomaInicial()
        : Genoma(120.0f, gen);
    Bichito b(GeneradorId::siguiente(), 40.0f, x, y, genoma);
    agregarBichitoAlFinal(b, gen != GenEstatico::NINGUNO);
}

void MotorGrafico::agregarBichitoHistoria(GenHistoria gen)
{
    const int rangoX = std::max(1, static_cast<int>(tamanoMundo.x) - 80);
    const int rangoY = std::max(1, static_cast<int>(tamanoMundo.y) - 80);
    const float x = 40.0f + static_cast<float>(std::rand() % rangoX);
    const float y = 40.0f + static_cast<float>(std::rand() % rangoY);

    const InfoGenHistoria info = infoDeGenHistoria(gen);
    const Genoma genoma = (info.genReal == GenEstatico::NINGUNO)
                              ? generarGenomaInicial()
                              : Genoma(120.0f, info.genReal);
    Bichito b(GeneradorId::siguiente(), 65.0f, x, y, genoma);
    if (info.esPortadorFinal)
        b.setPortador(true);
    agregarBichitoAlFinal(b, info.genReal != GenEstatico::NINGUNO);
}

void MotorGrafico::agregarBichitoHistoria(const BichitoGuardado& guardado)
{
    if (climaPlanetaActivo && capacidadPoblacionHistoria > 0 &&
        poblacion.longitud() >= capacidadPoblacionHistoria)
        return;

    const int rangoX = std::max(1, static_cast<int>(tamanoMundo.x) - 80);
    const int rangoY = std::max(1, static_cast<int>(tamanoMundo.y) - 80);
    const float x = 40.0f + static_cast<float>(std::rand() % rangoX);
    const float y = 40.0f + static_cast<float>(std::rand() % rangoY);
    agregarBichitoAlFinal(restaurarBichitoHistoria(guardado, x, y), true, false);
}

void MotorGrafico::cargarColoniaHistoria(const std::vector<BichitoGuardado>& colonia,
                                         const std::vector<TipoDesastre>& desastresPlaneta,
                                         GenHistoria genNativo,
                                         int capacidadMaxima,
                                         const ClimaPlaneta& clima,
                                         const std::string& nombrePlaneta)
{
    modoActual = ModoSimulacion::Normal;
    pausado = false;
    genNativoPlaneta = genNativo;
    capacidadPoblacionHistoria = std::max(1, capacidadMaxima);
    temporizadorMutacionHistoria = 0.0f;

    // Configurar el perfil climático propio de este planeta y cargar su ciclo en la ColaCircular
    climaActual = clima;
    climaPlanetaActivo = true;
    nombrePlanetaActual = nombrePlaneta;
    tiempoCambioEstacion = std::max(4.0f, clima.duracionEstacion);
    temporizadorEstacion = 0.0f;
    tiempoBannerEntrada = duracionBannerEntrada;

    static const char* nombresEst[4] = {"Primavera", "Verano", "Otono", "Invierno"};
    Estacion cicloPlaneta[4];
    for (int i = 0; i < 4; ++i)
    {
        const int desgasteEntero = std::max(1, static_cast<int>(std::round(clima.multDesgaste[i] * 2.0f)));
        cicloPlaneta[i] = {nombresEst[i], clima.multComida[i], desgasteEntero};
    }
    estaciones.configurar_estaciones(cicloPlaneta);

    vaciarComidas();
    vaciarPoblacion();
    mezclarBolsaComida();
    inicializarParticulasClima();

    motorDesastres.reiniciar();
    motorDesastres.setDesastresPermitidos(desastresPlaneta);
    alertaDesastre = ResultadoDesastre{};
    tiempoAlertaDesastre = 0.0f;

    const int rangoX = std::max(1, static_cast<int>(tamanoMundo.x) - 80);
    const int rangoY = std::max(1, static_cast<int>(tamanoMundo.y) - 80);

    for (const auto& bg : colonia)
    {
        const float x = 40.0f + static_cast<float>(std::rand() % rangoX);
        const float y = 40.0f + static_cast<float>(std::rand() % rangoY);
        agregarBichitoAlFinal(restaurarBichitoHistoria(bg, x, y), true, false);
    }

    // Comida inicial ya distribuida con el patrón espacial del planeta (se nota desde el segundo 0)
    const int comidaInicial = std::clamp(clima.maxComidaActiva / 3, 12, 30);
    for (int i = 0; i < comidaInicial; ++i)
    {
        const int prio = obtenerRarezaSiguiente();
        const int pts = prio == 1 ? 50 : (prio == 2 ? 30 : 15);
        const sf::Vector2f pos = generarPosicionComida(0);
        agregarComida(pos.x, pos.y, prio, pts);
    }

    intervaloComida = calcularIntervaloComida(estaciones.obtener_actual().nombre);
    temporizadorComida = 0.0f;
}

std::vector<BichitoGuardado> MotorGrafico::exportarColoniaHistoria() const
{
    std::vector<BichitoGuardado> salida;
    salida.reserve(static_cast<std::size_t>(poblacion.longitud()));
    for (int i = 0; i < poblacion.longitud(); ++i)
    {
        const Bichito b = poblacion.obtener(i);
        if (!b.estaCondenado() && b.getVida() > 0.0f)
            salida.push_back(guardarBichitoHistoria(b));
    }
    return salida;
}

std::vector<BichitoGuardado> MotorGrafico::extraerBichitosParaNave(int maximo)
{
    std::vector<BichitoGuardado> embarcados;
    while (static_cast<int>(embarcados.size()) < maximo && poblacion.longitud() > 0)
    {
        const int idx = poblacion.longitud() - 1;
        const Bichito b = poblacion.obtener(idx);
        embarcados.push_back(guardarBichitoHistoria(b));
        eliminarBichitoEn(idx, false, false);
    }
    return embarcados;
}

int MotorGrafico::buscarBichito(float x, float y, float radio) const
{
    int idEncontrado = -1;
    float mejorDistSq = radio * radio;
    for (int i = 0; i < poblacion.longitud(); ++i)
    {
        const Bichito& b = poblacion.obtenerRef(i);
        if (b.estaCondenado() || b.getVida() <= 0.0f)
            continue;
        const float dx = b.getX() - x;
        const float dy = b.getY() - y;
        const float distSq = dx * dx + dy * dy;
        if (distSq <= mejorDistSq)
        {
            mejorDistSq = distSq;
            idEncontrado = b.getId();
        }
    }
    return idEncontrado;
}

bool MotorGrafico::seleccionarBichitoParaEstadisticas(int id)
{
    int indice = -1;
    if (!indicesBichitos.buscar(id, indice))
        return false;

    idBichitoSeleccionado = id;
    panelGenetica.seleccionar(poblacion.obtenerRef(indice));
    return true;
}

float MotorGrafico::calcularFuelConversion(const std::vector<int>& ids) const
{
    float total = 0.0f;
    for (int id : ids)
    {
        int indice = -1;
        if (!indicesBichitos.buscar(id, indice))
            continue;
        const Bichito& b = poblacion.obtenerRef(indice);
        if (b.estaCondenado() || b.getVida() <= 0.0f)
            continue;
        float multiplicador = 1.0f;
        const Genoma genetica = b.getGenetica();
        if (b.esPortador())
            multiplicador = std::max(multiplicador,
                infoDeGenHistoria(GenHistoria::PortadorAstrofago).multCombustible);
        if (genetica.genEstatico1 != GenEstatico::NINGUNO)
            multiplicador = std::max(multiplicador,
                infoDeGenHistoria(desdeGenEstatico(genetica.genEstatico1)).multCombustible);
        if (genetica.genEstatico2 != GenEstatico::NINGUNO)
            multiplicador = std::max(multiplicador,
                infoDeGenHistoria(desdeGenEstatico(genetica.genEstatico2)).multCombustible);
        total += 5.0f * multiplicador;
    }
    return total;
}

float MotorGrafico::convertirBichitosAFuel(const std::vector<int>& ids)
{
    const float combustible = calcularFuelConversion(ids);
    for (int id : ids)
        eliminarBichitoPorId(id);
    return combustible;
}

bool MotorGrafico::sacrificarBichito(int id)
{
    int indice = -1;
    if (!indicesBichitos.buscar(id, indice))
        return false;
    eliminarBichitoEn(indice);
    return true;
}

bool MotorGrafico::actualizarMutacionesHistoria(float dt, EstadoHistoria& historia, std::string& genNuevoNombre)
{
    bool nuevoDescubierto = false;
    if (!pausado && genNativoPlaneta != GenHistoria::Ninguno)
        temporizadorMutacionHistoria += dt * velocidadSim;

    for (int i = 0; i < poblacion.longitud(); ++i)
    {
        const Bichito& b = poblacion.obtenerRef(i);
        if (b.esPortador() && historia.descubrirGen(GenHistoria::PortadorAstrofago))
        {
            genNuevoNombre = infoDeGenHistoria(GenHistoria::PortadorAstrofago).nombre;
            nuevoDescubierto = true;
        }
        const Genoma gm = b.getGenetica();
        if (gm.genEstatico1 != GenEstatico::NINGUNO)
        {
            const GenHistoria gh = desdeGenEstatico(gm.genEstatico1);
            if (historia.descubrirGen(gh))
            {
                genNuevoNombre = infoDeGenHistoria(gh).nombre;
                nuevoDescubierto = true;
            }
        }
        if (gm.genEstatico2 != GenEstatico::NINGUNO)
        {
            const GenHistoria gh = desdeGenEstatico(gm.genEstatico2);
            if (historia.descubrirGen(gh))
            {
                genNuevoNombre = infoDeGenHistoria(gh).nombre;
                nuevoDescubierto = true;
            }
        }
    }

    if (!pausado && genNativoPlaneta != GenHistoria::Ninguno && poblacion.longitud() > 0)
    {
        if (temporizadorMutacionHistoria >= RETRASO_PRIMER_GEN_HISTORIA_SEGUNDOS)
        {
            temporizadorMutacionHistoria -= RETRASO_PRIMER_GEN_HISTORIA_SEGUNDOS;
            const int idx = std::rand() % poblacion.longitud();
            Bichito& b = poblacion.obtenerRef(idx);
            if (!b.estaCondenado())
            {
                const InfoGenHistoria info = infoDeGenHistoria(genNativoPlaneta);
                if (info.esPortadorFinal && !b.esPortador())
                {
                    b.setPortador(true);
                    if (historia.descubrirGen(GenHistoria::PortadorAstrofago))
                    {
                        genNuevoNombre = info.nombre;
                        nuevoDescubierto = true;
                    }
                }
                else if (!info.esPortadorFinal && info.genReal != GenEstatico::NINGUNO && !b.tieneGen(info.genReal))
                {
                    if (b.agregarGenEstatico(info.genReal) && historia.descubrirGen(genNativoPlaneta))
                    {
                        genNuevoNombre = info.nombre;
                        nuevoDescubierto = true;
                        registrarEnArbolGenealogico(b, true);
                    }
                }
            }
        }
    }

    return nuevoDescubierto;
}

void MotorGrafico::quitarBichito()
{
    if (poblacion.longitud() > 0)
        eliminarBichitoEn(poblacion.longitud() - 1);
}

void MotorGrafico::cargarSimulacionGeneral()
{
    modoActual = ModoSimulacion::Normal;
    capacidadPoblacionHistoria = 0;
    pausado = true;
    climaPlanetaActivo = false;
    climaActual = ClimaPlaneta::porDefecto();
    nombrePlanetaActual.clear();
    tiempoBannerEntrada = 0.0f;
    tiempoCambioEstacion = duracionEstacionBase;
    temporizadorEstacion = 0.0f;
    estaciones.restaurar_defecto();

    vaciarComidas();
    vaciarPoblacion();
    mezclarBolsaComida();

    const int rangoX = std::max(1, static_cast<int>(tamanoMundo.x) - 80);
    const int rangoY = std::max(1, static_cast<int>(tamanoMundo.y) - 80);
    const int cantidadInicial = std::max(1, bichitosIniciales);
    for (int i = 0; i < cantidadInicial; ++i) {
        const float x = 40.0f + static_cast<float>(std::rand() % rangoX);
        const float y = 40.0f + static_cast<float>(std::rand() % rangoY);
        const float vidaInicial = 40.0f + static_cast<float>(std::rand() % 56);

        Bichito b(i + 1, vidaInicial, x, y, generarGenomaInicial());
        agregarBichitoAlFinal(b);
    }

    constexpr int COMIDA_INICIAL_GENERAL = 18;
    for (int i = 0; i < COMIDA_INICIAL_GENERAL; ++i) {
        const int prioridad = obtenerRarezaSiguiente();
        const int puntosVida = puntosPorPrioridad(prioridad);
        const float cx = 30.0f + (static_cast<float>(std::rand()) / RAND_MAX) * (Config::ANCHO_MUNDO - 60.0f);
        const float cy = 30.0f + (static_cast<float>(std::rand()) / RAND_MAX) * (Config::ALTO_MUNDO - 60.0f);
        agregarComida(cx, cy, prioridad, puntosVida);
    }

    intervaloComida = calcularIntervaloComida(estaciones.obtener_actual().nombre);
    temporizadorComida = 0.0f;
    tiempoAlertaDesastre = 0.0f;
    motorDesastres.reiniciar();
}

void MotorGrafico::cargarEscenarioCompetencia(int nAgentes)
{
    if (nAgentes < 0) nAgentes = agentesCompetencia;
    if (nAgentes < 1) nAgentes = 1;

    modoActual = ModoSimulacion::EscenarioCompetencia;
    vaciarComidas();
    vaciarPoblacion();

    float centroX = tamanoMundo.x / 2.0f;
    float centroY = tamanoMundo.y / 2.0f;
    agregarComida(centroX, centroY, 1, 50);

    float radioInicial = 300.0f;
    for (int i = 0; i < nAgentes; ++i) {
        float angulo = (2.0f * 3.14159f / nAgentes) * i;
        float bx = centroX + radioInicial * std::cos(angulo);
        float by = centroY + radioInicial * std::sin(angulo);

        Bichito b(i + 1, 20.0f, bx, by);
        b.setTarget(centroX, centroY);
        b.setEstado(EstadoBichito::BuscandoComida);
        agregarBichitoAlFinal(b);
    }
}

void MotorGrafico::cargarEscenarioReproduccion()
{
    modoActual = ModoSimulacion::EscenarioReproduccion;
    vaciarComidas();
    vaciarPoblacion();

    float centroX = tamanoMundo.x / 2.0f;
    float centroY = tamanoMundo.y / 2.0f;

    Bichito b1(1, 50.0f, centroX - 80.0f, centroY);
    Bichito b2(2, 50.0f, centroX + 80.0f, centroY);

    b1.setTarget(centroX - 10.0f, centroY);
    b2.setTarget(centroX + 10.0f, centroY);

    b1.setEstado(EstadoBichito::BuscandoPareja);
    b2.setEstado(EstadoBichito::BuscandoPareja);

    agregarBichitoAlFinal(b1);
    agregarBichitoAlFinal(b2);
}

void MotorGrafico::procesarEvento(const sf::Event& evento)
{
    if (panelGenetica.procesarEvento(evento, *registroGenetico))
        return;

    if (evento.type == sf::Event::KeyPressed) {
        // Las teclas de escenarios se gestionan solo en PantallaSimulacion.
    }

    if (evento.type == sf::Event::MouseButtonPressed &&
        evento.mouseButton.button == sf::Mouse::Left &&
        static_cast<float>(evento.mouseButton.x) < tamanoMundo.x &&
        static_cast<float>(evento.mouseButton.y) < tamanoMundo.y) {

        const float mx = static_cast<float>(evento.mouseButton.x);
        const float my = static_cast<float>(evento.mouseButton.y);
        const float radioClic = 20.0f;

        int idEncontrado = -1;
        float mejorDistSq = radioClic * radioClic;

        for (int i = 0; i < poblacion.longitud(); ++i) {
            const Bichito& b = poblacion.obtenerRef(i);
            const float dx = b.getX() - mx;
            const float dy = b.getY() - my;
            const float distSq = dx * dx + dy * dy;
            if (distSq <= mejorDistSq) {
                mejorDistSq = distSq;
                idEncontrado = b.getId();
            }
        }

        if (idEncontrado != -1) {
            if (idBichitoSeleccionado == idEncontrado) {
                idBichitoSeleccionado = -1;
                panelGenetica.cerrar();
            } else {
                idBichitoSeleccionado = idEncontrado;
                int indice = -1;
                if (indicesBichitos.buscar(idEncontrado, indice))
                    panelGenetica.seleccionar(poblacion.obtenerRef(indice));
            }
        } else {
            idBichitoSeleccionado = -1;
            panelGenetica.cerrar();
            agregarComida(mx, my, prioridadComida, puntosPorPrioridad(prioridadComida), OrigenComida::Clic);
        }
    }
}

void MotorGrafico::actualizar(float dt)
{
    tiempoVisual += dt;
    actualizarEfectosClima(dt);
    if (tiempoAlertaDesastre > 0.0f)
        tiempoAlertaDesastre = std::max(0.0f, tiempoAlertaDesastre - dt);
    if (tiempoBannerEntrada > 0.0f)
        tiempoBannerEntrada = std::max(0.0f, tiempoBannerEntrada - dt);

    if (pausado) return;
    actualizarFisica(dt * velocidadSim);
}

void MotorGrafico::actualizarFisica(float dt)
{
    tiempoSimulacion += dt;

    temporizadorEstacion += dt;
    if (temporizadorEstacion >= tiempoCambioEstacion) {
        estaciones.siguiente_estacion();
        temporizadorEstacion = 0.0f;
        intervaloComida = calcularIntervaloComida(estaciones.obtener_actual().nombre);
        inicializarParticulasClima();
    }

    Estacion estacionActual = estaciones.obtener_actual();
    const int idxEst = estaciones.obtener_indice_actual();

    if (modoActual == ModoSimulacion::EscenarioCompetencia) {
        procesarEscenarioCompetencia(dt);
    } else if (modoActual == ModoSimulacion::EscenarioReproduccion) {
        procesarEscenarioReproduccion(dt);
    } else {
        procesarSimulacionGeneral(dt);
    }

    const float desgastePorSeg = climaPlanetaActivo
                                     ? (Balance::FACTOR_DESGASTE_CLIMA * climaActual.multDesgaste[static_cast<std::size_t>(idxEst)])
                                     : (estacionActual.desgasteVida * Balance::FACTOR_DESGASTE_NORMAL);

    for (int i = 0; i < poblacion.longitud(); ++i) {
        Bichito& b = poblacion.obtenerRef(i);
        b.envejecer(dt * Balance::ANIOS_POR_SEGUNDO);
        b.cambiarVida(-(desgastePorSeg * dt));

        if (b.getCooldownReproduccion() > 0.0f) {
            b.setCooldownReproduccion(b.getCooldownReproduccion() - dt);
        }
    }

    procesarMuertesPorHambre();
    procesarMuertesPorVejez();
}

void MotorGrafico::procesarEscenarioCompetencia(float dt)
{
    if (comidasActivas.longitud() == 0)
    {
        for (int i = 0; i < poblacion.longitud(); ++i)
        {
            Bichito &b = poblacion.obtenerRef(i);
            if (b.estaCondenado())
            {
                b.actualizarSoloPaseo(dt);
            }
        }
        return;
    }

    Comida& comidaUnica = comidasActivas.obtenerRef(0);
    float radioColisionComida = 15.0f;

    for (int i = 0; i < poblacion.longitud(); ++i) {
        Bichito& b = poblacion.obtenerRef(i);
        if (b.estaCondenado())
        {
            b.actualizarSoloPaseo(dt);
            continue;
        }
        b.setTarget(comidaUnica.getX(), comidaUnica.getY());
        b.moverHaciaObjetivo(dt);

    }

    if (comidaUnica.isActiva())
    {
        int indiceGanador = -1;
        float menorDistancia = 999999.0f;
        std::vector<int> empatados;
        for (int i = 0; i < poblacion.longitud(); ++i)
        {
            Bichito& b = poblacion.obtenerRef(i);
            if (b.estaCondenado())
                continue;
            const float dx = comidaUnica.getX() - b.getX();
            const float dy = comidaUnica.getY() - b.getY();
            const float dist = std::sqrt(dx * dx + dy * dy);
            if (dist <= radioColisionComida)
            {
                if (dist < menorDistancia - 0.01f)
                {
                    menorDistancia = dist;
                    empatados.clear();
                    empatados.push_back(i);
                }
                else if (std::abs(dist - menorDistancia) <= 0.01f)
                {
                    empatados.push_back(i);
                }
            }
        }
        if (!empatados.empty())
        {
            indiceGanador = empatados[static_cast<std::size_t>(std::rand()) % empatados.size()];
            Bichito& ganador = poblacion.obtenerRef(indiceGanador);
            comidaUnica.setActiva(false);
            ganador.cambiarVida(static_cast<float>(comidaUnica.getPuntosDeVida()));
            std::cout << "¡El Bichito ID " << ganador.getId() << " ha ganado la comida y aumentado su vida!\n";
        }
    }

    if (!comidaUnica.isActiva()) {
        vaciarComidas();
    }
}

void MotorGrafico::procesarEscenarioReproduccion(float dt)
{
    float radioProximidad = 35.0f;
    float tiempoRequerido = 2.0f;

    for (int i = 0; i < poblacion.longitud(); ++i) {
        Bichito& b = poblacion.obtenerRef(i);
        if (b.estaCondenado())
            b.actualizarSoloPaseo(dt);
        else
            b.moverHaciaObjetivo(dt);
    }

    if (poblacion.longitud() >= 2 &&
        !poblacion.obtenerRef(0).estaCondenado() &&
        !poblacion.obtenerRef(1).estaCondenado()) {
        Bichito& b1 = poblacion.obtenerRef(0);
        Bichito& b2 = poblacion.obtenerRef(1);

        float dx = b1.getX() - b2.getX();
        float dy = b1.getY() - b2.getY();
        float dist = std::sqrt(dx * dx + dy * dy);

        if (dist <= radioProximidad) {
            b1.setTiempoCercaPareja(b1.getTiempoCercaPareja() + dt);
            b2.setTiempoCercaPareja(b2.getTiempoCercaPareja() + dt);

            if (b1.getTiempoCercaPareja() >= tiempoRequerido) {
                float hijoX = (b1.getX() + b2.getX()) / 2.0f;
                float hijoY = (b1.getY() + b2.getY()) / 2.0f;

                const int nuevoId = GeneradorId::siguiente();
                Bichito hijo(nuevoId, 40.0f, hijoX, hijoY);
                hijo.setGeneracion(std::max(b1.getGeneracion(), b2.getGeneracion()) + 1);
                hijo.setPadres(b1.getId(), b2.getId(), false);
                hijo.setTarget(hijoX + (rand() % 100 - 50), hijoY + (rand() % 100 - 50));
                agregarBichitoAlFinal(hijo);

                std::cout << "¡Nacio un nuevo Bichito (ID: " << nuevoId << ") por reproduccion!\n";

                Bichito& p1 = poblacion.obtenerRef(0);
                Bichito& p2 = poblacion.obtenerRef(1);

                p1.setTiempoCercaPareja(0.0f);
                p2.setTiempoCercaPareja(0.0f);
                p1.setTarget(p1.getX() - 100.0f, p1.getY());
                p2.setTarget(p2.getX() + 100.0f, p2.getY());
            }
        } else {
            b1.setTiempoCercaPareja(0.0f);
            b2.setTiempoCercaPareja(0.0f);
        }
    }
}

sf::Vector2f MotorGrafico::generarPosicionComida(int idxEstacion) const
{
    auto rand01 = []() {
        return static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
    };

    const float margen = 34.0f;
    const float w = tamanoMundo.x;
    const float h = tamanoMundo.y;
    const float cx = w * 0.5f;
    const float cy = h * 0.5f;

    if (!climaPlanetaActivo)
    {
        return sf::Vector2f(margen + rand01() * (w - 2.0f * margen),
                            margen + rand01() * (h - 2.0f * margen));
    }

    switch (climaActual.patronComida)
    {
    case PatronComida::OasisCentral:
    {
        const float radioMax = std::min(w, h) * 0.30f;
        const float ang = rand01() * 6.283185f;
        const float r = std::sqrt(rand01()) * radioMax;
        return sf::Vector2f(std::clamp(cx + std::cos(ang) * r, margen, w - margen),
                            std::clamp(cy + std::sin(ang) * r, margen, h - margen));
    }
    case PatronComida::BordesSeguros:
    {
        const float radioNucleo = std::min(w, h) * 0.27f;
        for (int intento = 0; intento < 18; ++intento)
        {
            const float px = margen + rand01() * (w - 2.0f * margen);
            const float py = margen + rand01() * (h - 2.0f * margen);
            const float dx = px - cx;
            const float dy = py - cy;
            if (dx * dx + dy * dy >= radioNucleo * radioNucleo)
                return sf::Vector2f(px, py);
        }
        return sf::Vector2f(margen + 20.0f, margen + rand01() * (h - 2.0f * margen));
    }
    case PatronComida::Mareas:
    {
        const bool mareaOeste = (idxEstacion == 0 || idxEstacion == 1);
        const float minX = mareaOeste ? margen : (w * 0.52f);
        const float maxX = mareaOeste ? (w * 0.48f) : (w - margen);
        return sf::Vector2f(minX + rand01() * std::max(10.0f, maxX - minX),
                            margen + rand01() * (h - 2.0f * margen));
    }
    case PatronComida::AnilloOrbital:
    {
        const float rMin = std::min(w, h) * 0.23f;
        const float rMax = std::min(w, h) * 0.40f;
        const float ang = rand01() * 6.283185f;
        const float r = rMin + rand01() * (rMax - rMin);
        return sf::Vector2f(std::clamp(cx + std::cos(ang) * r, margen, w - margen),
                            std::clamp(cy + std::sin(ang) * r, margen, h - margen));
    }
    case PatronComida::Racimos:
    case PatronComida::Pulsos:
    case PatronComida::Uniforme:
    default:
        return sf::Vector2f(margen + rand01() * (w - 2.0f * margen),
                            margen + rand01() * (h - 2.0f * margen));
    }
}

void MotorGrafico::generarComidaSegunClima(int idxEstacion)
{
    const int maxComida = climaPlanetaActivo ? climaActual.maxComidaActiva : 80;
    if (comidasActivas.longitud() >= maxComida)
        return;

    int cantidad = 1;
    if (climaPlanetaActivo)
    {
        if (climaActual.patronComida == PatronComida::Racimos)
            cantidad = 2 + (std::rand() % 2); // 2 o 3 frutas juntas
        else if (climaActual.patronComida == PatronComida::Pulsos && idxEstacion <= 1)
            cantidad = 2; // Ráfagas dobles en estaciones fértiles
    }

    const sf::Vector2f centro = generarPosicionComida(idxEstacion);
    const float margen = 30.0f;

    for (int k = 0; k < cantidad && comidasActivas.longitud() < maxComida; ++k)
    {
        const int prioridad = obtenerRarezaSiguiente();
        const int puntosVida = puntosPorPrioridad(prioridad);
        float px = centro.x;
        float py = centro.y;
        if (k > 0)
        {
            const float ang = static_cast<float>(std::rand() % 360) * 0.017453f;
            const float dist = 22.0f + static_cast<float>(std::rand() % 34);
            px = std::clamp(centro.x + std::cos(ang) * dist, margen, tamanoMundo.x - margen);
            py = std::clamp(centro.y + std::sin(ang) * dist, margen, tamanoMundo.y - margen);
        }
        agregarComida(px, py, prioridad, puntosVida);
    }
}

void MotorGrafico::procesarSimulacionGeneral(float dt)
{
    temporizadorComida += dt;

    if (temporizadorComida >= intervaloComida)
    {
        generarComidaSegunClima(estaciones.obtener_indice_actual());
        intervaloComida = calcularIntervaloComida(estaciones.obtener_actual().nombre);
        temporizadorComida = 0.0f;
    }

    rtreeComida.limpiar();
    for (int i = 0; i < comidasActivas.longitud(); ++i) {
        const Comida& c = comidasActivas.obtenerRef(i);
        if (c.isActiva()) {
            rtreeComida.insertar(c.getId(), c.getX(), c.getY());
        }
    }

    // Los bichitos tambien usan este grafo para navegar; ocultarlo solo desactiva su dibujo.
    if (grafoSucio) {
        actualizarGrafoComida();
    }

    const int poblacionAntes = poblacion.longitud();
    std::vector<Bichito> nacimientos;
    const std::string nombreEstacion = estaciones.obtener_actual().nombre;
    for (int i = 0; i < poblacionAntes; ++i) {
        Bichito &bichito = poblacion.obtenerRef(i);
        const bool permitirReproduccion = !climaPlanetaActivo ||
            capacidadPoblacionHistoria <= 0 ||
            poblacion.longitud() < capacidadPoblacionHistoria;
        bichito.actualizar(dt, comidasActivas, indicesComida, rtreeComida, grafoComida,
                           poblacion, indicesBichitos, nacimientos,
                           nombreEstacion == "Verano", nombreEstacion == "Invierno",
                           permitirReproduccion);
    }
    for (Bichito& nacido : nacimientos)
    {
        if (poblacion.longitud() < capacidadPoblacionHistoria || capacidadPoblacionHistoria <= 0)
        {
            agregarBichitoAlFinal(nacido);
        }
    }

    for (int i = comidasActivas.longitud() - 1; i >= 0; --i) {
        Comida& c = comidasActivas.obtenerRef(i);
        if (!c.isActiva())
            eliminarComidaEn(i);
    }

    const auto eliminar = [this](int id) { eliminarBichitoPorId(id); };
    const bool ocurrioDesastre = climaPlanetaActivo
        ? motorDesastres.actualizarHistoria(dt, poblacion, eliminar)
        : motorDesastres.actualizar(dt, poblacion, eliminar);
    if (ocurrioDesastre)
    {
        const ResultadoDesastre& res = motorDesastres.getUltimoResultado();
        if (res.bajasReales > 0)
        {
            mostrarAlertaDesastre(res);
        }
    }
}

void MotorGrafico::dibujar(sf::RenderTarget& destino, GestorRecursos& recursos,
                           bool mostrarGrafoComida,
                           const std::vector<int>& bichitosResaltados)
{
    this->mostrarGrafoComida = mostrarGrafoComida;
    const std::string estacion = enMinusculas(estaciones.obtener_actual().nombre);
    recursos.dibujarFondo(destino, "fondos/fondo_" + estacion, sf::Vector2u(250, 180),
    colorFondoEstacion(estacion), sf::Vector2f(0.0f, 0.0f), tamanoMundo);

    // Textura sutil pixel art del terreno planetario (250x180 escalado 4x sin suavizado)
    const int idxTerreno = climaPlanetaActivo ? static_cast<int>(climaActual.efecto) : 0;
    recursos.dibujarFondo(destino, "terreno/planeta_" + std::to_string(idxTerreno),
                          sf::Vector2u(250, 180), sf::Color::Transparent,
                          sf::Vector2f(0.0f, 0.0f), tamanoMundo);

    // Capa atmosférica del planeta (guías geométricas + tinte sobrio debajo de las entidades)
    if (climaPlanetaActivo)
        dibujarAtmosferaPlaneta(destino);

    if (mostrarGrafoComida)
        dibujarGrafoComida(destino);

    for (int i = 0; i < comidasActivas.longitud(); ++i) {
        const Comida& c = comidasActivas.obtenerRef(i);
        if (!c.isActiva()) continue;

        const sf::Texture& tex = recursos.textura("entidades/comida_" + std::to_string(c.getPrioridad()),
        sf::Vector2u(8, 8), colorComida(c.getPrioridad()),
        Forma::Circulo);
        sf::Sprite sprite(tex);
        sprite.setOrigin(tex.getSize().x / 2.0f, tex.getSize().y / 2.0f);
        sprite.setScale(Config::ESCALA_COMIDA, Config::ESCALA_COMIDA);
        const float cx = std::round(c.getX());
        const float cy = std::round(c.getY());
        sprite.setPosition(cx, cy);
        destino.draw(sprite);

        // Destello pixel art sutil en la comida dorada rara (prioridad 1)
        if (c.getPrioridad() == 1 && (static_cast<int>(tiempoVisual * 4.0f + c.getId()) % 3) == 0)
        {
            sf::RectangleShape brillo(sf::Vector2f(4.0f, 4.0f));
            brillo.setPosition(cx + 6.0f, cy - 10.0f);
            brillo.setFillColor(sf::Color(255, 252, 200, 210));
            destino.draw(brillo);
        }
    }

    for (int i = 0; i < poblacion.longitud(); ++i) {
        const Bichito& b = poblacion.obtenerRef(i);

        // Sombra pixel art sutil debajo de cada bichito (da profundidad al terreno)
        sf::RectangleShape sombra(sf::Vector2f(16.0f, 4.0f));
        sombra.setOrigin(8.0f, 2.0f);
        sombra.setPosition(std::round(b.getX()), std::round(b.getY() + 11.0f));
        sombra.setFillColor(sf::Color(4, 8, 16, 85));
        destino.draw(sombra);

        if (b.tieneGen(GenEstatico::VAMPIRISMO))
        {
            sf::CircleShape aura(45.0f);
            aura.setOrigin(45.0f, 45.0f);
            aura.setPosition(b.getX(), b.getY());
            aura.setFillColor(sf::Color(170, 45, 105, 24));
            aura.setOutlineThickness(1.0f);
            aura.setOutlineColor(sf::Color(210, 80, 145, 75));
            destino.draw(aura);
        }
        if (b.getDestelloTeletransporte() > 0.0f)
        {
            const sf::Uint8 alpha = static_cast<sf::Uint8>(
                180.0f * std::min(1.0f, b.getDestelloTeletransporte() / 0.18f));
            sf::CircleShape destello(25.0f);
            destello.setOrigin(25.0f, 25.0f);
            destello.setPosition(b.getX(), b.getY());
            destello.setFillColor(sf::Color(120, 230, 255, alpha));
            destino.draw(destello);
        }

        if (b.esPortador())
        {
            // Aro 100% pixel art giratorio alrededor del legendario Gen Portador
            const float radioP = 20.0f + std::sin(tiempoVisual * 5.0f + static_cast<float>(b.getId())) * 2.5f;
            for (int k = 0; k < 12; ++k)
            {
                const float ang = (static_cast<float>(k) / 12.0f) * 6.283185f + tiempoVisual * 2.2f;
                sf::RectangleShape pxAro(sf::Vector2f(4.0f, 4.0f));
                pxAro.setPosition(std::floor((b.getX() + std::cos(ang) * radioP) / 4.0f) * 4.0f,
                                  std::floor((b.getY() + std::sin(ang) * radioP) / 4.0f) * 4.0f);
                pxAro.setFillColor((k % 2 == 0) ? sf::Color(255, 235, 95, 235) : sf::Color(255, 185, 45, 200));
                destino.draw(pxAro);
            }
        }

        const sf::Texture& tex = recursos.textura("entidades/bichito", sf::Vector2u(16, 16),
        sf::Color::White, Forma::Circulo);
        sf::Sprite sprite(tex);
        sprite.setOrigin(tex.getSize().x / 2.0f, tex.getSize().y / 2.0f);
        sprite.setColor(b.esPortador() ? sf::Color(255, 225, 75) : colorPorGenoma(b.getGenetica()));

        float diametro = 20.0f;
        if (Config::BICHITO_CRECE)
            diametro = 2.0f * (10.0f + b.getVida() / 10.0f);

        float escala = diametro / static_cast<float>(tex.getSize().x);
        sprite.setScale(escala, escala);
        sprite.setPosition(std::round(b.getX()), std::round(b.getY()));
        destino.draw(sprite);

        if (b.getId() == idBichitoSeleccionado)
        {
            const float radioResalte = diametro * 0.5f + 6.0f;
            sf::CircleShape resalte(radioResalte);
            resalte.setOrigin(radioResalte, radioResalte);
            resalte.setPosition(std::round(b.getX()), std::round(b.getY()));
            resalte.setFillColor(sf::Color::Transparent);
            resalte.setOutlineThickness(3.0f);
            resalte.setOutlineColor(sf::Color(255, 230, 90, 245));
            destino.draw(resalte);
        }
        else if (std::find(bichitosResaltados.begin(), bichitosResaltados.end(), b.getId()) !=
                 bichitosResaltados.end())
        {
            const float radioResalte = diametro * 0.5f + 7.0f;
            sf::CircleShape resalte(radioResalte);
            resalte.setOrigin(radioResalte, radioResalte);
            resalte.setPosition(std::round(b.getX()), std::round(b.getY()));
            resalte.setFillColor(sf::Color::Transparent);
            resalte.setOutlineThickness(3.0f);
            resalte.setOutlineColor(sf::Color(110, 255, 170, 245));
            destino.draw(resalte);
        }
    }

    if (climaPlanetaActivo && climaActual.efecto != EfectoAtmosferico::EstacionalClasico)
        dibujarParticulasPlaneta(destino, estacion);
    else
        dibujarEfectosEstacion(destino, estacion);

    dibujarAnimacionDesastre(destino);

    if (climaPlanetaActivo)
    {
        dibujarHudClima(destino, recursos);
        dibujarBannerEntradaPlaneta(destino, recursos);
    }

    dibujarAlertaDesastre(destino, recursos);

    // Marco sutil pixel art tipo visor orbital en las 4 esquinas del mundo
    {
        const sf::Color cVisor(95, 225, 215, 115);
        const float wM = tamanoMundo.x;
        const float hM = tamanoMundo.y;
        const float m = 8.0f;
        const float l = 20.0f;
        auto barra = [&](float x, float y, float w, float h) {
            sf::RectangleShape r(sf::Vector2f(w, h));
            r.setPosition(x, y);
            r.setFillColor(cVisor);
            destino.draw(r);
        };
        barra(m, m, l, 4.0f);             barra(m, m, 4.0f, l);
        barra(wM - m - l, m, l, 4.0f);    barra(wM - m - 4.0f, m, 4.0f, l);
        barra(m, hM - m - 4.0f, l, 4.0f); barra(m, hM - m - l, 4.0f, l);
        barra(wM - m - l, hM - m - 4.0f, l, 4.0f); barra(wM - m - 4.0f, hM - m - l, 4.0f, l);
    }

    int indiceSeleccionado = -1;
    if (indicesBichitos.buscar(idBichitoSeleccionado, indiceSeleccionado))
        panelGenetica.actualizarSeleccion(poblacion.obtenerRef(indiceSeleccionado));
    panelGenetica.dibujar(destino, recursos, *registroGenetico);
}

void MotorGrafico::mostrarAlertaDesastre(const ResultadoDesastre& resultado)
{
    alertaDesastre = resultado;
    tiempoAlertaDesastre = duracionAlertaDesastre;
}

void MotorGrafico::dibujarAlertaDesastre(sf::RenderTarget& destino, GestorRecursos& recursos) const
{
    if (tiempoAlertaDesastre <= 0.0f || alertaDesastre.tipo == TipoDesastre::Ninguno)
        return;

    const float tiempoTranscurrido = duracionAlertaDesastre - tiempoAlertaDesastre;

    float factorAlpha = 1.0f;
    if (tiempoAlertaDesastre < 1.0f)
        factorAlpha = std::max(0.0f, tiempoAlertaDesastre);

    const sf::Color acento = colorDesastre(alertaDesastre.tipo);

    if (tiempoTranscurrido < 0.65f)
    {
        const float flash = 1.0f - (tiempoTranscurrido / 0.65f);
        sf::RectangleShape overlay(tamanoMundo);
        overlay.setPosition(0.0f, 0.0f);
        overlay.setFillColor(sf::Color(acento.r, acento.g, acento.b,
                                       static_cast<sf::Uint8>(flash * 110.0f)));
        destino.draw(overlay);
    }

    const float cx = tamanoMundo.x / 2.0f;
    const float cy = tamanoMundo.y / 2.0f;
    const sf::Vector2f tamPanel(680.0f, 185.0f);

    sf::RectangleShape panel(tamPanel);
    panel.setOrigin(tamPanel.x / 2.0f, tamPanel.y / 2.0f);
    panel.setPosition(cx, cy);
    panel.setFillColor(sf::Color(14, 14, 22, static_cast<sf::Uint8>(225.0f * factorAlpha)));
    panel.setOutlineThickness(5.0f);
    panel.setOutlineColor(sf::Color(acento.r, acento.g, acento.b,
                                    static_cast<sf::Uint8>(255.0f * factorAlpha)));
    destino.draw(panel);

    auto centrarTexto = [](sf::Text& t, float x, float y) {
        const sf::FloatRect b = t.getLocalBounds();
        t.setOrigin(std::round(b.left + b.width / 2.0f), std::round(b.top + b.height / 2.0f));
        t.setPosition(std::round(x), std::round(y));
    };

    const sf::Uint8 alphaTexto = static_cast<sf::Uint8>(255.0f * factorAlpha);

    const std::string encabezadoStr = (alertaDesastre.tipo == TipoDesastre::Sobrepoblacion)
                                          ? "¡ENTROPÍA EQUILIBRA LA POBLACIÓN!"
                                          : "¡DESASTRE NATURAL!";
    sf::Text txtEncabezado(utf8(encabezadoStr), recursos.fuente(), 18);
    txtEncabezado.setFillColor(sf::Color(acento.r, acento.g, acento.b, alphaTexto));
    txtEncabezado.setOutlineColor(sf::Color(0, 0, 0, alphaTexto));
    txtEncabezado.setOutlineThickness(2.0f);
    centrarTexto(txtEncabezado, cx, cy - 58.0f);
    destino.draw(txtEncabezado);

    sf::Text txtTitulo(utf8(tituloImpactante(alertaDesastre.tipo)), recursos.fuente(), 38);
    txtTitulo.setStyle(sf::Text::Bold);
    txtTitulo.setFillColor(sf::Color(255, 255, 255, alphaTexto));
    txtTitulo.setOutlineColor(sf::Color(0, 0, 0, alphaTexto));
    txtTitulo.setOutlineThickness(3.0f);
    centrarTexto(txtTitulo, cx, cy - 10.0f);
    destino.draw(txtTitulo);

    const std::string nStr = std::to_string(alertaDesastre.bajasReales);
    std::string bajasStr;
    switch (alertaDesastre.tipo)
    {
    case TipoDesastre::Meteoritos:         bajasStr = "LOS METEORITOS HAN ELIMINADO " + nStr + " BICHITOS"; break;
    case TipoDesastre::LluviaAcida:        bajasStr = "LA LLUVIA ÁCIDA HA ELIMINADO " + nStr + " BICHITOS"; break;
    case TipoDesastre::TormentaSolar:      bajasStr = "LA TORMENTA SOLAR HA ELIMINADO " + nStr + " BICHITOS"; break;
    case TipoDesastre::ErupcionVolcanica:  bajasStr = "LA ERUPCIÓN VOLCÁNICA HA ELIMINADO " + nStr + " BICHITOS"; break;
    case TipoDesastre::TormentaMagnetica:  bajasStr = "LA TORMENTA MAGNÉTICA HA ELIMINADO " + nStr + " BICHITOS"; break;
    case TipoDesastre::PulsoGravitacional: bajasStr = "EL PULSO GRAVITACIONAL HA ELIMINADO " + nStr + " BICHITOS"; break;
    case TipoDesastre::EclipseCosmico:     bajasStr = "EL ECLIPSE CÓSMICO CONGELÓ A " + nStr + " BICHITOS"; break;
    case TipoDesastre::SismoTectonico:     bajasStr = "EL MEGA-TERREMOTO HA ELIMINADO " + nStr + " BICHITOS"; break;
    case TipoDesastre::TsunamiAbisal:      bajasStr = "EL TSUNAMI ABISAL ARRASTRÓ A " + nStr + " BICHITOS"; break;
    case TipoDesastre::TormentaArenaSolar: bajasStr = "LA TORMENTA DE ARENA ELIMINÓ A " + nStr + " BICHITOS"; break;
    case TipoDesastre::LluviaMagma:        bajasStr = "LA LLUVIA DE MAGMA CALCINÓ A " + nStr + " BICHITOS"; break;
    case TipoDesastre::VentiscaCriogenica: bajasStr = "LA VENTISCA CRIOGÉNICA CONGELÓ A " + nStr + " BICHITOS"; break;
    case TipoDesastre::CaidaAnillos:       bajasStr = "LOS FRAGMENTOS DE ANILLOS ELIMINARON " + nStr + " BICHITOS"; break;
    case TipoDesastre::PulsoSupernova:     bajasStr = "EL PULSO DE SUPERNOVA VAPORIZÓ A " + nStr + " BICHITOS"; break;
    case TipoDesastre::MicroSingularidad:  bajasStr = "LA MICRO-SINGULARIDAD ABSORBIÓ A " + nStr + " BICHITOS"; break;
    case TipoDesastre::LluviaCometas:      bajasStr = "LA LLUVIA DE COMETAS IMPACTÓ A " + nStr + " BICHITOS"; break;
    case TipoDesastre::Sobrepoblacion:
    default:                               bajasStr = "ENTROPÍA ELIMINÓ " + nStr + " BICHITOS"; break;
    }

    sf::Text txtBajas(utf8(bajasStr), recursos.fuente(), 18);
    txtBajas.setFillColor(sf::Color(255, 225, 190, alphaTexto));
    txtBajas.setOutlineColor(sf::Color(0, 0, 0, alphaTexto));
    txtBajas.setOutlineThickness(2.0f);
    centrarTexto(txtBajas, cx, cy + 36.0f);
    destino.draw(txtBajas);

    const std::string nivelesStr =
        "Prioridad  N1: " + std::to_string(alertaDesastre.bajasPorNivel[0]) +
        "  |  N2: " + std::to_string(alertaDesastre.bajasPorNivel[1]) +
        "  |  N3: " + std::to_string(alertaDesastre.bajasPorNivel[2]);
    sf::Text txtNiveles(utf8(nivelesStr), recursos.fuente(), 14);
    txtNiveles.setFillColor(sf::Color(190, 200, 220, alphaTexto));
    centrarTexto(txtNiveles, cx, cy + 68.0f);
    destino.draw(txtNiveles);
}

void MotorGrafico::inicializarParticulasClima()
{
    particulasClima.clear();
    const std::string estacion = estaciones.obtener_actual().nombre;
    const bool bajaDensidad = estacion == "Primavera" || estacion == "Otono";
    const int cantidadBase =
        (climaPlanetaActivo && climaActual.efecto != EfectoAtmosferico::EstacionalClasico) ? 42 : 60;
    const int cantidad = bajaDensidad ? std::max(8, cantidadBase / 5) : cantidadBase;
    particulasClima.reserve(static_cast<std::size_t>(cantidad));

    for (int i = 0; i < cantidad; ++i)
    {
        ParticulaClima p;
        p.x = (static_cast<float>(std::rand()) / RAND_MAX) * tamanoMundo.x;
        p.y = (static_cast<float>(std::rand()) / RAND_MAX) * tamanoMundo.y;
        p.vx = 12.0f + (static_cast<float>(std::rand()) / RAND_MAX) * 20.0f;
        p.vy = 26.0f + (static_cast<float>(std::rand()) / RAND_MAX) * 42.0f;
        p.tam = 3.5f + (static_cast<float>(std::rand()) / RAND_MAX) * 4.5f;
        p.rotacion = (static_cast<float>(std::rand()) / RAND_MAX) * 360.0f;
        p.velRot = -70.0f + (static_cast<float>(std::rand()) / RAND_MAX) * 140.0f;
        p.fase = (static_cast<float>(std::rand()) / RAND_MAX) * 6.28318f;
        p.variante = i % 4;
        particulasClima.push_back(p);
    }
}

void MotorGrafico::actualizarEfectosClima(float dt)
{
    if (!climaPlanetaActivo || climaActual.efecto == EfectoAtmosferico::EstacionalClasico)
    {
        for (auto& p : particulasClima)
        {
            p.y += p.vy * dt;
            p.x += (p.vx * 0.45f + std::sin(tiempoVisual * 1.8f + p.fase) * 22.0f) * dt;
            p.rotacion += p.velRot * dt;

            if (p.y > tamanoMundo.y + 12.0f)
            {
                p.y = -12.0f;
                p.x = (static_cast<float>(std::rand()) / RAND_MAX) * tamanoMundo.x;
            }
            if (p.x > tamanoMundo.x - 6.0f) p.x = 6.0f;
            else if (p.x < 6.0f) p.x = tamanoMundo.x - 6.0f;
        }
        return;
    }

    const float cx = tamanoMundo.x * 0.5f;
    const float cy = tamanoMundo.y * 0.5f;

    for (auto& p : particulasClima)
    {
        switch (climaActual.efecto)
        {
        case EfectoAtmosferico::BrasasAscendentes:
            p.y -= (p.vy * 0.95f + 16.0f) * dt;
            p.x += std::sin(tiempoVisual * 2.5f + p.fase) * 24.0f * dt;
            if (p.y < -10.0f)
            {
                p.y = tamanoMundo.y + 10.0f;
                p.x = (static_cast<float>(std::rand()) / RAND_MAX) * tamanoMundo.x;
            }
            break;

        case EfectoAtmosferico::ArenaSolar:
            p.x += (p.vx * 5.2f + 105.0f) * dt;
            p.y += std::sin(tiempoVisual * 2.0f + p.fase) * 14.0f * dt;
            if (p.x > tamanoMundo.x + 14.0f)
            {
                p.x = -14.0f;
                p.y = (static_cast<float>(std::rand()) / RAND_MAX) * tamanoMundo.y;
            }
            break;

        case EfectoAtmosferico::LluviaOceanica:
            p.y += (p.vy * 2.8f + 95.0f) * dt;
            p.x += 18.0f * dt;
            if (p.y > tamanoMundo.y + 12.0f)
            {
                p.y = -12.0f;
                p.x = (static_cast<float>(std::rand()) / RAND_MAX) * tamanoMundo.x;
            }
            break;

        case EfectoAtmosferico::PolvoMineral:
            p.x += (p.vx * 1.4f) * dt;
            p.y += (p.vy * 0.95f) * dt;
            if (p.y > tamanoMundo.y + 10.0f || p.x > tamanoMundo.x + 10.0f)
            {
                p.y = -10.0f;
                p.x = (static_cast<float>(std::rand()) / RAND_MAX) * tamanoMundo.x;
            }
            break;

        case EfectoAtmosferico::EscarchaBoreal:
            p.y += p.vy * 0.42f * dt;
            p.x += std::sin(tiempoVisual * 1.3f + p.fase) * 18.0f * dt;
            if (p.y > tamanoMundo.y + 12.0f)
            {
                p.y = -12.0f;
                p.x = (static_cast<float>(std::rand()) / RAND_MAX) * tamanoMundo.x;
            }
            break;

        case EfectoAtmosferico::GravedadAnillos:
            p.x += std::cos(tiempoVisual * 0.9f + p.fase) * 20.0f * dt;
            p.y += std::sin(tiempoVisual * 1.2f + p.fase) * 16.0f * dt;
            break;

        case EfectoAtmosferico::ChispasAstrofagas:
        {
            const float dx = cx - p.x;
            const float dy = cy - p.y;
            const float dist = std::sqrt(dx * dx + dy * dy);
            if (dist < 26.0f)
            {
                const float ang = (static_cast<float>(std::rand()) / RAND_MAX) * 6.283185f;
                const float r = std::max(tamanoMundo.x, tamanoMundo.y) * 0.52f;
                p.x = cx + std::cos(ang) * r;
                p.y = cy + std::sin(ang) * r;
            }
            else
            {
                // Atracción en espiral suave hacia el núcleo astrofágico
                const float nx = dx / dist;
                const float ny = dy / dist;
                const float tx = -ny;
                const float ty = nx;
                p.x += (nx * 36.0f + tx * 24.0f) * dt;
                p.y += (ny * 36.0f + ty * 24.0f) * dt;
            }
            break;
        }

        default:
            break;
        }

        if (climaActual.efecto != EfectoAtmosferico::ArenaSolar &&
            climaActual.efecto != EfectoAtmosferico::ChispasAstrofagas)
        {
            if (p.x > tamanoMundo.x + 12.0f) p.x = -8.0f;
            else if (p.x < -12.0f) p.x = tamanoMundo.x + 8.0f;
            if (p.y > tamanoMundo.y + 12.0f) p.y = -8.0f;
            else if (p.y < -12.0f) p.y = tamanoMundo.y + 8.0f;
        }
    }
}

void MotorGrafico::dibujarAtmosferaPlaneta(sf::RenderTarget& destino) const
{
    const float w = tamanoMundo.x;
    const float h = tamanoMundo.y;
    const float cx = w * 0.5f;
    const float cy = h * 0.5f;
    const int idxEst = estaciones.obtener_indice_actual();
    const sf::Color ac = climaActual.colorAcento;

    // 1. Tinte atmosférico muy controlado (sin saturar los sprites)
    if (climaActual.tinteAtmosfera.a > 0)
    {
        sf::RectangleShape velo(tamanoMundo);
        velo.setFillColor(climaActual.tinteAtmosfera);
        destino.draw(velo);
    }

    // 2. Viñeta perimetral elegante (borde fino en los 4 lados que enmarca el bioma)
    const float borde = 44.0f;
    const sf::Color cBorde(ac.r, ac.g, ac.b, 34);
    const sf::Color cTrans(ac.r, ac.g, ac.b, 0);

    sf::VertexArray vineta(sf::Quads);
    auto tira = [&](sf::Vector2f p0, sf::Vector2f p1, sf::Vector2f p2, sf::Vector2f p3,
                    sf::Color a, sf::Color b) {
        vineta.append(sf::Vertex(p0, a));
        vineta.append(sf::Vertex(p1, a));
        vineta.append(sf::Vertex(p2, b));
        vineta.append(sf::Vertex(p3, b));
    };
    tira({0, 0}, {w, 0}, {w, borde}, {0, borde}, cBorde, cTrans);
    tira({0, h}, {w, h}, {w, h - borde}, {0, h - borde}, cBorde, cTrans);
    tira({0, 0}, {0, h}, {borde, h}, {borde, 0}, cBorde, cTrans);
    tira({w, 0}, {w, h}, {w - borde, h}, {w - borde, 0}, cBorde, cTrans);
    destino.draw(vineta);

    // 3. Guías geométricas minimalistas en el suelo según el patrón de comida / bioma
    const float pulso = 0.5f + 0.5f * std::sin(tiempoVisual * 2.2f);

    if (climaActual.patronComida == PatronComida::OasisCentral)
    {
        const float r = std::min(w, h) * 0.30f;
        const bool seco = (idxEst == 1); // Verano seco en Astra Tauri
        sf::CircleShape zona(r, 48);
        zona.setOrigin(r, r);
        zona.setPosition(cx, cy);
        zona.setFillColor(seco ? sf::Color(215, 130, 55, 14) : sf::Color(85, 205, 165, 18));
        zona.setOutlineThickness(2.0f);
        zona.setOutlineColor(seco ? sf::Color(240, 155, 75, static_cast<sf::Uint8>(65 + 30 * pulso))
                                  : sf::Color(115, 225, 185, static_cast<sf::Uint8>(75 + 30 * pulso)));
        destino.draw(zona);
    }
    else if (climaActual.patronComida == PatronComida::BordesSeguros)
    {
        const float r = std::min(w, h) * 0.27f;
        sf::CircleShape nucleo(r, 40);
        nucleo.setOrigin(r, r);
        nucleo.setPosition(cx, cy);
        nucleo.setFillColor(sf::Color(195, 52, 24, static_cast<sf::Uint8>(22 + 12 * pulso)));
        nucleo.setOutlineThickness(2.0f);
        nucleo.setOutlineColor(sf::Color(245, 115, 65, static_cast<sf::Uint8>(85 + 35 * pulso)));
        destino.draw(nucleo);

        sf::CircleShape nucleoInt(r * 0.55f, 32);
        nucleoInt.setOrigin(r * 0.55f, r * 0.55f);
        nucleoInt.setPosition(cx, cy);
        nucleoInt.setFillColor(sf::Color::Transparent);
        nucleoInt.setOutlineThickness(1.0f);
        nucleoInt.setOutlineColor(sf::Color(255, 165, 85, 55));
        destino.draw(nucleoInt);
    }
    else if (climaActual.patronComida == PatronComida::Mareas)
    {
        const bool mareaOeste = (idxEst == 0 || idxEst == 1);
        const float xInicio = mareaOeste ? 0.0f : (w * 0.50f);
        sf::RectangleShape zonaMarea(sf::Vector2f(w * 0.50f, h));
        zonaMarea.setPosition(xInicio, 0.0f);
        zonaMarea.setFillColor(sf::Color(65, 195, 225, 18));
        destino.draw(zonaMarea);

        // Línea ondulada fina marcando el frente de marea central
        sf::VertexArray frente(sf::LineStrip);
        for (int y = 0; y <= static_cast<int>(h); y += 16)
        {
            const float ox = std::sin(tiempoVisual * 2.6f + y * 0.025f) * 7.0f;
            frente.append(sf::Vertex(sf::Vector2f(w * 0.50f + ox, static_cast<float>(y)),
                                     sf::Color(125, 230, 250, 95)));
        }
        destino.draw(frente);
    }
    else if (climaActual.patronComida == PatronComida::AnilloOrbital)
    {
        const float r1 = std::min(w, h) * 0.23f;
        const float r2 = std::min(w, h) * 0.40f;
        for (float rad : {r1, r2})
        {
            sf::CircleShape aro(rad, 56);
            aro.setOrigin(rad, rad);
            aro.setPosition(cx, cy);
            aro.setFillColor(sf::Color::Transparent);
            aro.setOutlineThickness(1.5f);
            aro.setOutlineColor(sf::Color(195, 160, 245, static_cast<sf::Uint8>(65 + 25 * pulso)));
            destino.draw(aro);
        }
    }
    else if (climaActual.efecto == EfectoAtmosferico::EscarchaBoreal)
    {
        // Banda fina de aurora boreal ondulando solo en el borde superior
        const float pasoX = 20.0f;
        sf::VertexArray aurora(sf::Quads);
        for (float x = 0.0f; x < w; x += pasoX)
        {
            const float alto = 22.0f + 14.0f * std::sin(tiempoVisual * 1.4f + x * 0.014f);
            const sf::Color cTop(105, 235, 220, 48);
            const sf::Color cBot(120, 195, 255, 0);
            aurora.append(sf::Vertex(sf::Vector2f(x, 0.0f), cTop));
            aurora.append(sf::Vertex(sf::Vector2f(x + pasoX, 0.0f), cTop));
            aurora.append(sf::Vertex(sf::Vector2f(x + pasoX, alto), cBot));
            aurora.append(sf::Vertex(sf::Vector2f(x, alto), cBot));
        }
        destino.draw(aurora);
    }
    else if (climaActual.efecto == EfectoAtmosferico::ChispasAstrofagas)
    {
        // Retícula radial discreta del campo astrofágico
        const float r = 115.0f + 14.0f * pulso;
        sf::CircleShape anillo(r, 40);
        anillo.setOrigin(r, r);
        anillo.setPosition(cx, cy);
        anillo.setFillColor(sf::Color::Transparent);
        anillo.setOutlineThickness(1.5f);
        anillo.setOutlineColor(sf::Color(238, 198, 108, 60));
        destino.draw(anillo);
    }
}

void MotorGrafico::dibujarParticulasPlaneta(sf::RenderTarget& destino, const std::string&) const
{
    auto snap = [](float v, float paso) { return std::floor(v / paso) * paso; };
    auto agregarQuad = [](sf::VertexArray& va, float x, float y, float w, float h, sf::Color c) {
        va.append(sf::Vertex(sf::Vector2f(x, y), c));
        va.append(sf::Vertex(sf::Vector2f(x + w, y), c));
        va.append(sf::Vertex(sf::Vector2f(x + w, y + h), c));
        va.append(sf::Vertex(sf::Vector2f(x, y + h), c));
    };

    sf::VertexArray quads(sf::Quads);
    const sf::Color base = climaActual.colorParticula;

    for (const auto& p : particulasClima)
    {
        const float px = 3.0f;
        const float sx = snap(p.x, px);
        const float sy = snap(p.y, px);
        const float brillo = 0.55f + 0.45f * std::sin(tiempoVisual * 3.2f + p.fase);
        const sf::Uint8 alpha = static_cast<sf::Uint8>(base.a * brillo);

        switch (climaActual.efecto)
        {
        case EfectoAtmosferico::BrasasAscendentes:
            agregarQuad(quads, sx, sy, px, px, sf::Color(255, 198, 95, alpha));
            if (p.variante == 0)
                agregarQuad(quads, sx, sy + px, px, px, sf::Color(230, 92, 48, static_cast<sf::Uint8>(alpha * 0.7f)));
            break;

        case EfectoAtmosferico::ArenaSolar:
            agregarQuad(quads, sx, sy, px * (p.variante == 0 ? 5.0f : 3.0f), px,
                        sf::Color(base.r, base.g, base.b, static_cast<sf::Uint8>(alpha * 0.75f)));
            break;

        case EfectoAtmosferico::LluviaOceanica:
            agregarQuad(quads, sx, sy, px, px * 3.5f,
                        sf::Color(base.r, base.g, base.b, static_cast<sf::Uint8>(alpha * 0.75f)));
            break;

        case EfectoAtmosferico::PolvoMineral:
            agregarQuad(quads, sx, sy, px, px, sf::Color(base.r, base.g, base.b, alpha));
            if (p.variante == 0 && brillo > 0.85f)
                agregarQuad(quads, sx + px, sy, px, px, sf::Color(255, 240, 195, alpha));
            break;

        case EfectoAtmosferico::EscarchaBoreal:
            agregarQuad(quads, sx, sy, px, px, sf::Color(235, 250, 255, alpha));
            if (p.variante == 0)
            {
                const sf::Color cExt(145, 215, 245, static_cast<sf::Uint8>(alpha * 0.7f));
                agregarQuad(quads, sx - px, sy, px, px, cExt);
                agregarQuad(quads, sx + px, sy, px, px, cExt);
                agregarQuad(quads, sx, sy - px, px, px, cExt);
                agregarQuad(quads, sx, sy + px, px, px, cExt);
            }
            break;

        case EfectoAtmosferico::GravedadAnillos:
            agregarQuad(quads, sx, sy, px * 1.4f, px * 1.4f, sf::Color(base.r, base.g, base.b, alpha));
            if (p.variante == 0)
                agregarQuad(quads, sx + px, sy - px, px, px, sf::Color(150, 235, 245, static_cast<sf::Uint8>(alpha * 0.8f)));
            break;

        case EfectoAtmosferico::ChispasAstrofagas:
            agregarQuad(quads, sx, sy, px, px,
                        (p.variante % 2 == 0) ? sf::Color(245, 208, 115, alpha)
                                              : sf::Color(198, 138, 242, alpha));
            break;

        default:
            break;
        }
    }

    destino.draw(quads);
}

void MotorGrafico::dibujarHudClima(sf::RenderTarget& destino, GestorRecursos& recursos) const
{
    const int idxEst = estaciones.obtener_indice_actual();
    const Estacion est = estaciones.obtener_actual_const();
    const sf::Color ac = climaActual.colorAcento;

    const float ancho = 248.0f;
    const float alto = 56.0f;
    const float x = tamanoMundo.x - ancho - 14.0f;
    const float y = 12.0f;

    sf::RectangleShape caja(sf::Vector2f(ancho, alto));
    caja.setPosition(x, y);
    caja.setFillColor(sf::Color(10, 17, 32, 208));
    caja.setOutlineThickness(1.5f);
    caja.setOutlineColor(sf::Color(ac.r, ac.g, ac.b, 175));
    destino.draw(caja);

    // Barra de acento vertical izquierda
    sf::RectangleShape barraLat(sf::Vector2f(4.0f, alto));
    barraLat.setPosition(x, y);
    barraLat.setFillColor(ac);
    destino.draw(barraLat);

    // Línea 1: Estación + etiqueta del planeta
    const std::string estMayus = (est.nombre == "Otono") ? "Otoño" : est.nombre;
    sf::Text txtEst(utf8(estMayus + " · " + climaActual.etiquetaEstacion[static_cast<std::size_t>(idxEst)]),
                    recursos.fuente(), 11);
    txtEst.setFillColor(sf::Color(238, 246, 255));
    txtEst.setPosition(x + 12.0f, y + 7.0f);
    destino.draw(txtEst);

    // Línea 2: Multiplicadores activos en vivo
    const float mCom = climaActual.multComida[static_cast<std::size_t>(idxEst)];
    const float mDes = climaActual.multDesgaste[static_cast<std::size_t>(idxEst)];
    const bool p1 = climaActual.permiteDorada[static_cast<std::size_t>(idxEst)];

    sf::Text txtCom(utf8("Comida " + fmtMult(mCom)), recursos.fuente(), 10);
    txtCom.setFillColor(mCom >= 1.0f ? sf::Color(125, 235, 180) : sf::Color(240, 185, 115));
    txtCom.setPosition(x + 12.0f, y + 27.0f);
    destino.draw(txtCom);

    sf::Text txtDes(utf8("Desg " + fmtMult(mDes)), recursos.fuente(), 10);
    txtDes.setFillColor(mDes <= 1.0f ? sf::Color(135, 215, 245) : sf::Color(245, 145, 130));
    txtDes.setPosition(x + 102.0f, y + 27.0f);
    destino.draw(txtDes);

    sf::Text txtP1(utf8(p1 ? "P1: ON" : "P1: OFF"), recursos.fuente(), 10);
    txtP1.setFillColor(p1 ? sf::Color(255, 222, 105) : sf::Color(150, 162, 182));
    txtP1.setPosition(x + 188.0f, y + 27.0f);
    destino.draw(txtP1);

    // Barra de progreso inferior del ciclo de ColaCircular
    const float progreso = std::clamp(temporizadorEstacion / std::max(0.1f, tiempoCambioEstacion), 0.0f, 1.0f);
    sf::RectangleShape fondoProg(sf::Vector2f(ancho - 4.0f, 3.0f));
    fondoProg.setPosition(x + 4.0f, y + alto - 3.0f);
    fondoProg.setFillColor(sf::Color(28, 40, 62, 220));
    destino.draw(fondoProg);

    sf::RectangleShape barraProg(sf::Vector2f((ancho - 4.0f) * progreso, 3.0f));
    barraProg.setPosition(x + 4.0f, y + alto - 3.0f);
    barraProg.setFillColor(ac);
    destino.draw(barraProg);
}

void MotorGrafico::dibujarBannerEntradaPlaneta(sf::RenderTarget& destino, GestorRecursos& recursos) const
{
    if (tiempoBannerEntrada <= 0.0f)
        return;

    const float trans = duracionBannerEntrada - tiempoBannerEntrada;
    float alpha = 1.0f;
    if (trans < 0.35f)
        alpha = trans / 0.35f;
    else if (tiempoBannerEntrada < 0.8f)
        alpha = tiempoBannerEntrada / 0.8f;
    alpha = std::clamp(alpha, 0.0f, 1.0f);

    const sf::Color ac = climaActual.colorAcento;
    const float cx = tamanoMundo.x * 0.5f;
    const float y = 92.0f;
    const float w = 440.0f;
    const float h = 64.0f;

    sf::RectangleShape banner(sf::Vector2f(w, h));
    banner.setOrigin(w * 0.5f, h * 0.5f);
    banner.setPosition(cx, y);
    banner.setFillColor(sf::Color(10, 18, 34, static_cast<sf::Uint8>(218.0f * alpha)));
    banner.setOutlineThickness(2.0f);
    banner.setOutlineColor(sf::Color(ac.r, ac.g, ac.b, static_cast<sf::Uint8>(225.0f * alpha)));
    destino.draw(banner);

    sf::RectangleShape lineaTop(sf::Vector2f(w, 3.0f));
    lineaTop.setOrigin(w * 0.5f, 0.0f);
    lineaTop.setPosition(cx, y - h * 0.5f);
    lineaTop.setFillColor(sf::Color(ac.r, ac.g, ac.b, static_cast<sf::Uint8>(245.0f * alpha)));
    destino.draw(lineaTop);

    auto centrar = [](sf::Text& t, float tx, float ty) {
        const sf::FloatRect b = t.getLocalBounds();
        t.setOrigin(std::round(b.left + b.width * 0.5f), std::round(b.top + b.height * 0.5f));
        t.setPosition(std::round(tx), std::round(ty));
    };

    const std::string encabezado = (nombrePlanetaActual.empty() ? "" : (nombrePlanetaActual + " · ")) +
                                   climaActual.nombreBioma;
    sf::Text t1(utf8(encabezado), recursos.fuente(), 15);
    t1.setFillColor(sf::Color(ac.r, ac.g, ac.b, static_cast<sf::Uint8>(255.0f * alpha)));
    centrar(t1, cx, y - 12.0f);
    destino.draw(t1);

    const std::string detalle = nombrePatronComida(climaActual.patronComida) +
                                " · Comida " + fmtMult(climaActual.promedioComida()) +
                                " · Desgaste " + fmtMult(climaActual.promedioDesgaste());
    sf::Text t2(utf8(detalle), recursos.fuente(), 11);
    t2.setFillColor(sf::Color(220, 234, 248, static_cast<sf::Uint8>(235.0f * alpha)));
    centrar(t2, cx, y + 12.0f);
    destino.draw(t2);
}

void MotorGrafico::dibujarEfectosEstacion(sf::RenderTarget& destino, const std::string& estacion) const
{
    auto agregarQuadPixel = [](sf::VertexArray& va, float x, float y, float tam, sf::Color c)
    {
        va.append(sf::Vertex(sf::Vector2f(x, y), c));
        va.append(sf::Vertex(sf::Vector2f(x + tam, y), c));
        va.append(sf::Vertex(sf::Vector2f(x + tam, y + tam), c));
        va.append(sf::Vertex(sf::Vector2f(x, y + tam), c));
    };

    auto snap = [](float v, float paso) -> float
    {
        return std::floor(v / paso) * paso;
    };

    auto dibujarMatriz = [&](sf::VertexArray& va, float cx, float cy, float px,
                             const char* const* filas, int nFilas, int nCols,
                             sf::Color c1, sf::Color c2, sf::Color c3)
    {
        const float origenX = snap(cx - (nCols * px) * 0.5f, px);
        const float origenY = snap(cy - (nFilas * px) * 0.5f, px);
        for (int r = 0; r < nFilas; ++r)
        {
            for (int col = 0; col < nCols; ++col)
            {
                const char ch = filas[r][col];
                if (ch == '.' || ch == ' ')
                    continue;
                sf::Color color = c1;
                if (ch == '2') color = c2;
                else if (ch == '3') color = c3;
                agregarQuadPixel(va, origenX + col * px, origenY + r * px, px, color);
            }
        }
    };

    sf::VertexArray quads(sf::Quads);

    if (estacion == "invierno")
    {
        static const char* const COPO_GRANDE[5] = {"..2..", ".212.", "21312", ".212.", "..2.."};
        static const char* const COPO_MEDIO[3]  = {".2.", "212", ".2."};
        static const char* const COPO_CHICO[2]  = {"11", "11"};

        for (const auto& p : particulasClima)
        {
            const float px = (p.variante == 0) ? 4.0f : 3.0f;
            const sf::Color blanco(245, 252, 255, 230);
            const sf::Color celeste(175, 225, 255, 215);
            const sf::Color brillo(255, 255, 255, 255);

            if (p.variante == 0)
                dibujarMatriz(quads, p.x, p.y, px, COPO_GRANDE, 5, 5, blanco, celeste, brillo);
            else if (p.variante == 1 || p.variante == 2)
                dibujarMatriz(quads, p.x, p.y, px, COPO_MEDIO, 3, 3, blanco, celeste, brillo);
            else
                dibujarMatriz(quads, p.x, p.y, px, COPO_CHICO, 2, 2, blanco, celeste, brillo);
        }
        destino.draw(quads);
        return;
    }

    if (estacion == "otono")
    {
        static const char* const HOJA_IZQ[5] = {"...3.", "..21.", ".211.", ".112.", "..2.."};
        static const char* const HOJA_DER[5] = {".3...", ".12..", ".112.", ".211.", "..2.."};

        const sf::Color principales[4] = {
            sf::Color(238, 128, 36, 230), sf::Color(214, 72, 38, 230),
            sf::Color(242, 188, 46, 230), sf::Color(196, 98, 38, 225)
        };
        const sf::Color sombras[4] = {
            sf::Color(186, 84, 22, 230), sf::Color(156, 42, 24, 230),
            sf::Color(194, 134, 26, 230), sf::Color(140, 62, 24, 225)
        };
        const sf::Color tallo(92, 52, 28, 235);

        for (const auto& p : particulasClima)
        {
            const float px = (p.variante % 2 == 0) ? 4.0f : 3.0f;
            const bool frameDer = std::sin(tiempoVisual * 2.6f + p.fase) >= 0.0f;
            dibujarMatriz(quads, p.x, p.y, px, frameDer ? HOJA_DER : HOJA_IZQ, 5, 5,
                          principales[p.variante], sombras[p.variante], tallo);
        }
        destino.draw(quads);
        return;
    }

    if (estacion == "primavera")
    {
        static const char* const PETALO_A[4] = {".11.", "1121", ".21.", "...."};
        static const char* const PETALO_B[4] = {"..1.", ".112", "121.", ".1.."};

        const sf::Color principales[4] = {
            sf::Color(255, 175, 208, 225), sf::Color(255, 212, 228, 220),
            sf::Color(255, 244, 250, 215), sf::Color(232, 172, 248, 215)
        };
        const sf::Color sombras[4] = {
            sf::Color(232, 122, 168, 225), sf::Color(240, 162, 192, 220),
            sf::Color(235, 208, 224, 215), sf::Color(196, 128, 222, 215)
        };

        for (const auto& p : particulasClima)
        {
            const float px = (p.variante == 0) ? 4.0f : 3.0f;
            const bool frameB = std::sin(tiempoVisual * 2.8f + p.fase) >= 0.0f;
            dibujarMatriz(quads, p.x, p.y, px, frameB ? PETALO_B : PETALO_A, 4, 4,
                          principales[p.variante], sombras[p.variante], sombras[p.variante]);
        }
        destino.draw(quads);
        return;
    }

    if (estacion == "verano")
    {
        static const char* const SOL_A[15] = {
            ".......2.......", ".......2.......", "..2...222...2..", "...2.11111.2...",
            "....1133311....", "...113333311...", "..21333333312..", "222133333331222",
            "..21333333312..", "...113333311...", "....1133311....", "...2.11111.2...",
            "..2...222...2..", ".......2.......", ".......2......."
        };
        static const char* const SOL_B[15] = {
            "...............", ".2.....2.....2.", "..2...222...2..", "...2.11111.2...",
            "....1133311....", "...113333311...", "..21333333312..", ".2213333333122.",
            "..21333333312..", "...113333311...", "....1133311....", "...2.11111.2...",
            "..2...222...2..", ".2.....2.....2.", "..............."
        };

        const float solX = tamanoMundo.x - 84.0f;
        const float solY = climaPlanetaActivo ? 124.0f : 80.0f;
        const bool frameSolB = (static_cast<int>(tiempoVisual * 2.2f) % 2) == 1;

        static const char* const HALO_SOL[9] = {
            "..11111..", ".1111111.", "111111111", "111111111", "111111111",
            "111111111", "111111111", ".1111111.", "..11111.."
        };
        const sf::Uint8 alphaHalo = frameSolB ? 36 : 24;
        dibujarMatriz(quads, solX, solY, 8.0f, HALO_SOL, 9, 9,
                      sf::Color(255, 220, 80, alphaHalo),
                      sf::Color(255, 220, 80, alphaHalo),
                      sf::Color(255, 220, 80, alphaHalo));

        dibujarMatriz(quads, solX, solY, 6.0f, frameSolB ? SOL_B : SOL_A, 15, 15,
                      sf::Color(255, 208, 60, 235),
                      sf::Color(255, 178, 45, 210),
                      sf::Color(255, 245, 145, 245));

        static const char* const MOTA_CRUZ[3] = {".2.", "212", ".2."};
        for (int i = 0; i < static_cast<int>(particulasClima.size()); i += 2)
        {
            const auto& p = particulasClima[static_cast<std::size_t>(i)];
            const float brillo = 0.5f + 0.5f * std::sin(tiempoVisual * 3.0f + p.fase);
            const sf::Uint8 aCentro = static_cast<sf::Uint8>(165.0f * brillo);
            const sf::Uint8 aBorde = static_cast<sf::Uint8>(85.0f * brillo);
            const float my = tamanoMundo.y - p.y;

            if (brillo > 0.72f)
            {
                dibujarMatriz(quads, p.x, my, 4.0f, MOTA_CRUZ, 3, 3,
                              sf::Color(255, 248, 175, aCentro),
                              sf::Color(255, 225, 95, aBorde),
                              sf::Color(255, 255, 210, aCentro));
            }
            else
            {
                agregarQuadPixel(quads, snap(p.x, 4.0f), snap(my, 4.0f), 4.0f,
                                 sf::Color(255, 238, 130, aCentro));
            }
        }
        destino.draw(quads);
    }
}

void MotorGrafico::dibujarAnimacionDesastre(sf::RenderTarget& destino) const
{
    if (tiempoAlertaDesastre <= 0.0f || alertaDesastre.tipo == TipoDesastre::Ninguno)
        return;

    const float t = duracionAlertaDesastre - tiempoAlertaDesastre;
    const float fade = (tiempoAlertaDesastre < 1.0f) ? std::max(0.0f, tiempoAlertaDesastre) : 1.0f;

    auto snap = [](float v, float paso) -> float { return std::floor(v / paso) * paso; };

    auto agregarQuad = [&](sf::VertexArray& va, float x, float y, float w, float h, sf::Color c)
    {
        if (x + w <= 0.0f || x >= tamanoMundo.x || y + h <= 0.0f || y >= tamanoMundo.y)
            return;
        const float x0 = std::max(0.0f, x);
        const float y0 = std::max(0.0f, y);
        const float x1 = std::min(tamanoMundo.x, x + w);
        const float y1 = std::min(tamanoMundo.y, y + h);
        va.append(sf::Vertex(sf::Vector2f(x0, y0), c));
        va.append(sf::Vertex(sf::Vector2f(x1, y0), c));
        va.append(sf::Vertex(sf::Vector2f(x1, y1), c));
        va.append(sf::Vertex(sf::Vector2f(x0, y1), c));
    };

    auto dibujarMatriz = [&](sf::VertexArray& va, float cx, float cy, float px,
                             const char* const* filas, int nFilas, int nCols,
                             const sf::Color* paleta)
    {
        const float origenX = snap(cx - (nCols * px) * 0.5f, px);
        const float origenY = snap(cy - (nFilas * px) * 0.5f, px);
        for (int r = 0; r < nFilas; ++r)
        {
            for (int col = 0; col < nCols; ++col)
            {
                const char ch = filas[r][col];
                if (ch < '1' || ch > '6') continue;
                agregarQuad(va, origenX + col * px, origenY + r * px, px, px, paleta[ch - '1']);
            }
        }
    };

    auto dibujarAnilloPixel = [&](sf::VertexArray& va, float cx, float cy, float radio,
                                  float px, sf::Color cBorde, sf::Color cBrillo)
    {
        const int rCeldas = static_cast<int>(radio / px);
        if (rCeldas <= 0) return;
        const float baseX = snap(cx, px);
        const float baseY = snap(cy, px);
        const int pasos = std::max(16, rCeldas * 6);
        for (int i = 0; i < pasos; ++i)
        {
            const float ang = (6.283185f * static_cast<float>(i)) / static_cast<float>(pasos);
            const float rx = baseX + std::round(std::cos(ang) * rCeldas) * px;
            const float ry = baseY + std::round(std::sin(ang) * rCeldas) * px;
            agregarQuad(va, rx, ry, px, px, (i % 3 == 0) ? cBrillo : cBorde);
        }
    };

    sf::VertexArray quads(sf::Quads);

    if (alertaDesastre.tipo == TipoDesastre::LluviaAcida)
    {
        agregarQuad(quads, 0.0f, 0.0f, tamanoMundo.x, tamanoMundo.y,
                    sf::Color(16, 52, 22, static_cast<sf::Uint8>(105.0f * fade)));

        const bool rayo1 = (t > 0.15f && t < 0.30f);
        const bool rayo2 = (t > 1.35f && t < 1.50f);
        if (rayo1 || rayo2)
        {
            agregarQuad(quads, 0.0f, 0.0f, tamanoMundo.x, tamanoMundo.y, sf::Color(185, 255, 130, 95));
            const float rxBase = rayo1 ? 260.0f : 740.0f;
            const float pxRayo = 8.0f;
            float rx = snap(rxBase, pxRayo);
            for (int seg = 0; seg < 45; ++seg)
            {
                const float ry = static_cast<float>(seg) * pxRayo * 1.5f;
                if (seg % 6 == 2 || seg % 6 == 3) rx += pxRayo;
                else if (seg % 6 == 5) rx -= pxRayo * 2.0f;
                agregarQuad(quads, rx - pxRayo, ry, pxRayo * 3.0f, pxRayo * 1.5f, sf::Color(110, 245, 75, 165));
                agregarQuad(quads, rx, ry, pxRayo, pxRayo * 1.5f, sf::Color(235, 255, 185, 245));
            }
        }

        const float px = 4.0f;
        const sf::Color cAcido(110, 245, 65, static_cast<sf::Uint8>(225.0f * fade));
        const sf::Color cLima(215, 255, 115, static_cast<sf::Uint8>(240.0f * fade));

        for (int i = 0; i < 130; ++i)
        {
            const float seedX = static_cast<float>((i * 73) % static_cast<int>(tamanoMundo.x));
            const float seedY = static_cast<float>((i * 137) % static_cast<int>(tamanoMundo.y));
            const float gx = snap(std::fmod(seedX + t * 210.0f, tamanoMundo.x), px);
            const float gy = snap(std::fmod(seedY + t * 700.0f, tamanoMundo.y), px);

            agregarQuad(quads, gx, gy, px, px * 2.0f, cAcido);
            agregarQuad(quads, gx + px, gy + px * 2.0f, px, px * 2.0f, cAcido);
            agregarQuad(quads, gx + px * 2.0f, gy + px * 4.0f, px, px * 2.0f, cLima);
        }

        for (int i = 0; i < 18; ++i)
        {
            const float bx = snap(static_cast<float>((i * 157 + 40) % static_cast<int>(tamanoMundo.x - 40)), 4.0f);
            const float by = snap(static_cast<float>((i * 211 + 80) % static_cast<int>(tamanoMundo.y - 40)), 4.0f);
            const float pulso = std::fmod(t * 2.4f + static_cast<float>(i) * 0.37f, 1.0f);
            const sf::Uint8 aB = static_cast<sf::Uint8>((1.0f - pulso) * 210.0f * fade);
            if (pulso < 0.5f)
                agregarQuad(quads, bx, by, 8.0f, 8.0f, sf::Color(150, 255, 85, aB));
            else
            {
                agregarQuad(quads, bx - 4.0f, by, 4.0f, 4.0f, sf::Color(185, 255, 110, aB));
                agregarQuad(quads, bx + 8.0f, by, 4.0f, 4.0f, sf::Color(185, 255, 110, aB));
                agregarQuad(quads, bx + 2.0f, by - 4.0f, 4.0f, 4.0f, sf::Color(225, 255, 150, aB));
            }
        }
        destino.draw(quads);
        return;
    }

    if (alertaDesastre.tipo == TipoDesastre::TormentaSolar)
    {
        const float cx = tamanoMundo.x / 2.0f;
        const float cy = tamanoMundo.y / 2.0f;

        if (t < 1.35f)
        {
            const float intensidad = 1.0f - (t / 1.35f);
            const float curva = intensidad * intensidad;
            agregarQuad(quads, 0.0f, 0.0f, tamanoMundo.x, tamanoMundo.y,
                        sf::Color(255, 250, 225, static_cast<sf::Uint8>(255.0f * curva)));
        }

        const float colPx = 16.0f;
        const int cols = static_cast<int>(std::ceil(tamanoMundo.x / colPx));
        for (int i = 0; i < cols; ++i)
        {
            const float x = static_cast<float>(i) * colPx;
            const float altura = snap(64.0f + std::sin(t * 7.0f + static_cast<float>(i) * 0.55f) * 44.0f +
                                      std::cos(t * 4.0f + static_cast<float>(i) * 0.9f) * 24.0f, 8.0f);
            agregarQuad(quads, x, 0.0f, colPx, altura,
                        sf::Color(255, 155, 30, static_cast<sf::Uint8>(115.0f * fade)));
            agregarQuad(quads, x, 0.0f, colPx, std::max(8.0f, altura * 0.5f),
                        sf::Color(255, 235, 110, static_cast<sf::Uint8>(145.0f * fade)));
        }

        if (t > 0.2f)
        {
            static const char* const ESTRELLA_A[11] = {
                ".....4.....", ".....3.....", "..3..2..3..", "...21112...", "..2134312..",
                "43214441234", "..2134312..", "...21112...", "..3..2..3..", ".....3.....", ".....4....."
            };
            static const char* const ESTRELLA_B[11] = {
                ".....3.....", ".4...2...4.", "..3.222.3..", "...21312...", "..2134312..",
                ".321444123.", "..2134312..", "...21312...", "..3.222.3..", ".4...2...4.", ".....3....."
            };
            const sf::Uint8 aS = static_cast<sf::Uint8>(240.0f * fade);
            const sf::Color palSolar[4] = {
                sf::Color(255, 145, 35, aS), sf::Color(255, 205, 55, aS),
                sf::Color(255, 242, 130, aS), sf::Color(255, 255, 240, aS)
            };
            const bool frameB = (static_cast<int>(t * 6.0f) % 2) == 1;
            dibujarMatriz(quads, cx, 146.0f, 8.0f, frameB ? ESTRELLA_B : ESTRELLA_A, 11, 11, palSolar);
        }

        const float radioOnda = 32.0f + t * 420.0f;
        if (radioOnda < 860.0f)
        {
            const float alphaOnda = std::max(0.0f, 1.0f - (radioOnda / 860.0f));
            const sf::Uint8 aO = static_cast<sf::Uint8>(235.0f * alphaOnda);
            dibujarAnilloPixel(quads, cx, cy, radioOnda, 8.0f,
                               sf::Color(255, 225, 95, aO), sf::Color(255, 255, 235, aO));
            if (radioOnda > 56.0f)
            {
                dibujarAnilloPixel(quads, cx, cy, radioOnda - 28.0f, 8.0f,
                                   sf::Color(115, 235, 255, static_cast<sf::Uint8>(aO * 0.75f)),
                                   sf::Color(225, 250, 255, static_cast<sf::Uint8>(aO * 0.75f)));
            }
        }
        destino.draw(quads);
        return;
    }

    if (alertaDesastre.tipo == TipoDesastre::Meteoritos)
    {
        static const char* const METEORO[6] = {".33...", "3223..", "32112.", ".21112", "..2112", "...22."};
        const sf::Color palMeteoro[3] = {
            sf::Color(90, 58, 48, 245), sf::Color(255, 115, 30, 245), sf::Color(255, 232, 95, 245)
        };

        for (int i = 0; i < 8; ++i)
        {
            const float inicio = static_cast<float>(i) * 0.28f;
            const float localT = t - inicio;
            if (localT < 0.0f || localT > 1.8f) continue;

            const float destinoX = 140.0f + static_cast<float>((i * 193) % 740);
            const float destinoY = 140.0f + static_cast<float>((i * 131) % 460);

            if (localT < 0.75f)
            {
                const float f = localT / 0.75f;
                const float mx = (destinoX - 280.0f) + 280.0f * f;
                const float my = (destinoY - 320.0f) + 320.0f * f;

                for (int s = 1; s <= 7; ++s)
                {
                    const float ex = snap(mx - static_cast<float>(s) * 10.0f, 4.0f);
                    const float ey = snap(my - static_cast<float>(s) * 11.5f, 4.0f);
                    const sf::Uint8 aEst = static_cast<sf::Uint8>(std::max(0, 225 - s * 28));
                    const float tamB = (s <= 3) ? 8.0f : 4.0f;
                    const sf::Color cEst = (s % 2 == 0) ? sf::Color(255, 220, 80, aEst)
                                                        : sf::Color(255, 105, 25, aEst);
                    agregarQuad(quads, ex, ey, tamB, tamB, cEst);
                }

                dibujarMatriz(quads, mx, my, 4.0f, METEORO, 6, 6, palMeteoro);
            }
            else
            {
                const float impF = (localT - 0.75f) / 1.05f;
                const float rImp = 12.0f + impF * 66.0f;
                const sf::Uint8 aImp = static_cast<sf::Uint8>(235.0f * (1.0f - impF) * fade);

                dibujarAnilloPixel(quads, destinoX, destinoY, rImp, 6.0f,
                                   sf::Color(255, 120, 30, aImp), sf::Color(255, 225, 95, aImp));

                for (int c = 0; c < 6; ++c)
                {
                    const float ang = static_cast<float>(c) * 1.0472f + static_cast<float>(i);
                    const float cx = snap(destinoX + std::cos(ang) * (rImp * 0.75f), 4.0f);
                    const float cy = snap(destinoY + std::sin(ang) * (rImp * 0.75f), 4.0f);
                    agregarQuad(quads, cx, cy, 4.0f, 4.0f, sf::Color(255, 240, 140, aImp));
                }
            }
        }
        destino.draw(quads);
        return;
    }

    if (alertaDesastre.tipo == TipoDesastre::Sobrepoblacion)
    {
        agregarQuad(quads, 0.0f, 0.0f, tamanoMundo.x, tamanoMundo.y,
                    sf::Color(40, 8, 18, static_cast<sf::Uint8>(115.0f * fade)));

        static const char* const PARCA_A[16] = {
            ".....22222......", "....2111112..555", "...2111111125555", "...21311131254..",
            "...211111112.4..", "....2111112..4..", "...211111112.4..", "..211111111124..",
            "..21111111114...", ".211111111114...", ".211111111142...", ".211111111142...",
            "21111111114112..", "21111111114112..", "22112112114222..", "..22.22.224....."
        };
        static const char* const PARCA_B[16] = {
            ".....22222......", "....2111112.....", "...211111112....", "...2131113125555",
            "...211111112555.", "....2111112..4..", "...211111112.4..", "..211111111124..",
            "..21111111114...", ".211111111114...", ".211111111142...", ".211111111142...",
            "21111111114112..", "21111111114112..", "22112112114222..", "..22.22.224....."
        };

        const sf::Uint8 a = static_cast<sf::Uint8>(248.0f * fade);
        const sf::Color palParca[5] = {
            sf::Color(16, 14, 24, a), sf::Color(165, 35, 58, a), sf::Color(255, 45, 55, a),
            sf::Color(125, 88, 62, a), sf::Color(225, 238, 250, a)
        };

        const float px = tamanoMundo.x / 2.0f;
        const float py = 148.0f + snap(std::sin(t * 3.5f) * 8.0f, 4.0f);
        const bool frameB = (static_cast<int>(t * 4.5f) % 2) == 1;
        dibujarMatriz(quads, px, py, 8.0f, frameB ? PARCA_B : PARCA_A, 16, 16, palParca);
        destino.draw(quads);
        return;
    }

    // Helper local: dibuja un anillo 100% pixelado (sin círculos suaves)
    auto dibujarAnilloOndaPixel = [&](float cx, float cy, float radio, float px, sf::Color color) {
        const int pasos = std::max(16, static_cast<int>(radio * 0.45f));
        for (int s = 0; s < pasos; ++s)
        {
            const float ang = (static_cast<float>(s) / static_cast<float>(pasos)) * 6.283185f;
            const float x = snap(cx + std::cos(ang) * radio, px);
            const float y = snap(cy + std::sin(ang) * radio, px);
            agregarQuad(quads, x, y, px, px, color);
        }
    };

    if (alertaDesastre.tipo == TipoDesastre::EclipseCosmico)
    {
        agregarQuad(quads, 0.0f, 0.0f, tamanoMundo.x, tamanoMundo.y,
                    sf::Color(10, 6, 26, static_cast<sf::Uint8>(165.0f * fade)));

        // Estrellas pixel art apareciendo durante el eclipse
        for (int i = 0; i < 36; ++i)
        {
            const float sx = snap(static_cast<float>((i * 131 + 24) % static_cast<int>(tamanoMundo.x - 16)), 4.0f);
            const float sy = snap(static_cast<float>((i * 89 + 20) % static_cast<int>(tamanoMundo.y - 16)), 4.0f);
            const sf::Uint8 aE = static_cast<sf::Uint8>((130.0f + 90.0f * std::sin(t * 4.0f + i)) * fade);
            agregarQuad(quads, sx, sy, 4.0f, 4.0f, sf::Color(220, 235, 255, aE));
        }

        // Sol eclipsado 100% pixel art con corona dorada pulsante
        static const char* const ECLIPSE_A[15] = {
            ".......4.......",
            "....3..3..3....",
            "...3.22222.3...",
            "..32233333223..",
            ".3231111111323.",
            "..23111111132..",
            "..23111111132..",
            "432311111113234",
            "..23111111132..",
            "..23111111132..",
            ".3231111111323.",
            "..32233333223..",
            "...3.22222.3...",
            "....3..3..3....",
            ".......4......."
        };
        static const char* const ECLIPSE_B[15] = {
            ".......3.......",
            "..4.2..2..2.4..",
            "...232222232...",
            "..23233333232..",
            ".2331111111332.",
            "..23111111132..",
            "..23111111132..",
            "322311111113223",
            "..23111111132..",
            "..23111111132..",
            ".2331111111332.",
            "..23233333232..",
            "...232222232...",
            "..4.2..2..2.4..",
            ".......3......."
        };
        const sf::Uint8 a = static_cast<sf::Uint8>(248.0f * fade);
        const sf::Color palEclipse[4] = {
            sf::Color(8, 6, 18, a),        // 1 disco lunar oscuro
            sf::Color(245, 145, 45, a),    // 2 corona naranja
            sf::Color(255, 215, 95, a),    // 3 corona dorada
            sf::Color(255, 250, 200, a)    // 4 destello estelar
        };
        const bool frameB = (static_cast<int>(t * 5.0f) % 2) == 1;
        dibujarMatriz(quads, tamanoMundo.x / 2.0f, 150.0f, 8.0f, frameB ? ECLIPSE_B : ECLIPSE_A, 15, 15, palEclipse);
        destino.draw(quads);
        return;
    }

    if (alertaDesastre.tipo == TipoDesastre::SismoTectonico)
    {
        agregarQuad(quads, 0.0f, 0.0f, tamanoMundo.x, tamanoMundo.y,
                    sf::Color(92, 54, 28, static_cast<sf::Uint8>(82.0f * fade)));
        const float shake = snap(std::sin(t * 36.0f) * 8.0f, 4.0f);
        for (int g = 0; g < 6; ++g)
        {
            const float gx = 88.0f + g * 168.0f;
            for (int seg = 0; seg < 15; ++seg)
            {
                const float x = snap(gx + std::sin(seg * 1.35f + g) * 28.0f + shake, 4.0f);
                const float y = static_cast<float>(seg) * 48.0f;
                agregarQuad(quads, x - 4.0f, y, 16.0f, 48.0f, sf::Color(32, 20, 14, static_cast<sf::Uint8>(215.0f * fade)));
                agregarQuad(quads, x, y, 8.0f, 48.0f, sf::Color(235, 115, 35, static_cast<sf::Uint8>(180.0f * fade)));
                agregarQuad(quads, x + 2.0f, y, 4.0f, 48.0f, sf::Color(255, 215, 85, static_cast<sf::Uint8>(160.0f * fade)));
            }
        }
        // Rocas pixel art saltando por el temblor
        for (int r = 0; r < 22; ++r)
        {
            const float rx = snap(static_cast<float>((r * 93 + 30) % static_cast<int>(tamanoMundo.x - 40)), 4.0f);
            const float salto = std::abs(std::sin(t * 7.0f + r * 0.9f)) * 42.0f;
            const float ry = snap(static_cast<float>((r * 137 + 80) % static_cast<int>(tamanoMundo.y - 60)) - salto, 4.0f);
            agregarQuad(quads, rx, ry, 12.0f, 12.0f, sf::Color(150, 108, 76, static_cast<sf::Uint8>(225.0f * fade)));
            agregarQuad(quads, rx, ry, 8.0f, 4.0f, sf::Color(205, 165, 120, static_cast<sf::Uint8>(225.0f * fade)));
        }
        destino.draw(quads);
        return;
    }

    if (alertaDesastre.tipo == TipoDesastre::TsunamiAbisal)
    {
        const float frente = snap(std::fmod(t * 500.0f, tamanoMundo.x + 280.0f) - 120.0f, 4.0f);
        if (frente > 0.0f)
        {
            agregarQuad(quads, 0.0f, 0.0f, frente, tamanoMundo.y,
                        sf::Color(16, 98, 152, static_cast<sf::Uint8>(115.0f * fade)));
            agregarQuad(quads, std::max(0.0f, frente - 56.0f), 0.0f, 56.0f, tamanoMundo.y,
                        sf::Color(35, 168, 212, static_cast<sf::Uint8>(165.0f * fade)));
        }
        // Cresta de espuma pixel art escalonada + burbujas
        for (int y = 0; y < static_cast<int>(tamanoMundo.y); y += 16)
        {
            const float onda = snap(std::sin(y * 0.055f + t * 9.0f) * 20.0f, 4.0f);
            const float xEsp = frente + onda;
            agregarQuad(quads, xEsp - 20.0f, static_cast<float>(y), 24.0f, 16.0f,
                        sf::Color(195, 250, 255, static_cast<sf::Uint8>(235.0f * fade)));
            agregarQuad(quads, xEsp + 4.0f, static_cast<float>(y) + 4.0f, 8.0f, 8.0f,
                        sf::Color(240, 255, 255, static_cast<sf::Uint8>(220.0f * fade)));
        }
        destino.draw(quads);
        return;
    }

    if (alertaDesastre.tipo == TipoDesastre::TormentaArenaSolar)
    {
        agregarQuad(quads, 0.0f, 0.0f, tamanoMundo.x, tamanoMundo.y,
                    sf::Color(195, 118, 32, static_cast<sf::Uint8>(96.0f * fade)));
        // Bandas de viento solar y granos de arena pixel art
        for (int i = 0; i < 56; ++i)
        {
            const float vel = 460.0f + (i % 5) * 95.0f;
            const float x = snap(std::fmod(t * vel + i * 73.0f, tamanoMundo.x + 80.0f) - 40.0f, 4.0f);
            const float y = snap(static_cast<float>((i * 41) % static_cast<int>(tamanoMundo.y)) + std::sin(t * 6.0f + i) * 10.0f, 4.0f);
            const float wR = (i % 3 == 0) ? 48.0f : 24.0f;
            agregarQuad(quads, x, y, wR, 4.0f, sf::Color(255, 215, 110, static_cast<sf::Uint8>(195.0f * fade)));
            agregarQuad(quads, x + 8.0f, y + 4.0f, wR * 0.5f, 4.0f, sf::Color(235, 155, 55, static_cast<sf::Uint8>(155.0f * fade)));
        }
        destino.draw(quads);
        return;
    }

    if (alertaDesastre.tipo == TipoDesastre::LluviaMagma)
    {
        agregarQuad(quads, 0.0f, 0.0f, tamanoMundo.x, tamanoMundo.y,
                    sf::Color(145, 24, 14, static_cast<sf::Uint8>(96.0f * fade)));
        // Gotas de magma 100% pixel art cayendo con núcleo dorado + charcos incandescentes
        for (int i = 0; i < 36; ++i)
        {
            const float x = snap(static_cast<float>((i * 97 + 16) % static_cast<int>(tamanoMundo.x - 16)), 4.0f);
            const float y = snap(std::fmod(t * (290.0f + (i % 4) * 70.0f) + i * 53.0f, tamanoMundo.y), 4.0f);
            agregarQuad(quads, x + 4.0f, y - 8.0f, 4.0f, 8.0f, sf::Color(255, 80, 20, static_cast<sf::Uint8>(175.0f * fade)));
            agregarQuad(quads, x, y, 12.0f, 12.0f, sf::Color(245, 78, 22, static_cast<sf::Uint8>(235.0f * fade)));
            agregarQuad(quads, x + 4.0f, y + 4.0f, 4.0f, 8.0f, sf::Color(255, 235, 95, static_cast<sf::Uint8>(245.0f * fade)));
        }
        // Cráteres ardientes en la parte inferior
        for (int c = 0; c < 12; ++c)
        {
            const float cx = snap(40.0f + c * 82.0f, 4.0f);
            const float cy = snap(tamanoMundo.y - 24.0f - (c % 3) * 16.0f, 4.0f);
            agregarQuad(quads, cx, cy, 24.0f, 8.0f, sf::Color(255, 115, 25, static_cast<sf::Uint8>(195.0f * fade)));
            agregarQuad(quads, cx + 4.0f, cy, 16.0f, 4.0f, sf::Color(255, 230, 85, static_cast<sf::Uint8>(215.0f * fade)));
        }
        destino.draw(quads);
        return;
    }

    if (alertaDesastre.tipo == TipoDesastre::VentiscaCriogenica)
    {
        agregarQuad(quads, 0.0f, 0.0f, tamanoMundo.x, tamanoMundo.y,
                    sf::Color(80, 185, 235, static_cast<sf::Uint8>(92.0f * fade)));
        // Marco de escarcha pixel art en los bordes de la pantalla
        for (int i = 0; i < 40; ++i)
        {
            const float d = static_cast<float>((i * 7) % 24) + 12.0f;
            agregarQuad(quads, i * 26.0f, 0.0f, 26.0f, d, sf::Color(200, 245, 255, static_cast<sf::Uint8>(120.0f * fade)));
            agregarQuad(quads, i * 26.0f, tamanoMundo.y - d, 26.0f, d, sf::Color(200, 245, 255, static_cast<sf::Uint8>(120.0f * fade)));
        }
        // Copos / cristales de hielo en cruz pixel art
        for (int i = 0; i < 40; ++i)
        {
            const float x = snap(tamanoMundo.x - std::fmod(t * 440.0f + i * 67.0f, tamanoMundo.x + 40.0f), 4.0f);
            const float y = snap(std::fmod(t * 220.0f + i * 43.0f, tamanoMundo.y), 4.0f);
            const sf::Color cHielo(230, 252, 255, static_cast<sf::Uint8>(230.0f * fade));
            agregarQuad(quads, x, y, 4.0f, 4.0f, cHielo);
            agregarQuad(quads, x - 4.0f, y, 4.0f, 4.0f, cHielo);
            agregarQuad(quads, x + 4.0f, y, 4.0f, 4.0f, cHielo);
            agregarQuad(quads, x, y - 4.0f, 4.0f, 4.0f, cHielo);
            agregarQuad(quads, x, y + 4.0f, 4.0f, 4.0f, cHielo);
        }
        destino.draw(quads);
        return;
    }

    if (alertaDesastre.tipo == TipoDesastre::TormentaMagnetica)
    {
        agregarQuad(quads, 0.0f, 0.0f, tamanoMundo.x, tamanoMundo.y,
                    sf::Color(18, 95, 148, static_cast<sf::Uint8>(82.0f * fade)));
        // Cortinas de aurora boreal pixel art + rayos zigzag eléctricos
        for (int i = 0; i < 8; ++i)
        {
            const float baseX = snap(std::fmod(i * 135.0f + t * 110.0f, tamanoMundo.x), 4.0f);
            for (int seg = 0; seg < 18; ++seg)
            {
                const float zig = snap(std::sin(seg * 1.7f + t * 14.0f + i) * 16.0f, 4.0f);
                const float y = static_cast<float>(seg) * 40.0f;
                agregarQuad(quads, baseX + zig - 4.0f, y, 16.0f, 40.0f, sf::Color(65, 225, 235, static_cast<sf::Uint8>(75.0f * fade)));
                agregarQuad(quads, baseX + zig, y, 4.0f, 40.0f, sf::Color(215, 255, 255, static_cast<sf::Uint8>(220.0f * fade)));
            }
        }
        destino.draw(quads);
        return;
    }

    if (alertaDesastre.tipo == TipoDesastre::CaidaAnillos)
    {
        agregarQuad(quads, 0.0f, 0.0f, tamanoMundo.x, tamanoMundo.y,
                    sf::Color(72, 34, 125, static_cast<sf::Uint8>(82.0f * fade)));
        // Cristales romboidales pixel art cayendo desde los anillos del planeta
        for (int i = 0; i < 28; ++i)
        {
            const float x = snap(std::fmod(i * 89.0f + t * 240.0f, tamanoMundo.x), 4.0f);
            const float y = snap(std::fmod(i * 61.0f + t * 340.0f, tamanoMundo.y), 4.0f);
            const sf::Color c1(195, 130, 255, static_cast<sf::Uint8>(235.0f * fade));
            const sf::Color c2(250, 235, 255, static_cast<sf::Uint8>(245.0f * fade));
            agregarQuad(quads, x, y - 8.0f, 4.0f, 4.0f, c1);
            agregarQuad(quads, x - 4.0f, y - 4.0f, 12.0f, 8.0f, c1);
            agregarQuad(quads, x, y + 4.0f, 4.0f, 4.0f, c1);
            agregarQuad(quads, x, y - 4.0f, 4.0f, 4.0f, c2);
        }
        destino.draw(quads);
        return;
    }

    if (alertaDesastre.tipo == TipoDesastre::PulsoGravitacional ||
        alertaDesastre.tipo == TipoDesastre::PulsoSupernova)
    {
        const bool superN = (alertaDesastre.tipo == TipoDesastre::PulsoSupernova);
        const float cx = tamanoMundo.x / 2.0f;
        const float cy = tamanoMundo.y / 2.0f;
        if (superN && t < 0.85f)
        {
            agregarQuad(quads, 0.0f, 0.0f, tamanoMundo.x, tamanoMundo.y,
                        sf::Color(255, 245, 195, static_cast<sf::Uint8>(195.0f * (1.0f - t / 0.85f))));
        }
        // Ondas expansivas 100% pixel art (anillos hechos con píxeles cuadrados)
        for (int i = 0; i < 5; ++i)
        {
            const float r = std::fmod(t * 340.0f + i * 125.0f, 600.0f);
            const sf::Color col = superN
                                      ? ((i % 2 == 0) ? sf::Color(255, 225, 85, static_cast<sf::Uint8>(220.0f * fade))
                                                      : sf::Color(255, 125, 215, static_cast<sf::Uint8>(195.0f * fade)))
                                      : ((i % 2 == 0) ? sf::Color(195, 115, 255, static_cast<sf::Uint8>(215.0f * fade))
                                                      : sf::Color(115, 225, 255, static_cast<sf::Uint8>(180.0f * fade)));
            dibujarAnilloOndaPixel(cx, cy, r, 8.0f, col);
        }
        destino.draw(quads);
        return;
    }

    if (alertaDesastre.tipo == TipoDesastre::MicroSingularidad)
    {
        const float cx = tamanoMundo.x / 2.0f;
        const float cy = 156.0f;
        agregarQuad(quads, 0.0f, 0.0f, tamanoMundo.x, tamanoMundo.y,
                    sf::Color(18, 6, 32, static_cast<sf::Uint8>(135.0f * fade)));

        // Espiral de partículas absorbidas en pixel art
        for (int i = 0; i < 36; ++i)
        {
            const float ang = t * 5.0f + i * 0.48f;
            const float rad = 32.0f + std::fmod(210.0f - t * 110.0f + i * 17.0f, 210.0f);
            const sf::Color cPart = (i % 2 == 0) ? sf::Color(245, 125, 255, static_cast<sf::Uint8>(225.0f * fade))
                                                 : sf::Color(255, 195, 75, static_cast<sf::Uint8>(225.0f * fade));
            agregarQuad(quads, snap(cx + std::cos(ang) * rad, 4.0f), snap(cy + std::sin(ang) * rad * 0.55f, 4.0f),
                        6.0f, 6.0f, cPart);
        }

        // Agujero negro 100% pixel art con disco de acreción animado
        static const char* const SINGULARIDAD[13] = {
            "....33333....",
            "..332222233..",
            ".32211111223.",
            "3211111111123",
            "4421111111244",
            "4442111112444",
            "3211111111123",
            "3211111111123",
            ".32211111223.",
            "..332222233..",
            "....33333....",
            ".............",
            "............."
        };
        const sf::Uint8 a = static_cast<sf::Uint8>(250.0f * fade);
        const sf::Color palSing[4] = {
            sf::Color(6, 4, 14, a),        // 1 horizonte de sucesos
            sf::Color(255, 155, 45, a),    // 2 anillo naranja
            sf::Color(190, 75, 245, a),    // 3 halo púrpura
            sf::Color(255, 235, 125, a)    // 4 disco de acreción brillante
        };
        dibujarMatriz(quads, cx, cy, 8.0f, SINGULARIDAD, 13, 13, palSing);
        destino.draw(quads);
        return;
    }

    if (alertaDesastre.tipo == TipoDesastre::LluviaCometas)
    {
        agregarQuad(quads, 0.0f, 0.0f, tamanoMundo.x, tamanoMundo.y,
                    sf::Color(8, 22, 48, static_cast<sf::Uint8>(92.0f * fade)));
        for (int i = 0; i < 18; ++i)
        {
            const float x = snap(tamanoMundo.x - std::fmod(t * 480.0f + i * 97.0f, tamanoMundo.x + 140.0f), 4.0f);
            const float y = snap(std::fmod(t * 270.0f + i * 67.0f, tamanoMundo.y), 4.0f);
            for (int c = 1; c <= 7; ++c)
            {
                const sf::Uint8 aCola = static_cast<sf::Uint8>(std::max(0, 235 - c * 30) * fade);
                agregarQuad(quads, x + c * 8.0f, y - c * 4.0f, 8.0f, 8.0f, sf::Color(95, 235, 255, aCola));
            }
            agregarQuad(quads, x - 4.0f, y - 4.0f, 12.0f, 12.0f, sf::Color(150, 248, 255, static_cast<sf::Uint8>(240.0f * fade)));
            agregarQuad(quads, x, y, 8.0f, 8.0f, sf::Color(255, 255, 255, static_cast<sf::Uint8>(250.0f * fade)));
        }
        destino.draw(quads);
        return;
    }

    if (alertaDesastre.tipo == TipoDesastre::ErupcionVolcanica)
    {
        agregarQuad(quads, 0.0f, 0.0f, tamanoMundo.x, tamanoMundo.y,
                    sf::Color(55, 16, 10, static_cast<sf::Uint8>(105.0f * fade)));

        static const char* const VOLCAN_A[11] = {
            "......54445.......", ".....4433344......", "......33333.......", ".....1143411......",
            "....111343111.....", "...12114311211....", "..1211131111211...", ".122111411111211..",
            "12211111111111211.", "121111111111111211", "111111111111111111"
        };
        static const char* const VOLCAN_B[11] = {
            ".....5433345......", "......43334.......", ".....5343435......", ".....1134311......",
            "....111434111.....", "...12113411211....", "..1211141111211...", ".122111311111211..",
            "12211114111111211.", "121111111111111211", "111111111111111111"
        };

        const sf::Uint8 aV = static_cast<sf::Uint8>(245.0f * fade);
        const sf::Color palVolcan[5] = {
            sf::Color(52, 38, 36, aV), sf::Color(84, 62, 56, aV), sf::Color(255, 78, 28, aV),
            sf::Color(255, 178, 42, aV), sf::Color(110, 96, 98, static_cast<sf::Uint8>(190.0f * fade))
        };

        const float vx = tamanoMundo.x / 2.0f;
        const float vy = 152.0f;
        const bool frameB = (static_cast<int>(t * 5.0f) % 2) == 1;
        dibujarMatriz(quads, vx, vy, 8.0f, frameB ? VOLCAN_B : VOLCAN_A, 11, 18, palVolcan);

        for (int i = 0; i < 10; ++i)
        {
            const float ciclo = std::fmod(t + static_cast<float>(i) * 0.24f, 1.35f);
            const float dir = (i % 2 == 0) ? 1.0f : -1.0f;
            const float velX = dir * (95.0f + static_cast<float>((i * 47) % 180));
            const float velY = -(180.0f + static_cast<float>((i * 31) % 110));
            const float bx = snap(vx + velX * ciclo, 4.0f);
            const float by = snap((vy - 36.0f) + velY * ciclo + 260.0f * ciclo * ciclo, 4.0f);
            const sf::Uint8 aB = static_cast<sf::Uint8>(235.0f * fade);

            agregarQuad(quads, bx - 4.0f, by - 4.0f, 8.0f, 8.0f, sf::Color(255, 85, 25, aB));
            agregarQuad(quads, bx, by, 4.0f, 4.0f, sf::Color(255, 230, 95, aB));
        }

        const float px = 4.0f;
        for (int i = 0; i < 95; ++i)
        {
            const float seedX = static_cast<float>((i * 89) % static_cast<int>(tamanoMundo.x));
            const float seedY = static_cast<float>((i * 149) % static_cast<int>(tamanoMundo.y));
            const float ex = snap(std::fmod(seedX + t * 55.0f, tamanoMundo.x), px);
            const float ey = snap(std::fmod(seedY + t * 180.0f, tamanoMundo.y), px);
            const sf::Color cBrasa = (i % 3 == 0)
                                         ? sf::Color(255, 195, 55, static_cast<sf::Uint8>(215.0f * fade))
                                         : (i % 3 == 1)
                                               ? sf::Color(255, 85, 30, static_cast<sf::Uint8>(205.0f * fade))
                                               : sf::Color(150, 140, 145, static_cast<sf::Uint8>(165.0f * fade));
            agregarQuad(quads, ex, ey, px, px, cBrasa);
        }
        destino.draw(quads);
    }
}

void MotorGrafico::mezclarBolsaComida()
{
    for (int i = static_cast<int>(bolsaComida.size()) - 1; i > 0; --i) {
        const int indiceAleatorio = std::rand() % (i + 1);
        std::swap(bolsaComida[i], bolsaComida[indiceAleatorio]);
    }
    indiceBolsaComida = 0;
}

int MotorGrafico::obtenerRarezaSiguiente()
{
    const std::string& nombreEstacion = estaciones.obtener_actual().nombre;
    const int idxEst = estaciones.obtener_indice_actual();
    const bool excluirRara = climaPlanetaActivo
                                 ? !climaActual.permiteDorada[static_cast<std::size_t>(idxEst)]
                                 : (nombreEstacion == "Otono" || nombreEstacion == "Invierno");

    while (true) {
        if (indiceBolsaComida >= static_cast<int>(bolsaComida.size())) {
            mezclarBolsaComida();
        }

        const int rareza = bolsaComida[indiceBolsaComida];

        if (excluirRara && rareza == 1) {
            indiceBolsaComida++;
            continue;
        }
        indiceBolsaComida++;
        return rareza;
    }
}

float MotorGrafico::calcularIntervaloComida(const std::string& nombreEstacion)
{
    float base = Balance::INTERVALO_COMIDA_BASE;
    if (climaPlanetaActivo)
    {
        const int idxEst = estaciones.obtener_indice_actual();
        const float mult = std::max(0.25f, climaActual.multComida[static_cast<std::size_t>(idxEst)]);
        base = Balance::INTERVALO_COMIDA_BASE / mult;
    }
    else
    {
        if (nombreEstacion == "Primavera") base = Balance::INTERVALO_COMIDA_PRIMAVERA;
        else if (nombreEstacion == "Verano") base = Balance::INTERVALO_COMIDA_VERANO;
        else if (nombreEstacion == "Otono") base = Balance::INTERVALO_COMIDA_OTONO;
        else if (nombreEstacion == "Invierno") base = Balance::INTERVALO_COMIDA_INVIERNO;
    }

    float factor = 0.7f + 0.6f * (static_cast<float>(std::rand()) / RAND_MAX);
    return base * factor;
}

void MotorGrafico::actualizarGrafoComida()
{
    grafoComida.limpiar();

    const float radioConexion = 260.0f;

    for (int i = 0; i < comidasActivas.longitud(); ++i)
    {
        const Comida& origen = comidasActivas.obtenerRef(i);
        if (!origen.isActiva())
            continue;

        grafoComida.agregarNodo(origen.getId());

        const std::vector<int> vecinas = rtreeComida.buscarCercanas(origen.getX(), origen.getY(), radioConexion);
        for (int idVecina : vecinas)
        {
            if (idVecina == origen.getId())
                continue;

            int idxVecina = -1;
            if (!indicesComida.buscar(idVecina, idxVecina))
                continue;

            const Comida& destino = comidasActivas.obtenerRef(idxVecina);
            if (!destino.isActiva())
                continue;

            const float dx = destino.getX() - origen.getX();
            const float dy = destino.getY() - origen.getY();
            const float distancia = std::sqrt(dx * dx + dy * dy);

            const float peso = (origen.getPrioridad() == 1 || destino.getPrioridad() == 1)
                                   ? distancia * 0.7f
                                   : distancia;
            grafoComida.agregarArista(origen.getId(), idVecina, peso);
        }
    }

    if (mostrarGrafoComida)
        grafoComida.ejecutarKruskal();
    grafoSucio = false;
}

void MotorGrafico::dibujarGrafoComida(sf::RenderTarget& destino) const
{
    const std::vector<AristaComida>& mst = grafoComida.obtenerMST();
    if (!mst.empty())
    {
        sf::VertexArray lineasMST(sf::Lines);
        const sf::Color colorSendero(255, 255, 255, 70);

        for (const AristaComida& arista : mst)
        {
            int idxOrigen = -1;
            int idxDestino = -1;
            if (!indicesComida.buscar(arista.origen, idxOrigen) ||
                !indicesComida.buscar(arista.destino, idxDestino))
            {
                continue;
            }

            const Comida c1 = comidasActivas.obtener(idxOrigen);
            const Comida c2 = comidasActivas.obtener(idxDestino);
            if (!c1.isActiva() || !c2.isActiva())
                continue;

            lineasMST.append(sf::Vertex(sf::Vector2f(c1.getX(), c1.getY()), colorSendero));
            lineasMST.append(sf::Vertex(sf::Vector2f(c2.getX(), c2.getY()), colorSendero));
        }

        destino.draw(lineasMST);
    }

    int idxBichito = -1;
    if (idBichitoSeleccionado != -1 && indicesBichitos.buscar(idBichitoSeleccionado, idxBichito))
    {
        const Bichito& sel = poblacion.obtenerRef(idxBichito);
        const std::vector<int>& ruta = sel.getRutaDijkstra();

        if (!ruta.empty())
        {
            sf::VertexArray lineaRuta(sf::LineStrip);
            const sf::Color colorDijkstra(255, 220, 40, 210);

            lineaRuta.append(sf::Vertex(sf::Vector2f(sel.getX(), sel.getY()), colorDijkstra));
            for (int idNodo : ruta)
            {
                int idxComida = -1;
                if (!indicesComida.buscar(idNodo, idxComida))
                    break;

                const Comida c = comidasActivas.obtener(idxComida);
                if (!c.isActiva())
                    break;

                lineaRuta.append(sf::Vertex(sf::Vector2f(c.getX(), c.getY()), colorDijkstra));
            }

            if (lineaRuta.getVertexCount() >= 2)
            {
                destino.draw(lineaRuta);
            }
        }
    }
}