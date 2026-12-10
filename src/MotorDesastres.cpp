/**
 * @file MotorDesastres.cpp
 * @brief Implementación del sistema ENTROPÍA (catálogo de 16 desastres espaciales y sobrepoblación).
 * @details Clasifica la población mortal mediante ColaPrioridad de 3 niveles respaldados por
 *          colas con filosofía FIFO, aplicando bajas en O(1) amortizado por individuo.
 */
#include "MotorDesastres.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace
{
    double uniformeAltaPrecision()
    {
        const double base = static_cast<double>(RAND_MAX) + 1.0;
        const double valor = static_cast<double>(std::rand()) * base + std::rand();
        return valor / (base * base);
    }

}

MotorDesastres::MotorDesastres()
    : extractorPerfil(perfilPorDefecto),
      umbralSobrepoblacion(UMBRAL_SOBREPOBLACION),
      objetivoEquilibrio(OBJETIVO_EQUILIBRIO)
{
    tiempoParaSiguiente = 45.0f + uniformeAltaPrecision() * 35.0f;
}

void MotorDesastres::setExtractorPerfil(ExtractorPerfil extractor)
{
    if (extractor)
    {
        extractorPerfil = std::move(extractor);
    }
    else
    {
        extractorPerfil = perfilPorDefecto;
    }
}

void MotorDesastres::setLimitesSobrepoblacion(int umbralMaximo, int objetivo)
{
    if (umbralMaximo < 1)
        umbralMaximo = 1;
    if (objetivo < 0)
        objetivo = 0;
    if (objetivo >= umbralMaximo)
        objetivo = std::max(0, umbralMaximo - 1);

    umbralSobrepoblacion = umbralMaximo;
    objetivoEquilibrio = objetivo;
}

void MotorDesastres::setDesastresPermitidos(const std::vector<TipoDesastre> &permitidos)
{
    desastresPermitidos = permitidos;
}

void MotorDesastres::reiniciar()
{
    reaper.vaciar();
    ultimoResultado = ResultadoDesastre{};
    tiempoParaSiguiente = 45.0f + uniformeAltaPrecision() * 35.0f;
    cooldownSobrepoblacion = 0.0f;
}

PerfilReaper MotorDesastres::perfilPorDefecto(const Bichito &bichito)
{
    PerfilReaper perfil;
    perfil.id = bichito.getId();
    perfil.vida = bichito.getVida();
    perfil.edad = bichito.getEdadActual();
    perfil.edadMaxima = bichito.getEdadMaxima();
    perfil.inmortal = bichito.tieneGen(GenEstatico::INMORTAL);
    perfil.inmune = bichito.tieneGen(GenEstatico::INMUNIDAD);
    return perfil;
}

int MotorDesastres::impactoDe(TipoDesastre tipo)
{
    switch (tipo)
    {
    case TipoDesastre::Meteoritos:
        return BAJAS_METEORITOS;
    case TipoDesastre::LluviaAcida:
        return BAJAS_LLUVIA_ACIDA;
    case TipoDesastre::TormentaSolar:
        return BAJAS_TORMENTA_SOLAR;
    case TipoDesastre::ErupcionVolcanica:
        return BAJAS_ERUPCION_VOLCANICA;
    case TipoDesastre::TormentaMagnetica:
        return BAJAS_TORMENTA_MAGNETICA;
    case TipoDesastre::PulsoGravitacional:
        return BAJAS_PULSO_GRAVITACIONAL;
    case TipoDesastre::EclipseCosmico:
        return BAJAS_ECLIPSE_COSMICO;
    case TipoDesastre::SismoTectonico:
        return BAJAS_SISMO_TECTONICO;
    case TipoDesastre::TsunamiAbisal:
        return BAJAS_TSUNAMI_ABISAL;
    case TipoDesastre::TormentaArenaSolar:
        return BAJAS_TORMENTA_ARENA;
    case TipoDesastre::LluviaMagma:
        return BAJAS_LLUVIA_MAGMA;
    case TipoDesastre::VentiscaCriogenica:
        return BAJAS_VENTISCA_CRIO;
    case TipoDesastre::CaidaAnillos:
        return BAJAS_CAIDA_ANILLOS;
    case TipoDesastre::PulsoSupernova:
        return BAJAS_PULSO_SUPERNOVA;
    case TipoDesastre::MicroSingularidad:
        return BAJAS_MICRO_SINGULARIDAD;
    case TipoDesastre::LluviaCometas:
        return BAJAS_LLUVIA_COMETAS;
    case TipoDesastre::Sobrepoblacion:
    case TipoDesastre::Ninguno:
    default:
        return 0;
    }
}

