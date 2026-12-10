/**
 * @file PanelGenetica.h
 * @brief Visor interactivo de ficha genética y árbol N-ario genealógico con zoom y paneo.
 */

#ifndef GUI_PANEL_GENETICA_H
#define GUI_PANEL_GENETICA_H

#include "ArbolGenealogico.h"
#include "Bichito.h"
#include <SFML/Graphics.hpp>

class GestorRecursos;

class PanelGenetica
{
public:
    PanelGenetica();
    void seleccionar(const Bichito& bichito);
    void actualizarSeleccion(const Bichito& bichito);
    void marcarFallecido(int id);
    bool abrirArbol(GenEstatico gen, RegistroGenetico& registro);
    void cerrar();
    bool cerrarArbol();
    bool arbolAbierto() const { return arbolActivo; }
    bool contieneTarjeta(float x, float y) const
    {
        return visible && x >= 14.0f && x <= 404.0f && y >= 14.0f && y <= 183.0f;
    }
    bool procesarEvento(const sf::Event& evento, RegistroGenetico& registro);
    void dibujar(sf::RenderTarget& destino, GestorRecursos& recursos,
                 RegistroGenetico& registro);

private:
    bool visible;
    bool arbolActivo;
    int idSeleccionado;
    int generacion;
    bool vivo;
    float vida;
    float edad;
    Genoma genoma;
    EstadoBichito estado;
    GenEstatico genMostrado;
    int indiceFundador;
    float zoom;
    sf::Vector2f desplazamiento;
    bool arrastrando;
    sf::Vector2f ultimoMouse;

    void dibujarTarjeta(sf::RenderTarget& destino, GestorRecursos& recursos);
    void dibujarArbol(sf::RenderTarget& destino, GestorRecursos& recursos,
                      RegistroGenetico& registro);
};

#endif
