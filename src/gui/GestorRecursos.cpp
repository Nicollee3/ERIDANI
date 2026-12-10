/**
 * @file GestorRecursos.cpp
 * @brief Implementación del gestor de fuentes, texturas y generación procedural de sprites pixel art.
 * @details Genera en memoria las texturas de terreno por planeta, sprites de bichitos y comidas.
 */
#include "gui/GestorRecursos.h"
#include "gui/Config.h"
#include <cmath>
#include <filesystem>
#include <iostream>

namespace
{
    std::string rutaDe(const std::string& clave)
    {
        return Config::RUTA_TEXTURAS + clave + ".png";
    }

    sf::Color oscurecer(sf::Color c, float factor)
    {
        return sf::Color(static_cast<sf::Uint8>(c.r * factor),
                         static_cast<sf::Uint8>(c.g * factor),
                         static_cast<sf::Uint8>(c.b * factor), c.a);
    }

    unsigned int hashPixel(int x, int y, int seed)
    {
        unsigned int h = static_cast<unsigned int>(x * 374761393 + y * 668265263 + seed * 1442695041);
        h = (h ^ (h >> 13)) * 1274126177u;
        return h ^ (h >> 16);
    }

    // Sprite 16x16 de bichito pixel art en blanco/gris claro para que setColor() lo tiña por gen
    sf::Image crearSpriteBichitoPixel()
    {
        static const char* MAPA[16] = {
            "....B......B....",
            ".....B....B.....",
            ".....BBBBBB.....",
            "...BBHHWWWWBB...",
            "..BHHWWWWWWWWB..",
            ".BHWWWWWWWWWWWB.",
            ".BWWWEWWWWWEWWB.",
            ".BWWWEWWWWWEWWB.",
            ".BWWWWWWWWWWWWB.",
            ".BWWSSSSSSSSWWB.",
            "..BSSSSSSSSSSB..",
            "...BBSSSSSSBB...",
            "....B.BBBB.B....",
            "....B......B....",
            "................",
            "................"
        };
        sf::Image img;
        img.create(16, 16, sf::Color::Transparent);
        for (unsigned y = 0; y < 16; ++y)
        {
            for (unsigned x = 0; x < 16; ++x)
            {
                const char c = MAPA[y][x];
                if (c == 'B') img.setPixel(x, y, sf::Color(30, 36, 48, 255));
                else if (c == 'H') img.setPixel(x, y, sf::Color(255, 255, 255, 255));
                else if (c == 'W') img.setPixel(x, y, sf::Color(232, 238, 245, 255));
                else if (c == 'S') img.setPixel(x, y, sf::Color(186, 198, 212, 255));
                else if (c == 'E') img.setPixel(x, y, sf::Color(18, 22, 32, 255));
            }
        }
        return img;
    }

