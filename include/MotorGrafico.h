/**
 * @file MotorGrafico.h
 * @brief Motor principal de simulación ecológica, física y renderizado en SFML de ERIDANI.
 * @details Integra ArregloDinamico, Diccionario, RTree, GrafoComida (Kruskal y Dijkstra),
 *          ColaCircular (estaciones/climas), ColaPrioridadVejez (montículo mínimo),
 *          MotorDesastres (ENTROPÍA) y RegistroGenetico (árboles N-arios por gen).
 */

#ifndef MOTOR_GRAFICO_H
#define MOTOR_GRAFICO_H

#include <array>
#include <string>
#include <vector>
#include <SFML/Graphics.hpp>
#include "ArregloDinamico.h"
#include "ClimaPlaneta.h"
#include "Cola.h"
#include "ColaCircular.h"
#include "Diccionario.h"
#include "ArbolGenealogico.h"
#include "GeneticaHistoria.h"
#include "MotorDesastres.h"
#include "RTree.h"
#include "GrafoComida.h"
#include "gui/PanelGenetica.h"

class GestorRecursos;
struct BichitoGuardado;
class EstadoHistoria;

enum class ModoSimulacion { Normal, EscenarioCompetencia, EscenarioReproduccion };

class MotorGrafico
{
private:
    sf::Vector2f tamanoMundo;
    RTree rtreeComida;
    GrafoComida grafoComida;
    bool grafoSucio = true;
    bool mostrarGrafoComida = true;
    ArregloDinamico<Bichito>& poblacion;
    ArregloDinamico<Comida> comidasActivas;
    Diccionario<int> indicesBichitos;
    Diccionario<int> indicesComida;
    ColaPrioridadVejez colaVejez;
    RegistroGenetico registroGeneticoLocal;
    RegistroGenetico* registroGenetico;
    PanelGenetica panelGenetica;
    ColaCircular estaciones;
    MotorDesastres motorDesastres;
    double tiempoSimulacion;
    int muertesHambre;
    int muertesVejez;
    std::array<int, 10> bolsaComida;
    int indiceBolsaComida;

    float tiempoCambioEstacion;
    float duracionEstacionBase;
    float temporizadorEstacion;
    ModoSimulacion modoActual;

    float temporizadorComida;
    float intervaloComida;

    struct ParticulaClima
    {
        float x = 0.0f;
        float y = 0.0f;
        float vx = 0.0f;
        float vy = 0.0f;
        float tam = 4.0f;
        float rotacion = 0.0f;
        float velRot = 0.0f;
        float fase = 0.0f;
        int variante = 0;
    };

    ResultadoDesastre alertaDesastre;
    float tiempoAlertaDesastre;
    float duracionAlertaDesastre;
    float tiempoVisual;
    std::vector<ParticulaClima> particulasClima;

    // Perfil climático del planeta activo en Modo Historia
    ClimaPlaneta climaActual;
    bool climaPlanetaActivo;
    std::string nombrePlanetaActual;
    float tiempoBannerEntrada;
    float duracionBannerEntrada;

    // Estado que controla la barra lateral
    bool pausado;
    float velocidadSim;
    int prioridadComida;
    int capacidadPoblacionHistoria;
    int agentesCompetencia;
    int bichitosIniciales;
    int idBichitoSeleccionado;
    GenHistoria genNativoPlaneta;
    float temporizadorMutacionHistoria;

    // Métodos de actualización de física y lógica
    void actualizarFisica(float dt);
    void procesarEscenarioCompetencia(float dt);
    void procesarEscenarioReproduccion(float dt);
    void procesarSimulacionGeneral(float dt);
    void registrarEnColaVejez(const Bichito& bichito);
    void registrarEnArbolGenealogico(const Bichito& bichito,
                                     bool permitirFundadorAdicional = false);
    void intentarMutarGenEstatico(Bichito& bichito);
    void procesarMuertesPorHambre();
    void procesarMuertesPorVejez();
    void agregarBichitoAlFinal(Bichito bichito, bool permitirFundadorAdicional = false,
                               bool permitirMutacion = true);
    void eliminarBichitoEn(int indice, bool retirarDeCola = true, bool registrarMuerte = true);
    void eliminarBichitoPorId(int id);
    void vaciarPoblacion();
    void eliminarComidaEn(int indice);
    void vaciarComidas();

    void actualizarGrafoComida();
    void dibujarGrafoComida(sf::RenderTarget& destino) const;

    void mezclarBolsaComida();
    int obtenerRarezaSiguiente();
    float calcularIntervaloComida(const std::string& nombreEstacion);
    sf::Vector2f generarPosicionComida(int idxEstacion) const;
    void generarComidaSegunClima(int idxEstacion);

