/*
- @file EstadoHistoria.h
- @brief Estado persistente del Modo Historia (estilo Proyecto Hail Mary).
 */

#ifndef ESTADO_HISTORIA_H
#define ESTADO_HISTORIA_H

#include <SFML/System/Vector2.hpp>
#include <array>
#include <string>
#include <vector>
#include "ArbolGenealogico.h"
#include "ClimaPlaneta.h"
#include "GeneticaHistoria.h"
#include "Genoma.h"
#include "Grafo.h"
#include "MotorDesastres.h"
#include "gui/Pantalla.h"

struct BichitoGuardado
{
    int id = -1;
    float vida = 65.0f;
    float edadActual = 0.0f;
    Genoma genoma;
    int generacion = 1;
    int idPadre = -1;
    int idMadre = -1;
    bool nacidoPorMitosis = false;
    bool esPortador = false;
    float cooldownReproduccion = 0.0f;
};

struct DatosPlaneta
{
    int id = 0;
    std::string nombre;
    std::string subtitulo;
    std::string descripcion;
    std::string peligrosTexto;
    sf::Vector2f posMapa;
    GenHistoria genNativo = GenHistoria::Ninguno;
    std::vector<TipoDesastre> desastresPropios;
    bool visitado = false;
    std::vector<BichitoGuardado> colonia;
    ClimaPlaneta clima;
    int capacidadMaxima = 20;
};

enum class TipoTransicion
{
    Aterrizaje,
    Despegue,
    MigracionBichitos,
    ViajeEspacial,
    SaltoACasa
};

struct DatosTransicion
{
    TipoTransicion tipo = TipoTransicion::Despegue;
    EstadoApp destino = EstadoApp::CabinaNave;
    std::string titulo;
    std::string subtitulo;
    int planetaOrigen = 0;
    int planetaDestino = 0;
    ObstaculoRuta obstaculo = ObstaculoRuta::Despejado;
    int cantidadBichitos = 0;
};

class EstadoHistoria
{
public:
    static constexpr int NUM_PLANETAS = 8;
    static constexpr float COMBUSTIBLE_META_CASA = 500.0f;
    static constexpr float COMBUSTIBLE_MAXIMO = 999.0f;
    static constexpr int CAPACIDAD_NAVE = 20;
    static constexpr int CARGAS_COMIDA_MAXIMAS = 20;
    static constexpr float SEGUNDOS_POR_CARGA_COMIDA = 3.0f;
    static constexpr float COSTO_REPLICAR_GEN = 8.0f;

    EstadoHistoria();

    void reiniciar();
    void inicializarColoniaTerraNova(int cantidad);

    const GrafoPlanetas& grafo() const { return grafo_; }
    const DatosPlaneta& planeta(int id) const { return planetas_[id]; }
    DatosPlaneta& planeta(int id) { return planetas_[id]; }
    const DatosPlaneta& planetaActualDatos() const { return planetas_[planetaActual_]; }
    DatosPlaneta& planetaActualDatos() { return planetas_[planetaActual_]; }

    int planetaActual() const { return planetaActual_; }
    int planetasVisitados() const;

    float combustible() const { return combustible_; }
    void agregarCombustible(float delta);
    bool gastarCombustible(float cantidad);
    int cargasComida() const { return cargasComida_; }
    float segundosParaSiguienteCarga() const
    {
        return cargasComida_ >= CARGAS_COMIDA_MAXIMAS
                   ? 0.0f
                   : SEGUNDOS_POR_CARGA_COMIDA - temporizadorCargaComida_;
    }
    bool consumirCargaComida();
    void actualizarCargasComida(float dt);

    bool puedeViajarDirecto(int destino, AristaRuta* aristaOut = nullptr) const;
    bool ejecutarViajeDirecto(int destino);

    bool tieneGenDescubierto(GenHistoria gen) const;
    bool descubrirGen(GenHistoria gen);
    int cantidadGenesDescubiertos() const;
    bool tieneGenPortador() const { return tieneGenDescubierto(GenHistoria::PortadorAstrofago); }

    GenHistoria genSeleccionadoReplicar() const { return genSeleccionado_; }
    void setGenSeleccionadoReplicar(GenHistoria gen);

    const std::vector<BichitoGuardado>& bichitosEnNave() const { return bichitosEnNave_; }
    int espacioLibreNave() const { return CAPACIDAD_NAVE - static_cast<int>(bichitosEnNave_.size()); }
    bool embarcarBichito(const BichitoGuardado& b);
    std::vector<BichitoGuardado> desembarcarTodos();
    std::vector<BichitoGuardado> desembarcar(int maximo);

    bool puedeVolverACasa() const;
    bool misionCompletada() const { return misionCompletada_; }
    void marcarMisionCompletada() { misionCompletada_ = true; }
    RegistroGenetico& registroGenetico() { return registroGenetico_; }

    void configurarTransicion(const DatosTransicion& datos) { transicion_ = datos; }
    const DatosTransicion& transicion() const { return transicion_; }

private:
    void inicializarPlanetasYGrafo();

    GrafoPlanetas grafo_;
    std::array<DatosPlaneta, NUM_PLANETAS> planetas_;
    RegistroGenetico registroGenetico_;
    int planetaActual_;
    float combustible_;
    int cargasComida_;
    float temporizadorCargaComida_;
    std::array<bool, NUM_GENES_HISTORIA> genesDescubiertos_;
    GenHistoria genSeleccionado_;
    std::vector<BichitoGuardado> bichitosEnNave_;
    bool misionCompletada_;
    bool coloniaInicialTerraNovaConfigurada_;
    DatosTransicion transicion_;
};

#endif