std::string MotorDesastres::nombreDe(TipoDesastre tipo)
{
    switch (tipo)
    {
    case TipoDesastre::Sobrepoblacion:
        return "Sobrepoblación";
    case TipoDesastre::Meteoritos:
        return "Meteoritos";
    case TipoDesastre::LluviaAcida:
        return "Lluvia Ácida";
    case TipoDesastre::TormentaSolar:
        return "Tormenta Solar";
    case TipoDesastre::ErupcionVolcanica:
        return "Erupción Volcánica";
    case TipoDesastre::TormentaMagnetica:
        return "Tormenta Magnética";
    case TipoDesastre::PulsoGravitacional:
        return "Pulso Gravitacional";
    case TipoDesastre::EclipseCosmico:
        return "Eclipse Cósmico";
    case TipoDesastre::SismoTectonico:
        return "Mega-Sismo";
    case TipoDesastre::TsunamiAbisal:
        return "Tsunami Abisal";
    case TipoDesastre::TormentaArenaSolar:
        return "Tormenta Arena";
    case TipoDesastre::LluviaMagma:
        return "Lluvia de Magma";
    case TipoDesastre::VentiscaCriogenica:
        return "Ventisca Crio";
    case TipoDesastre::CaidaAnillos:
        return "Caída de Anillos";
    case TipoDesastre::PulsoSupernova:
        return "Pulso Supernova";
    case TipoDesastre::MicroSingularidad:
        return "Micro-Singularidad";
    case TipoDesastre::LluviaCometas:
        return "Lluvia de Cometas";
    case TipoDesastre::Ninguno:
    default:
        return "Ninguno";
    }
}

TipoDesastre MotorDesastres::elegirDesastreAleatorio(int poblacionActual)
{
    const int r = std::rand() % 100;

    // Si la colonia aún es pequeña (< 80), evitar extinguirla con los eventos masivos.
    if (poblacionActual < POBLACION_DESASTRES_MAYORES)
    {
        return (r < 55) ? TipoDesastre::Meteoritos : TipoDesastre::LluviaAcida;
    }

    // Selección aleatoria ponderada entre los 4 desastres planetarios:
    // Meteoritos (35%), Lluvia Ácida (30%), Tormenta Solar (20%), Erupción Volcánica (15%).
    if (r < 35)
        return TipoDesastre::Meteoritos;
    if (r < 65)
        return TipoDesastre::LluviaAcida;
    if (r < 85)
        return TipoDesastre::TormentaSolar;
    return TipoDesastre::ErupcionVolcanica;
}

void MotorDesastres::poblarColaReaper(ArregloDinamico<Bichito> &poblacion, bool priorizarMasViejos)
{
    reaper.vaciar();

    if (!priorizarMasViejos)
    {
        for (int i = 0; i < poblacion.longitud(); ++i)
        {
            const Bichito &b = poblacion.obtenerRef(i);
            if (b.estaCondenado())
                continue;

            reaper.insertar(extractorPerfil(b));
        }
        return;
    }

    // En sobrepoblación, ordenamos de mayor a menor edad antes de insertar en la cola
    // para que dentro de cada nivel de prioridad salgan primero los más viejos.
    std::vector<PerfilReaper> perfiles;
    perfiles.reserve(static_cast<std::size_t>(poblacion.longitud()));

    for (int i = 0; i < poblacion.longitud(); ++i)
    {
        const Bichito &b = poblacion.obtenerRef(i);
        if (b.estaCondenado())
            continue;

        perfiles.push_back(extractorPerfil(b));
    }

    std::stable_sort(perfiles.begin(), perfiles.end(),
                     [](const PerfilReaper &a, const PerfilReaper &b)
                     {
                         if (a.edad != b.edad)
                             return a.edad > b.edad;
                         return a.vida < b.vida;
                     });

    for (const PerfilReaper &perfil : perfiles)
    {
        reaper.insertar(perfil);
    }
}

