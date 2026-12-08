/*
 * @file Config.h
 * @brief Constantes globales de la interfaz gráfica (tamaños, escalas y rutas).
 * @details Todo número "mágico" de la interfaz vive aquí para poder cambiarlo desde un solo lugar.
 */

#ifndef GUI_CONFIG_H
#define GUI_CONFIG_H

#include <string>

namespace Config
{
    // ---------- Ventana ----------
    // La ventana se divide en dos zonas: el MUNDO (donde viven los bichitos) a la izquierda
    // y la BARRA LATERAL a la derecha.  1000 + 280 = 1280.
    inline constexpr unsigned int ANCHO_VENTANA = 1280;
    inline constexpr unsigned int ALTO_VENTANA = 720;
    inline constexpr float ANCHO_BARRA = 280.0f;
    inline constexpr float ANCHO_MUNDO = static_cast<float>(ANCHO_VENTANA) - ANCHO_BARRA;
    inline constexpr float ALTO_MUNDO = static_cast<float>(ALTO_VENTANA);

    // ---------- Pixel art ----------
    // Cada píxel de tus imágenes se dibuja como un cuadrado de ESCALA_PIXEL x ESCALA_PIXEL
    // píxeles de pantalla. Un botón de 64x16 se verá de 256x64.
    inline constexpr float ESCALA_PIXEL = 4.0f;
    // La comida es pequeña: una imagen de 8x8 se verá de 16x16.
    inline constexpr float ESCALA_COMIDA = 2.0f;
    // false: El bichito no crece.
    // true : El bichito crece según su vida.
    inline constexpr bool BICHITO_CRECE = true;

    // ---------- Rutas (relativas a la carpeta del .exe) ----------
    inline const std::string RUTA_FUENTE = "assets/fonts/Monocraft.ttf";
    inline const std::string RUTA_FUENTE_RESPALDO =
#if defined(_WIN32)
        "C:/Windows/Fonts/arial.ttf";
#else
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
#endif
    inline const std::string RUTA_TEXTURAS = "assets/textures/";
}

namespace Balance
{
    inline constexpr float ANIOS_POR_SEGUNDO = 0.75f;
    inline constexpr float FACTOR_DESGASTE_NORMAL = 0.60f;
    inline constexpr float FACTOR_DESGASTE_CLIMA = 0.90f;
    inline constexpr float VIDA_INICIAL_DEFAULT = 90.0f;
    inline constexpr float EDAD_MAXIMA_DEFAULT = 240.0f;

    inline constexpr float INTERVALO_COMIDA_BASE = 0.48f;
    inline constexpr float INTERVALO_COMIDA_PRIMAVERA = 0.32f;
    inline constexpr float INTERVALO_COMIDA_VERANO = 0.48f;
    inline constexpr float INTERVALO_COMIDA_OTONO = 0.80f;
    inline constexpr float INTERVALO_COMIDA_INVIERNO = 1.20f;
}

#endif
