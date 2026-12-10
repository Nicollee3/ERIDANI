/**
 * @file ArtePixel.cpp
 * @brief Implementación de utilidades de dibujo procedural en pixel art para ERIDANI.
 * @details Dibuja planetas, nave espacial Bio-Arca, hologramas y decoraciones de cabina.
 */
#include "gui/ArtePixel.h"
#include "gui/Config.h"
#include <algorithm>
#include <cmath>
#include <filesystem>

namespace
{
    unsigned int hash2D(int x, int y, int seed)
    {
        unsigned int h = static_cast<unsigned int>(x * 374761393 + y * 668265263 + seed * 1442695041);
        h = (h ^ (h >> 13)) * 1274126177u;
        return h ^ (h >> 16);
    }

    float ruidoSuave(float x, float y, int seed)
    {
        const int x0 = static_cast<int>(std::floor(x));
        const int y0 = static_cast<int>(std::floor(y));
        const float fx = x - static_cast<float>(x0);
        const float fy = y - static_cast<float>(y0);

        auto val = [seed](int ix, int iy) {
            return static_cast<float>(hash2D(ix, iy, seed) & 0xFFFF) / 65535.0f;
        };

        const float a = val(x0, y0);
        const float b = val(x0 + 1, y0);
        const float c = val(x0, y0 + 1);
        const float d = val(x0 + 1, y0 + 1);

        const float u = fx * fx * (3.0f - 2.0f * fx);
        const float v = fy * fy * (3.0f - 2.0f * fy);
        return (a * (1.0f - u) + b * u) * (1.0f - v) + (c * (1.0f - u) + d * u) * v;
    }

    sf::Color mezclar(sf::Color a, sf::Color b, float t)
    {
        t = std::clamp(t, 0.0f, 1.0f);
        return sf::Color(
            static_cast<sf::Uint8>(a.r + (b.r - a.r) * t),
            static_cast<sf::Uint8>(a.g + (b.g - a.g) * t),
            static_cast<sf::Uint8>(a.b + (b.b - a.b) * t),
            static_cast<sf::Uint8>(a.a + (b.a - a.a) * t));
    }

    sf::Color iluminar(sf::Color c, float factor)
    {
        return sf::Color(
            static_cast<sf::Uint8>(std::clamp(c.r * factor, 0.0f, 255.0f)),
            static_cast<sf::Uint8>(std::clamp(c.g * factor, 0.0f, 255.0f)),
            static_cast<sf::Uint8>(std::clamp(c.b * factor, 0.0f, 255.0f)),
            c.a);
    }

    void ponerPixelSeguro(sf::Image& img, int x, int y, sf::Color c)
    {
        if (x >= 0 && y >= 0 &&
            x < static_cast<int>(img.getSize().x) &&
            y < static_cast<int>(img.getSize().y))
        {
            img.setPixel(static_cast<unsigned int>(x), static_cast<unsigned int>(y), c);
        }
    }