    // Sprites 8x8 pixel art para las 3 comidas (cristal dorado, baya esmeralda, espora cósmica)
    sf::Image crearSpriteComidaPixel(int prioridad)
    {
        static const char* CRISTAL[8] = {
            "...BB...",
            "..BHHB..",
            ".BHWWWB.",
            "BHWWWWWB",
            "BWWWWWDB",
            ".BWWWDB.",
            "..BDDB..",
            "...BB..."
        };
        static const char* BAYA[8] = {
            "...GG...",
            "..BGGB..",
            ".BHHWWB.",
            "BHWWWWWB",
            "BWWWWWWB",
            "BWWWWWDB",
            ".BDDDDB.",
            "..BBBB.."
        };
        static const char* ESPORA[8] = {
            "..BBBB..",
            ".BHHWWB.",
            "BHWWWWWB",
            "BWWWWWDB",
            ".BBBBBB.",
            "..BSSB..",
            "..BSSB..",
            "..BBBB.."
        };

        sf::Image img;
        img.create(8, 8, sf::Color::Transparent);
        const char* const* mapa = (prioridad == 1) ? CRISTAL : (prioridad == 2 ? BAYA : ESPORA);

        const sf::Color cB = sf::Color(24, 28, 38);
        const sf::Color cH = (prioridad == 1) ? sf::Color(255, 252, 200)
                           : (prioridad == 2) ? sf::Color(195, 255, 195)
                                              : sf::Color(235, 195, 155);
        const sf::Color cW = (prioridad == 1) ? sf::Color(255, 215, 50)
                           : (prioridad == 2) ? sf::Color(85, 215, 105)
                                              : sf::Color(175, 125, 82);
        const sf::Color cD = (prioridad == 1) ? sf::Color(205, 138, 22)
                           : (prioridad == 2) ? sf::Color(42, 145, 68)
                                              : sf::Color(115, 78, 48);
        const sf::Color cG = sf::Color(130, 245, 150);
        const sf::Color cS = sf::Color(225, 205, 178);

        for (unsigned y = 0; y < 8; ++y)
        {
            for (unsigned x = 0; x < 8; ++x)
            {
                const char ch = mapa[y][x];
                if (ch == 'B') img.setPixel(x, y, cB);
                else if (ch == 'H') img.setPixel(x, y, cH);
                else if (ch == 'W') img.setPixel(x, y, cW);
                else if (ch == 'D') img.setPixel(x, y, cD);
                else if (ch == 'G') img.setPixel(x, y, cG);
                else if (ch == 'S') img.setPixel(x, y, cS);
            }
        }
        return img;
    }

