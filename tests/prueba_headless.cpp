#include "ArregloDinamico.h"
#include "Bichito.h"
#include "Comida.h"
#include "Diccionario.h"
#include "GrafoComida.h"
#include "MotorGrafico.h"
#include "RTree.h"

#include <cmath>
#include <iostream>
#include <vector>

namespace
{
    bool casiIgual(float actual, float esperado)
    {
        return std::abs(actual - esperado) < 0.001f;
    }

    void actualizar(Bichito& bichito, std::vector<Bichito>& nacimientos)
    {
        ArregloDinamico<Comida> comidas;
        Diccionario<int> indicesComida;
        RTree rtreeComida;
        GrafoComida grafoComida;
        ArregloDinamico<Bichito> poblacion;
        Diccionario<int> indices;

        bichito.actualizar(0.0f, comidas, indicesComida, rtreeComida, grafoComida,
                           poblacion, indices, nacimientos);
    }
}

int main()
{
    const Genoma genomaMitosis(120.0f, GenEstatico::MITOSIS);
    Bichito padre(1, 100.0f, 100.0f, 100.0f, genomaMitosis);
    std::vector<Bichito> nacimientos;

    actualizar(padre, nacimientos);

    if (nacimientos.size() != 1)
    {
        std::cerr << "Mitosis deberia producir un clon cuando tiene suficiente vida\n";
        return 1;
    }

    const Bichito& clon = nacimientos.front();
    if (!casiIgual(padre.getVida(), 45.0f) ||
        !casiIgual(clon.getVida(), 45.0f) ||
        !casiIgual(padre.getVida() + clon.getVida(), 90.0f) ||
        !casiIgual(padre.getCooldownReproduccion(), 18.0f) ||
        !clon.nacioPorMitosis() || !clon.tieneGen(GenEstatico::MITOSIS))
    {
        std::cerr << "El reparto de vida, cooldown o herencia de Mitosis es incorrecto\n";
        return 1;
    }

    Bichito conCooldown(2, 100.0f, 100.0f, 100.0f, genomaMitosis);
    conCooldown.setCooldownReproduccion(1.0f);
    std::vector<Bichito> nacimientosConCooldown;
    actualizar(conCooldown, nacimientosConCooldown);
    if (!nacimientosConCooldown.empty())
    {
        std::cerr << "Mitosis no deberia reproducirse durante el cooldown\n";
        return 1;
    }

    Bichito bajoUmbral(3, 89.0f, 100.0f, 100.0f, genomaMitosis);
    std::vector<Bichito> nacimientosBajoUmbral;
    actualizar(bajoUmbral, nacimientosBajoUmbral);
    if (!nacimientosBajoUmbral.empty())
    {
        std::cerr << "Mitosis no deberia reproducirse por debajo del umbral\n";
        return 1;
    }

    ArregloDinamico<Bichito> poblacion;
    MotorGrafico motor(poblacion, sf::Vector2f(600.0f, 600.0f));
    motor.agregarBichito(GenEstatico::MITOSIS);
    const int idBichito = poblacion.obtenerRef(0).getId();
    if (!motor.seleccionarBichitoParaEstadisticas(idBichito) ||
        motor.seleccionarBichitoParaEstadisticas(-1))
    {
        std::cerr << "La seleccion de estadisticas debe aceptar IDs validos y rechazar IDs invalidos\n";
        return 1;
    }

    std::cout << "Pruebas headless de seleccion y Mitosis superadas\n";
    return 0;
}