ResultadoDesastre MotorDesastres::ejecutarDesastre(TipoDesastre tipo,
                                                   ArregloDinamico<Bichito> &poblacion,
                                                   const CallbackEliminar &eliminarPorId,
                                                   bool forzarSiSobrepoblacion)
{
    ResultadoDesastre resultado;
    resultado.tipo = tipo;
    resultado.nombre = nombreDe(tipo);

    if (tipo == TipoDesastre::Ninguno || poblacion.longitud() == 0)
        return resultado;

    int cantidadObjetivo = 0;
    bool priorizarMasViejos = false;

    if (tipo == TipoDesastre::Sobrepoblacion)
    {
        if (poblacion.longitud() > umbralSobrepoblacion)
        {
            cantidadObjetivo = poblacion.longitud() - objetivoEquilibrio;
        }
        else if (forzarSiSobrepoblacion)
        {
            cantidadObjetivo = std::max(1, poblacion.longitud() / 4);
        }
        else
        {
            return resultado;
        }
        priorizarMasViejos = true;
    }
    else
    {
        cantidadObjetivo = impactoDe(tipo);
        if (poblacion.longitud() < POBLACION_DESASTRES_MAYORES)
            cantidadObjetivo = std::min(cantidadObjetivo,
                                        std::max(1, poblacion.longitud() / 3));
    }

    resultado.bajasObjetivo = cantidadObjetivo;

    // 1. Clasificar toda la población viva en la Cola con Prioridad de The Reaper.
    poblarColaReaper(poblacion, priorizarMasViejos);

    // 2. Extraer y eliminar hasta cantidadObjetivo bichitos en estricto orden de prioridad.
    int idVictima = -1;
    int nivelVictima = 0;
    while (resultado.bajasReales < cantidadObjetivo &&
           reaper.eliminar_primero(idVictima, &nivelVictima))
    {
        if (eliminarPorId)
        {
            eliminarPorId(idVictima);
        }
        ++resultado.bajasReales;
        if (nivelVictima >= 0 && nivelVictima < ColaPrioridad::NUM_NIVELES)
        {
            ++resultado.bajasPorNivel[static_cast<std::size_t>(nivelVictima)];
        }
    }

    reaper.vaciar();
    if (resultado.bajasReales > 0)
    {
        ultimoResultado = resultado;
        std::cout << "[ENTROPÍA] Desastre: " << resultado.nombre
                  << " | Eliminados: " << resultado.bajasReales
                  << "/" << resultado.bajasObjetivo
                  << " (N1:" << resultado.bajasPorNivel[0]
                  << ", N2:" << resultado.bajasPorNivel[1]
                  << ", N3:" << resultado.bajasPorNivel[2] << ")\n";
    }

    return resultado;
}

bool MotorDesastres::actualizar(float dt, ArregloDinamico<Bichito> &poblacion,
                                const CallbackEliminar &eliminarPorId)
{
    if (cooldownSobrepoblacion > 0.0f)
        cooldownSobrepoblacion = std::max(0.0f, cooldownSobrepoblacion - dt);

    // 1. Prioridad absoluta: controlar sobrepoblación si se supera el límite.
    if (poblacion.longitud() > umbralSobrepoblacion)
    {
        if (cooldownSobrepoblacion > 0.0f)
            return false;
        ResultadoDesastre resultado = ejecutarDesastre(TipoDesastre::Sobrepoblacion, poblacion, eliminarPorId);
        if (resultado.bajasReales > 0)
        {
            cooldownSobrepoblacion = 5.0f;
            return true;
        }
        cooldownSobrepoblacion = 5.0f;
        return false;
    }

    // Evitar desastres espontáneos antes de que exista una colonia suficiente.
    if (poblacion.longitud() < POBLACION_MINIMA_DESASTRE)
        return false;

    tiempoParaSiguiente -= dt;
    if (tiempoParaSiguiente <= 0.0f)
    {
        TipoDesastre elegido = TipoDesastre::Ninguno;
        if (!desastresPermitidos.empty())
        {
            const std::size_t idx = static_cast<std::size_t>(std::rand()) % desastresPermitidos.size();
            elegido = desastresPermitidos[idx];
        }
        else
        {
            elegido = elegirDesastreAleatorio(poblacion.longitud());
        }
        ResultadoDesastre resultado = ejecutarDesastre(elegido, poblacion, eliminarPorId);
        tiempoParaSiguiente = 45.0f + uniformeAltaPrecision() * 35.0f;
        return resultado.bajasReales > 0;
    }

    return false;
}

bool MotorDesastres::actualizarHistoria(float dt, ArregloDinamico<Bichito> &poblacion,
                                        const CallbackEliminar &eliminarPorId)
{
    const int cantidadViva = poblacion.longitud();
    if (cantidadViva < POBLACION_MINIMA_DESASTRE)
        return false;

    tiempoParaSiguiente -= dt;
    if (tiempoParaSiguiente <= 0.0f)
    {
        TipoDesastre elegido = TipoDesastre::Ninguno;
        if (!desastresPermitidos.empty())
        {
            const std::size_t idx = static_cast<std::size_t>(std::rand()) % desastresPermitidos.size();
            elegido = desastresPermitidos[idx];
        }
        else
        {
            elegido = elegirDesastreAleatorio(cantidadViva);
        }
        ResultadoDesastre resultado = ejecutarDesastre(elegido, poblacion, eliminarPorId);
        tiempoParaSiguiente = 45.0f + uniformeAltaPrecision() * 35.0f;
        return resultado.bajasReales > 0;
    }
    return false;
}

std::string MotorDesastres::getResumenUltimoDesastre() const
{
    if (ultimoResultado.tipo == TipoDesastre::Ninguno)
        return "Ninguno";

    return ultimoResultado.nombre + " (-" + std::to_string(ultimoResultado.bajasReales) + ")";
}