    sf::Image generarPlaneta(int tipo)
    {
        // 40x40 para permitir anillos en planetas con anillos
        constexpr int W = 40;
        constexpr int H = 40;
        constexpr float CX = 19.5f;
        constexpr float CY = 19.5f;
        constexpr float R = 13.5f;

        sf::Image img;
        img.create(W, H, sf::Color::Transparent);

        const bool tieneAnillos = (tipo == 3 || tipo == 6);
        const sf::Color colorAnillo = (tipo == 3) ? sf::Color(245, 200, 115, 210)
                                                  : sf::Color(175, 130, 255, 220);

        // Parte trasera de los anillos
        if (tieneAnillos)
        {
            for (int y = 0; y < H; ++y)
            {
                for (int x = 0; x < W; ++x)
                {
                    const float dx = x - CX;
                    const float dy = y - CY;
                    const float rx = dx * 0.92f + dy * 0.38f;
                    const float ry = (-dx * 0.38f + dy * 0.92f) * 3.1f;
                    const float d = std::sqrt(rx * rx + ry * ry);
                    if (d >= 15.2f && d <= 19.2f && ry < 0.0f)
                    {
                        const float band = (static_cast<int>(d) % 2 == 0) ? 1.0f : 0.72f;
                        ponerPixelSeguro(img, x, y, iluminar(colorAnillo, band));
                    }
                }
            }
        }

        // Esfera del planeta con sombreado pixel-art en bandas (dithering discreto)
        for (int y = 0; y < H; ++y)
        {
            for (int x = 0; x < W; ++x)
            {
                const float dx = x - CX;
                const float dy = y - CY;
                const float dist = std::sqrt(dx * dx + dy * dy);
                if (dist > R)
                    continue;

                const float nx = dx / R;
                const float ny = dy / R;
                const float nz = std::sqrt(std::max(0.0f, 1.0f - nx * nx - ny * ny));
                // Luz desde arriba-izquierda
                float luz = nx * -0.55f + ny * -0.55f + nz * 0.78f;
                // Cuantizar luz en 4 tonos estilo pixel art
                float tono = 0.42f;
                if (luz > 0.72f) tono = 1.18f;
                else if (luz > 0.35f) tono = 0.95f;
                else if (luz > 0.02f) tono = 0.68f;

                const float n1 = ruidoSuave(x * 0.22f, y * 0.22f, tipo * 17 + 3);
                const float n2 = ruidoSuave(x * 0.45f, y * 0.45f, tipo * 31 + 9);

                sf::Color base(120, 120, 120);
                bool emisivo = false;

                switch (tipo)
                {
                case 0: // Terra Nova (océano + continentes verdes + nubes)
                    if (n1 > 0.52f)
                        base = (n2 > 0.65f) ? sf::Color(85, 195, 105) : sf::Color(55, 160, 88);
                    else
                        base = (n2 > 0.5f) ? sf::Color(42, 130, 210) : sf::Color(30, 98, 185);
                    if (n2 > 0.78f && std::abs(ny) < 0.75f)
                        base = sf::Color(235, 248, 255);
                    break;

                case 1: // Tau Ceti e (rocoso cobre con cráteres)
                    base = (n1 > 0.55f) ? sf::Color(205, 135, 85) : sf::Color(168, 98, 62);
                    if ((dx - 3.0f) * (dx - 3.0f) + (dy + 2.0f) * (dy + 2.0f) < 9.0f ||
                        (dx + 5.0f) * (dx + 5.0f) + (dy - 4.0f) * (dy - 4.0f) < 6.5f)
                        base = sf::Color(115, 62, 42);
                    break;

                case 2: // Kepler-186f (oceánico turquesa con bandas de tormenta)
                {
                    const float banda = std::sin(y * 0.55f + n1 * 3.5f);
                    base = (banda > 0.35f) ? sf::Color(90, 215, 235)
                         : (banda > -0.35f) ? sf::Color(32, 145, 200)
                                            : sf::Color(22, 88, 165);
                    if (n2 > 0.80f) base = sf::Color(225, 250, 255);
                    break;
                }

                case 3: // Astra Tauri (desierto solar dorado/naranja)
                {
                    const float banda = std::sin(y * 0.45f + n1 * 2.0f);
                    base = (banda > 0.2f) ? sf::Color(245, 175, 72) : sf::Color(210, 118, 48);
                    if (n2 > 0.74f) base = sf::Color(255, 220, 125);
                    break;
                }

                case 4: // Gliese 667 Cc (volcánico con venas de lava)
                    base = (n1 > 0.45f) ? sf::Color(68, 52, 58) : sf::Color(44, 34, 40);
                    if (std::abs(n2 - 0.5f) < 0.065f)
                    {
                        base = (n1 > 0.5f) ? sf::Color(255, 190, 45) : sf::Color(245, 85, 32);
                        emisivo = true;
                    }
                    break;

                case 5: // Proxima b (helado cian con auroras)
                    base = (n1 > 0.5f) ? sf::Color(165, 235, 255) : sf::Color(95, 175, 230);
                    if (std::abs(ny) > 0.65f)
                        base = sf::Color(235, 250, 255);
                    else if (n2 > 0.76f)
                    {
                        base = sf::Color(115, 255, 225);
                        emisivo = true;
                    }
                    break;

                case 6: // Vega Prime (púrpura/índigo gravitacional)
                {
                    const float banda = std::sin(y * 0.6f + n1 * 2.2f);
                    base = (banda > 0.25f) ? sf::Color(165, 105, 245)
                         : (banda > -0.35f) ? sf::Color(112, 68, 195)
                                            : sf::Color(70, 42, 145);
                    if (n2 > 0.78f)
                    {
                        base = sf::Color(225, 170, 255);
                        emisivo = true;
                    }
                    break;
                }

                case 7: // Eridani IX (obsidiana + venas doradas astrofágicas)
                    base = (n1 > 0.5f) ? sf::Color(55, 48, 72) : sf::Color(35, 30, 52);
                    if (std::abs(n2 - 0.52f) < 0.075f || (n1 > 0.78f))
                    {
                        base = sf::Color(255, 225, 78);
                        emisivo = true;
                    }
                    break;

                case 8: // La Tierra (victoria!)
                default:
                    if (std::abs(ny) > 0.80f)
                        base = sf::Color(242, 250, 255);
                    else if (n1 > 0.50f)
                        base = (n2 > 0.6f) ? sf::Color(75, 195, 95) : sf::Color(52, 155, 78);
                    else
                        base = sf::Color(35, 125, 225);
                    if (n2 > 0.77f)
                        base = sf::Color(245, 252, 255);
                    break;
                }

                sf::Color finalColor = emisivo ? base : iluminar(base, tono);

                // Borde oscuro pixel-art nítido
                if (dist > R - 1.15f)
                    finalColor = iluminar(finalColor, 0.55f);

                ponerPixelSeguro(img, x, y, finalColor);
            }
        }

        // Parte delantera de los anillos
        if (tieneAnillos)
        {
            for (int y = 0; y < H; ++y)
            {
                for (int x = 0; x < W; ++x)
                {
                    const float dx = x - CX;
                    const float dy = y - CY;
                    const float rx = dx * 0.92f + dy * 0.38f;
                    const float ry = (-dx * 0.38f + dy * 0.92f) * 3.1f;
                    const float d = std::sqrt(rx * rx + ry * ry);
                    if (d >= 15.2f && d <= 19.2f && ry >= 0.0f)
                    {
                        const float band = (static_cast<int>(d) % 2 == 0) ? 1.1f : 0.82f;
                        ponerPixelSeguro(img, x, y, iluminar(colorAnillo, band));
                    }
                }
            }
        }

        return img;
    }

