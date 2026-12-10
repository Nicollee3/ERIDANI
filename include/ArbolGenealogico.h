/**
 * @file ArbolGenealogico.h
 * @brief Árbol N-ario genealógico por gen estático e índice global de linajes.
 * @details Modela el linaje evolutivo de cada gen estático mediante nodos con
 *          número arbitrario de hijos almacenados en ArregloDinamico y un
 *          Diccionario hash interno que permite registro y búsqueda en O(1) promedio.
 */

#ifndef ARBOL_GENEALOGICO_H
#define ARBOL_GENEALOGICO_H

#include "ArregloDinamico.h"
#include "Diccionario.h"
#include "Genoma.h"

/**
 * @struct NodoGenealogico
 * @brief Nodo de un árbol N-ario que representa a un portador de un gen estático.
 */
struct NodoGenealogico
{
    int idBichito;
    int idPadreRama;
    int idProgenitor;
    int idOtroProgenitor;
    int generacion;
    int profundidad;
    bool estadoVida;
    bool porMitosis;
    bool mutacionFundadora;
    GenesVariables genesVariables;
    NodoGenealogico* ramaPadre;
    int hojas;
    ArregloDinamico<NodoGenealogico*> hijos;

    /**
     * @brief Construye un nodo genealógico con los metadatos del individuo.
     */
    NodoGenealogico(int id, int padreRama, int progenitor, int otroProgenitor,
                    int gen, int profundidadNodo, bool mitosis,
                    bool origenMutacion, const GenesVariables& genes)
        : idBichito(id), idPadreRama(padreRama), idProgenitor(progenitor),
          idOtroProgenitor(otroProgenitor), generacion(gen),
          profundidad(profundidadNodo), estadoVida(true), porMitosis(mitosis),
          mutacionFundadora(origenMutacion), genesVariables(genes),
          ramaPadre(nullptr), hojas(1), hijos(2) {}
};

/**
 * @class ArbolLinajeGen
 * @brief Árbol N-ario que rastrea todos los portadores históricos de un gen estático.
 */
class ArbolLinajeGen
{
public:
    /**
     * @brief Construye un árbol de linaje asociado a un gen estático específico.
     * @param gen Gen estático a rastrear.
     */
    explicit ArbolLinajeGen(GenEstatico gen);

    /**
     * @brief Destructor que libera recursivamente todas las ramas del árbol.
     */
    ~ArbolLinajeGen();

    ArbolLinajeGen(const ArbolLinajeGen&) = delete;
    ArbolLinajeGen& operator=(const ArbolLinajeGen&) = delete;

    /**
     * @brief Registra un nuevo portador enlazándolo a su progenitor o como fundador.
     */
    void registrarPortador(int id, int idPadre, int idMadre, int generacion,
                           bool porMitosis, const GenesVariables& genes,
                           bool permitirFundadorAdicional = false);

    /**
     * @brief Marca como fallecido al nodo asociado al identificador indicado en O(1) promedio.
     * @param id Identificador único del bichito.
     */
    void registrarMuerte(int id);

    /**
     * @brief Destruye todos los nodos y reinicia el árbol de linaje.
     */
    void limpiar();

    /**
     * @brief Busca un nodo por identificador de bichito en O(1) promedio.
     * @param id Identificador del bichito.
     * @param nodo Puntero de salida al nodo encontrado.
     * @return true si el portador existe en el árbol.
     */
    bool buscar(int id, NodoGenealogico*& nodo) const;

    /** @brief Retorna la cantidad de raíces fundadoras registradas. */
    int cantidadFundadores() const { return fundadores.longitud(); }

    /** @brief Obtiene el nodo fundador en el índice indicado. */
    NodoGenealogico* fundador(int indice) { return fundadores.obtenerRef(indice); }

    /** @brief Retorna el total histórico de portadores registrados en el árbol. */
    int cantidadPortadores() const { return nodos.getElementos(); }

    /** @brief Devuelve el gen estático rastreado por este árbol. */
    GenEstatico genRastreado() const { return gen; }

    /**
     * @brief Indica si el gen ya tiene fundador y bloquea nuevas mutaciones espontáneas.
     * @details Se mantiene bloqueada la mutación mientras exista algún fundador,
     *          incluso si todos sus portadores han fallecido.
     */
    bool estaBloqueado() const { return fundadores.longitud() > 0; }

private:
    static void destruirRama(NodoGenealogico* nodo);
    GenEstatico gen;
    ArregloDinamico<NodoGenealogico*> fundadores;
    Diccionario<NodoGenealogico*> nodos;
};

/**
 * @class RegistroGenetico
 * @brief Bosque de árboles N-arios que gestiona simultáneamente los 6 genes estáticos.
 */
class RegistroGenetico
{
public:
    /** @brief Inicializa un ArbolLinajeGen independiente para cada gen estático. */
    RegistroGenetico();

    /** @brief Retorna referencia mutable al árbol de linaje del gen indicado. */
    ArbolLinajeGen& arbol(GenEstatico gen);

    /** @brief Retorna referencia constante al árbol de linaje del gen indicado. */
    const ArbolLinajeGen& arbol(GenEstatico gen) const;

    /** @brief Registra un bichito en los árboles correspondientes a sus genes estáticos. */
    void registrarBichito(int id, int idPadre, int idMadre, int generacion,
                          bool porMitosis, const Genoma& genoma,
                          bool permitirFundadorAdicional = false);

    /** @brief Verifica si el gen aún puede originarse por mutación natural. */
    bool puedeMutar(GenEstatico gen) const;

    /** @brief Registra el fallecimiento de un bichito en todos los árboles donde figure. */
    void registrarMuerte(int id);

    /** @brief Vacía todos los árboles genealógicos del registro. */
    void limpiar();

private:
    ArbolLinajeGen inmunidad;
    ArbolLinajeGen canibalismo;
    ArbolLinajeGen vampirismo;
    ArbolLinajeGen teletransporte;
    ArbolLinajeGen inmortal;
    ArbolLinajeGen mitosis;
    ArbolLinajeGen* buscarArbol(GenEstatico gen);
    const ArbolLinajeGen* buscarArbol(GenEstatico gen) const;
};

#endif