    // Textura sutil 250x180 (escalada 4x a 1000x720) de relieve planetario en pixel art
    // Diseñada con bajo contraste para embellecer el fondo SIN distraer de bichitos ni comida.
    sf::Image crearTexturaTerrenoPlaneta(int tipo)
    {
        constexpr unsigned W = 250;
        constexpr unsigned H = 180;
        sf::Image img;
        img.create(W, H, sf::Color::Transparent);

        auto poner = [&](int x, int y, sf::Color c) {
            if (x >= 0 && y >= 0 && x < static_cast<int>(W) && y < static_cast<int>(H))
                img.setPixel(static_cast<unsigned>(x), static_cast<unsigned>(y), c);
        };

        for (unsigned y = 0; y < H; ++y)
        {
            for (unsigned x = 0; x < W; ++x)
            {
                const int ix = static_cast<int>(x);
                const int iy = static_cast<int>(y);
                const unsigned int h = hashPixel(ix, iy, tipo * 37 + 11);
                const float n = std::sin(x * 0.08f + tipo) * std::cos(y * 0.08f - tipo * 0.5f)
                              + std::sin((x + y) * 0.045f) * 0.5f;

                switch (tipo)
                {
                case 0: // Terra Nova / Sandbox: parches sutiles de musgo y piedritas
                    if (n > 0.65f && ((x + y) % 2 == 0))
                        poner(ix, iy, sf::Color(115, 210, 145, 22));
                    else if (n < -0.65f && ((x + y) % 2 == 0))
                        poner(ix, iy, sf::Color(10, 22, 18, 28));
                    else if ((h % 190) == 0)
                        poner(ix, iy, sf::Color(180, 240, 200, 32));
                    break;

                case 1: // Tau Ceti: polvo mineral y cráteres rocosos sutiles
                    if (n > 0.55f && ((x + y) % 2 == 0))
                        poner(ix, iy, sf::Color(220, 155, 105, 24));
                    else if ((h % 150) == 0)
                        poner(ix, iy, sf::Color(70, 42, 28, 36));
                    break;

                case 2: // Thalassa: ondulaciones suaves de océano pixel art
                {
                    const float ola = std::sin(y * 0.24f + std::sin(x * 0.09f) * 2.2f);
                    if (ola > 0.86f)
                        poner(ix, iy, sf::Color(125, 230, 255, 28));
                    else if (ola < -0.82f)
                        poner(ix, iy, sf::Color(8, 32, 62, 32));
                    break;
                }

                case 3: // Astra Tauri: dunas de arena solar en bandas diagonales
                {
                    const float duna = std::sin((x * 0.07f + y * 0.16f) + std::sin(x * 0.04f) * 1.6f);
                    if (duna > 0.78f)
                        poner(ix, iy, sf::Color(255, 205, 115, 26));
                    else if (duna < -0.78f)
                        poner(ix, iy, sf::Color(92, 46, 18, 28));
                    break;
                }

                case 4: // Ignis Draconis: losas de basalto con finas vetas tenues de brasa
                {
                    const float veta = std::sin(x * 0.11f + std::cos(y * 0.13f) * 2.5f);
                    if (std::abs(veta) < 0.045f)
                        poner(ix, iy, sf::Color(255, 110, 42, 42));
                    else if ((h % 120) == 0)
                        poner(ix, iy, sf::Color(20, 12, 16, 36));
                    break;
                }

                case 5: // Cryos Borealis: facetas de hielo y destellos de escarcha
                {
                    const float hielo = std::sin(x * 0.12f - y * 0.12f) + std::cos((x + y) * 0.08f);
                    if (hielo > 1.35f)
                        poner(ix, iy, sf::Color(195, 245, 255, 30));
                    else if ((h % 180) == 0)
                        poner(ix, iy, sf::Color(235, 252, 255, 45));
                    break;
                }

                case 6: // Aetheris: terrazas de basalto violeta y polvo cristalino
                    if (n > 0.62f && ((x + y) % 2 == 0))
                        poner(ix, iy, sf::Color(195, 140, 255, 24));
                    else if ((h % 175) == 0)
                        poner(ix, iy, sf::Color(235, 200, 255, 42));
                    break;

                case 7: // Eridani IX: obsidiana con finas filigranas doradas astrofágicas
                {
                    const float fil = std::sin(x * 0.09f + std::sin(y * 0.11f) * 2.4f);
                    if (std::abs(fil) < 0.038f)
                        poner(ix, iy, sf::Color(255, 220, 85, 38));
                    else if ((h % 160) == 0)
                        poner(ix, iy, sf::Color(14, 10, 26, 38));
                    break;
                }
                }
            }
        }

        // Cráteres pixel art sutiles extra para Tau Ceti (1) y Terra Nova (0)
        if (tipo == 1 || tipo == 0)
        {
            const int cant = (tipo == 1) ? 9 : 5;
            for (int c = 0; c < cant; ++c)
            {
                const int cx = 24 + static_cast<int>(hashPixel(c, 1, tipo) % (W - 48));
                const int cy = 22 + static_cast<int>(hashPixel(c, 2, tipo) % (H - 44));
                const int r = 6 + static_cast<int>(hashPixel(c, 3, tipo) % 7);
                for (int dy = -r; dy <= r; ++dy)
                {
                    for (int dx = -r; dx <= r; ++dx)
                    {
                        const int d2 = dx * dx + dy * dy;
                        if (d2 <= r * r && d2 >= (r - 1) * (r - 1))
                        {
                            const bool luz = (dx + dy < 0);
                            poner(cx + dx, cy + dy,
                                  luz ? sf::Color(225, 210, 190, 24) : sf::Color(14, 18, 26, 34));
                        }
                    }
                }
            }
        }

        return img;
    }