    sf::Image generarPlaneta0() { return generarPlaneta(0); }
    sf::Image generarPlaneta1() { return generarPlaneta(1); }
    sf::Image generarPlaneta2() { return generarPlaneta(2); }
    sf::Image generarPlaneta3() { return generarPlaneta(3); }
    sf::Image generarPlaneta4() { return generarPlaneta(4); }
    sf::Image generarPlaneta5() { return generarPlaneta(5); }
    sf::Image generarPlaneta6() { return generarPlaneta(6); }
    sf::Image generarPlaneta7() { return generarPlaneta(7); }
    sf::Image generarTierra()   { return generarPlaneta(8); }

    sf::Image generarNave()
    {
        // Sprite 24x14 de nave espacial estilo pixel-art apuntando a la derecha
        static const char* MAPA[14] = {
            "......BBBB..............",
            ".....BWWWWB.............",
            "....BWWWWWWBB...........",
            "..OOBWWWWWWWWBBB........",
            ".OOOBWWCCCCWWWWWBB......",
            "OOOOBWWCCCCWWWWWWWBB....",
            "OOOOBWWCCCCWWWWWWWWWBB..",
            "OOOOBWWCCCCWWWWWWWWWBB..",
            ".OOOBWWCCCCWWWWWWWBB....",
            "..OOBWWWWWWWWBBB........",
            "....BWWWWWWBB...........",
            ".....BWWWWB.............",
            "......BBBB..............",
            "........................"
        };

        sf::Image img;
        img.create(24, 14, sf::Color::Transparent);
        for (int y = 0; y < 14; ++y)
        {
            for (int x = 0; x < 24; ++x)
            {
                const char c = MAPA[y][x];
                sf::Color col = sf::Color::Transparent;
                if (c == 'B') col = sf::Color(48, 66, 98);
                else if (c == 'W') col = (y < 7) ? sf::Color(225, 240, 255) : sf::Color(175, 200, 228);
                else if (c == 'C') col = (y < 6) ? sf::Color(125, 245, 255) : sf::Color(55, 195, 225);
                else if (c == 'O') col = (x < 2) ? sf::Color(255, 235, 95) : sf::Color(255, 130, 45);
                if (col.a > 0)
                    ponerPixelSeguro(img, x, y, col);
            }
        }
        return img;
    }