    void mostrarAlertaDesastre(const ResultadoDesastre& resultado);
    void dibujarAlertaDesastre(sf::RenderTarget& destino, GestorRecursos& recursos) const;
    void inicializarParticulasClima();
    void actualizarEfectosClima(float dt);
    void dibujarAtmosferaPlaneta(sf::RenderTarget& destino) const;
    void dibujarParticulasPlaneta(sf::RenderTarget& destino, const std::string& estacion) const;
    void dibujarHudClima(sf::RenderTarget& destino, GestorRecursos& recursos) const;
    void dibujarBannerEntradaPlaneta(sf::RenderTarget& destino, GestorRecursos& recursos) const;
    void dibujarEfectosEstacion(sf::RenderTarget& destino, const std::string& estacion) const;
    void dibujarAnimacionDesastre(sf::RenderTarget& destino) const;

public:
    MotorGrafico(ArregloDinamico<Bichito>& _poblacion, sf::Vector2f _tamanoMundo,
                 RegistroGenetico* registroCompartido = nullptr);

    void procesarEvento(const sf::Event& evento);
    bool cerrarArbolGenetico() { return panelGenetica.cerrarArbol(); }
    bool arbolGeneticoAbierto() const { return panelGenetica.arbolAbierto(); }
    bool clicEnPanelGenetica(float x, float y) const
    {
        return panelGenetica.contieneTarjeta(x, y);
    }
    void limpiarSeleccionBichito()
    {
        idBichitoSeleccionado = -1;
        panelGenetica.cerrar();
    }
    bool seleccionarBichitoParaEstadisticas(int id);
    bool abrirArbolGenetico(GenEstatico gen);
    void actualizar(float dt);
    void dibujar(sf::RenderTarget& destino, GestorRecursos& recursos,
                 bool mostrarGrafoComida = true,
                 const std::vector<int>& bichitosResaltados = {});

    void agregarComida(float x, float y, int prioridad = 1, int puntosVida = 30,
                       OrigenComida origen = OrigenComida::Pool);
    void cargarEscenarioCompetencia(int nAgentes = -1);
    void cargarEscenarioReproduccion();
    void cargarSimulacionGeneral();

    void setPausa(bool p) { pausado = p; }
    bool estaPausado() const { return pausado; }

    void setVelocidad(float v);
    float getVelocidad() const { return velocidadSim; }

    void setPrioridadComida(int p);
    int getPrioridadComida() const { return prioridadComida; }

    void setAgentesCompetencia(int n) { if (n >= 1) agentesCompetencia = n; }
    void setBichitosIniciales(int n) { if (n >= 1 && n <= 300) bichitosIniciales = n; }
    void setDuracionEstacion(float segundos)
    {
        if (segundos > 0.0f)
        {
            tiempoCambioEstacion = segundos;
            duracionEstacionBase = segundos;
        }
    }

    void agregarBichito(GenEstatico gen = GenEstatico::NINGUNO);
    void agregarBichitoHistoria(GenHistoria gen);
    void agregarBichitoHistoria(const BichitoGuardado& bichito);
    bool tieneGenRegistrado(GenEstatico gen) const;
    void quitarBichito();

    // Integración Modo Historia
    void cargarColoniaHistoria(const std::vector<BichitoGuardado>& colonia,
                               const std::vector<TipoDesastre>& desastresPlaneta,
                               GenHistoria genNativo,
                               int capacidadMaxima,
                               const ClimaPlaneta& clima = ClimaPlaneta::porDefecto(),
                               const std::string& nombrePlaneta = "");
    std::vector<BichitoGuardado> exportarColoniaHistoria() const;
    std::vector<BichitoGuardado> extraerBichitosParaNave(int maximo);
    bool actualizarMutacionesHistoria(float dt, EstadoHistoria& historia, std::string& genNuevoNombre);
    int buscarBichito(float x, float y, float radio = 20.0f) const;
    float calcularFuelConversion(const std::vector<int>& ids) const;
    float convertirBichitosAFuel(const std::vector<int>& ids);
    bool sacrificarBichito(int id);

    ResultadoDesastre activarDesastre(TipoDesastre tipo);
    MotorDesastres& getMotorDesastres() { return motorDesastres; }
    std::string getResumenUltimoDesastre() const { return motorDesastres.getResumenUltimoDesastre(); }

    ModoSimulacion getModo() const { return modoActual; }
    Estacion getEstacionActual() { return estaciones.obtener_actual(); }
    int getNumBichitos() const { return poblacion.longitud(); }
    int getNumComidas() const { return comidasActivas.longitud(); }
    int getCapacidadPoblacion() const { return poblacion.capacidad(); }
    int getMuertesHambre() const { return muertesHambre; }
    int getMuertesVejez() const { return muertesVejez; }
};

#endif