    // Crea la imagen de reemplazo en memoria (sf::Image = matriz de píxeles en la RAM).
    sf::Image crearImagenReemplazo(sf::Vector2u tam, sf::Color color, Forma forma)
    {
        if (tam.x == 0) tam.x = 1;
        if (tam.y == 0) tam.y = 1;

        sf::Image img;
        img.create(tam.x, tam.y, forma == Forma::Circulo ? sf::Color::Transparent : color);
        const sf::Color borde = oscurecer(color, 0.55f);

        if (forma == Forma::Rectangulo)
        {
            for (unsigned x = 0; x < tam.x; ++x)
                for (unsigned y = 0; y < tam.y; ++y)
                    if (x == 0 || y == 0 || x == tam.x - 1 || y == tam.y - 1)
                        img.setPixel(x, y, borde);
        }
        else if (forma == Forma::Circulo)
        {
            const float cx = tam.x / 2.0f;
            const float cy = tam.y / 2.0f;
            const float radio = std::min(tam.x, tam.y) / 2.0f;
            for (unsigned x = 0; x < tam.x; ++x)
            {
                for (unsigned y = 0; y < tam.y; ++y)
                {
                    const float dx = x + 0.5f - cx;
                    const float dy = y + 0.5f - cy;
                    const float d = std::sqrt(dx * dx + dy * dy);
                    if (d <= radio)
                        img.setPixel(x, y, d > radio - 1.2f ? borde : color);
                }
            }
        }
        return img;
    }
}

GestorRecursos::GestorRecursos()
{
    if (!fuente_.loadFromFile(Config::RUTA_FUENTE))
    {
        std::cerr << "[GestorRecursos] No se encontro la fuente '" << Config::RUTA_FUENTE
                  << "'. Probando con la de respaldo...\n";
        if (!fuente_.loadFromFile(Config::RUTA_FUENTE_RESPALDO))
            std::cerr << "[GestorRecursos] Tampoco hay fuente de respaldo: no se vera texto.\n";
    }
    // Sin suavizado: las letras de pixel art se ven nítidas.
    fuente_.setSmooth(false);
}

const sf::Texture& GestorRecursos::textura(const std::string& clave, sf::Vector2u tamPorDefecto,
                                           sf::Color colorPorDefecto, Forma formaPorDefecto)
{
    auto it = texturas_.find(clave);
    if (it != texturas_.end())
        return it->second;

    sf::Texture& tex = texturas_[clave]; // se crea vacía y luego la rellenamos
    const std::string ruta = rutaDe(clave);

    if (std::filesystem::exists(ruta) && tex.loadFromFile(ruta))
    {
        // PNG del usuario cargado correctamente.
    }
    else if (clave == "entidades/bichito")
    {
        tex.loadFromImage(crearSpriteBichitoPixel());
    }
    else if (clave == "entidades/comida_1")
    {
        tex.loadFromImage(crearSpriteComidaPixel(1));
    }
    else if (clave == "entidades/comida_2")
    {
        tex.loadFromImage(crearSpriteComidaPixel(2));
    }
    else if (clave == "entidades/comida_3")
    {
        tex.loadFromImage(crearSpriteComidaPixel(3));
    }
    else if (clave.rfind("terreno/planeta_", 0) == 0)
    {
        const int idx = std::atoi(clave.substr(16).c_str());
        tex.loadFromImage(crearTexturaTerrenoPlaneta(idx));
    }
    else
    {
        tex.loadFromImage(crearImagenReemplazo(tamPorDefecto, colorPorDefecto, formaPorDefecto));
    }

    tex.setSmooth(false); // al ampliar, se ven los píxeles cuadrados (nearest neighbour)
    return tex;
}

void GestorRecursos::dibujarFondo(sf::RenderTarget& destino, const std::string& clave,
                                  sf::Vector2u tamPorDefecto, sf::Color colorPorDefecto,
                                  sf::Vector2f posicion, sf::Vector2f area)
{
    const sf::Texture& tex = textura(clave, tamPorDefecto, colorPorDefecto, Forma::Plano);
    const sf::Vector2u t = tex.getSize();

    sf::Sprite sprite(tex);
    sprite.setScale(area.x / static_cast<float>(t.x), area.y / static_cast<float>(t.y));
    sprite.setPosition(posicion);
    destino.draw(sprite);
}

void GestorRecursos::recargar()
{
    for (auto& par : texturas_)
    {
        const std::string ruta = rutaDe(par.first);
        if (std::filesystem::exists(ruta) && par.second.loadFromFile(ruta))
            par.second.setSmooth(false);
    }
    std::cout << "[GestorRecursos] Texturas recargadas.\n";
}