    sf::Image generarAstronauta()
    {
        // Sprite 20x26 de astronauta en pixel art sosteniendo una cápsula bio-luminosa
        static const char* MAPA[26] = {
            "......BBBBBBBB......",
            ".....BWWWWWWWWB.....",
            "....BWWCCCCCCWWB....",
            "....BWCCCCCCCCWB....",
            "....BWCCGGGGCCWB....",
            "....BWCCCCCCCCWB....",
            "....BWWCCCCCCWWB....",
            ".....BWWWWWWWWB.....",
            "......BBBBBBBB......",
            "....BBBWWWWWWBBB....",
            "...BPPBWWWWWWBWWB...",
            "...BPPBWWAAWWBWWB...",
            "...BPPBWWWWWWBWWBB..",
            "...BPPBWWWWWWBWKGB..",
            "...BPPBWWWWWWBWKGB..",
            "...BPPBWWWWWWBWWBB..",
            "....BBBWWWWWWBBB....",
            "......BWWWWWWB......",
            "......BWWBBWWB......",
            "......BWWBBWWB......",
            "......BWWBBWWB......",
            "......BWWBBWWB......",
            ".....BDDD..DDDB.....",
            ".....BDDD..DDDB.....",
            ".....BBBB..BBBB.....",
            "...................."
        };

        sf::Image img;
        img.create(20, 26, sf::Color::Transparent);
        for (int y = 0; y < 26; ++y)
        {
            for (int x = 0; x < 20; ++x)
            {
                const char c = MAPA[y][x];
                sf::Color col = sf::Color::Transparent;
                if (c == 'B') col = sf::Color(32, 42, 64);
                else if (c == 'W') col = (x < 11) ? sf::Color(235, 244, 255) : sf::Color(190, 206, 228);
                else if (c == 'C') col = sf::Color(52, 180, 225);
                else if (c == 'G') col = sf::Color(175, 248, 255);
                else if (c == 'P') col = sf::Color(135, 152, 180);
                else if (c == 'A') col = sf::Color(255, 165, 65);
                else if (c == 'D') col = sf::Color(75, 92, 125);
                else if (c == 'K') col = sf::Color(80, 245, 185); // cápsula bio-luminosa
                if (col.a > 0)
                    ponerPixelSeguro(img, x, y, col);
            }
        }
        return img;
    }

    sf::Image generarBichito()
    {
        static const char* MAPA[16] = {
            "....B......B....",
            ".....B....B.....",
            ".....BBBBBB.....",
            "...BBWWWWWWBB...",
            "..BWWWWWWWWWWB..",
            ".BWWWWWWWWWWWWB.",
            ".BWWWEWWWWWEWWB.",
            ".BWWWEWWWWWEWWB.",
            ".BWWWWWWWWWWWWB.",
            ".BWWWWWWWWWWWWB.",
            "..BWWWWWWWWWWB..",
            "...BBWWWWWWBB...",
            "....B.BBBB.B....",
            "....B......B....",
            "................",
            "................"
        };

        sf::Image img;
        img.create(16, 16, sf::Color::Transparent);
        for (int y = 0; y < 16; ++y)
        {
            for (int x = 0; x < 16; ++x)
            {
                const char c = MAPA[y][x];
                if (c == 'B') ponerPixelSeguro(img, x, y, sf::Color(24, 34, 52));
                else if (c == 'W') ponerPixelSeguro(img, x, y, (y < 7) ? sf::Color(245, 252, 255) : sf::Color(195, 225, 245));
                else if (c == 'E') ponerPixelSeguro(img, x, y, sf::Color(18, 22, 32));
            }
        }
        return img;
    }

    sf::Image generarMeteoritos()
    {
        sf::Image img;
        img.create(24, 24, sf::Color::Transparent);
        auto roca = [&](int cx, int cy, int r) {
            for (int y = cy - r; y <= cy + r; ++y)
            {
                for (int x = cx - r; x <= cx + r; ++x)
                {
                    const int dx = x - cx;
                    const int dy = y - cy;
                    if (dx * dx + dy * dy <= r * r + ((x + y) % 2))
                    {
                        const bool borde = (dx * dx + dy * dy >= (r - 1) * (r - 1));
                        sf::Color c = borde ? sf::Color(92, 74, 66)
                                    : (dx + dy < 0 ? sf::Color(175, 148, 132) : sf::Color(132, 108, 96));
                        ponerPixelSeguro(img, x, y, c);
                    }
                }
            }
        };
        roca(8, 9, 4);
        roca(16, 14, 5);
        roca(10, 18, 3);
        roca(17, 6, 2);
        return img;
    }

    sf::Image generarAgujeroNegro()
    {
        sf::Image img;
        img.create(24, 24, sf::Color::Transparent);
        const float cx = 11.5f;
        const float cy = 11.5f;
        for (int y = 0; y < 24; ++y)
        {
            for (int x = 0; x < 24; ++x)
            {
                const float dx = x - cx;
                const float dy = y - cy;
                const float d = std::sqrt(dx * dx + dy * dy);
                const float rx = dx * 0.9f + dy * 0.42f;
                const float ry = (-dx * 0.42f + dy * 0.9f) * 2.5f;
                const float da = std::sqrt(rx * rx + ry * ry);

                if (da >= 5.5f && da <= 11.2f)
                {
                    sf::Color col = (da < 7.8f) ? sf::Color(255, 195, 75)
                                  : (da < 9.6f) ? sf::Color(235, 95, 45)
                                                : sf::Color(150, 55, 195);
                    ponerPixelSeguro(img, x, y, col);
                }
                if (d <= 6.2f)
                {
                    ponerPixelSeguro(img, x, y, (d > 5.0f) ? sf::Color(255, 145, 45) : sf::Color(8, 6, 16));
                }
            }
        }
        return img;
    }

