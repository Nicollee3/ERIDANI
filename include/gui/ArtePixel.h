/*
 * @file ArtePixel.h
 * @brief Generador y caché de sprites Pixel Art nítidos (sin suavizado) para el Modo Historia.
 * @details Dibuja los 8 planetas, La Tierra, la nave, el astronauta, los bichitos y los obstáculos
 *          galácticos en sf::Image píxel a píxel. Si existe un PNG en assets/textures/historia/,
 *          se carga en su lugar automáticamente.
 */

#ifndef GUI_ARTE_PIXEL_H
#define GUI_ARTE_PIXEL_H

#include <SFML/Graphics.hpp>
#include <array>
#include <map>
#include <string>
#include "Grafo.h"

class ArtePixel
{
public:
    ArtePixel() = default;
    ArtePixel(const ArtePixel&) = delete;
    ArtePixel& operator=(const ArtePixel&) = delete;

    const sf::Texture& planeta(int id);
    const sf::Texture& tierra();
    const sf::Texture& nave();
    const sf::Texture& astronauta();
    const sf::Texture& bichito();
    const sf::Texture& obstaculo(ObstaculoRuta obs);

private:
    const sf::Texture& obtenerOCrear(const std::string& clave, const std::string& rutaPng,
                                     sf::Image (*generador)());

    std::map<std::string, sf::Texture> cache_;
};

#endif