    sf::Image generarNebulosa()
    {
        sf::Image img;
        img.create(24, 24, sf::Color::Transparent);
        for (int y = 0; y < 24; ++y)
        {
            for (int x = 0; x < 24; ++x)
            {
                const float dx = x - 11.5f;
                const float dy = y - 11.5f;
                const float d = std::sqrt(dx * dx + dy * dy);
                const float n = ruidoSuave(x * 0.35f, y * 0.35f, 99);
                if (d < 9.5f + (n - 0.5f) * 5.0f)
                {
                    sf::Color col = (d < 4.5f) ? sf::Color(225, 255, 105, 235)
                                  : (n > 0.5f) ? sf::Color(110, 235, 95, 200)
                                               : sf::Color(55, 175, 95, 165);
                    ponerPixelSeguro(img, x, y, col);
                }
            }
        }
        return img;
    }

    sf::Image generarTormentaSolar()
    {
        sf::Image img;
        img.create(24, 24, sf::Color::Transparent);
        for (int y = 0; y < 24; ++y)
        {
            for (int x = 0; x < 24; ++x)
            {
                const float dx = x - 11.5f;
                const float dy = y - 11.5f;
                const float d = std::sqrt(dx * dx + dy * dy);
                const float ang = std::atan2(dy, dx);
                const float rayo = 7.2f + std::sin(ang * 6.0f) * 3.4f;
                if (d <= rayo)
                {
                    sf::Color col = (d < 4.0f) ? sf::Color(255, 250, 175)
                                  : (d < 6.5f) ? sf::Color(255, 180, 45)
                                               : sf::Color(240, 85, 35);
                    ponerPixelSeguro(img, x, y, col);
                }
            }
        }
        return img;
    }
}

const sf::Texture& ArtePixel::obtenerOCrear(const std::string& clave, const std::string& rutaPng,
                                            sf::Image (*generador)())
{
    auto it = cache_.find(clave);
    if (it != cache_.end())
        return it->second;

    sf::Texture& tex = cache_[clave];
    const std::string rutaCompleta = Config::RUTA_TEXTURAS + rutaPng;
    if (std::filesystem::exists(rutaCompleta) && tex.loadFromFile(rutaCompleta))
    {
        tex.setSmooth(false);
        return tex;
    }

    tex.loadFromImage(generador());
    tex.setSmooth(false);
    return tex;
}

const sf::Texture& ArtePixel::planeta(int id)
{
    using Fn = sf::Image (*)();
    static constexpr Fn GENERADORES[8] = {
        generarPlaneta0, generarPlaneta1, generarPlaneta2, generarPlaneta3,
        generarPlaneta4, generarPlaneta5, generarPlaneta6, generarPlaneta7
    };
    const int idx = std::clamp(id, 0, 7);
    const std::string clave = "planeta_" + std::to_string(idx);
    return obtenerOCrear(clave, "historia/" + clave + ".png", GENERADORES[idx]);
}

const sf::Texture& ArtePixel::tierra()
{
    return obtenerOCrear("tierra", "historia/tierra.png", generarTierra);
}

const sf::Texture& ArtePixel::nave()
{
    return obtenerOCrear("nave", "historia/nave.png", generarNave);
}

const sf::Texture& ArtePixel::astronauta()
{
    return obtenerOCrear("astronauta", "historia/astronauta.png", generarAstronauta);
}

const sf::Texture& ArtePixel::bichito()
{
    return obtenerOCrear("bichito_pixel", "historia/bichito.png", generarBichito);
}

const sf::Texture& ArtePixel::obstaculo(ObstaculoRuta obs)
{
    switch (obs)
    {
    case ObstaculoRuta::Meteoritos:
        return obtenerOCrear("obs_meteoritos", "historia/obs_meteoritos.png", generarMeteoritos);
    case ObstaculoRuta::AgujeroNegro:
        return obtenerOCrear("obs_agujero", "historia/obs_agujero.png", generarAgujeroNegro);
    case ObstaculoRuta::NebulosaRadiacion:
        return obtenerOCrear("obs_nebulosa", "historia/obs_nebulosa.png", generarNebulosa);
    case ObstaculoRuta::TormentaSolar:
    default:
        return obtenerOCrear("obs_tormenta", "historia/obs_tormenta.png", generarTormentaSolar);
    }
}
