#pragma once
#include <string>
using namespace std;

class Jugador {
private:
    string nombre;
    int color;   // 1 = Negras, 2 = Blancas
    int puntaje;

public:
    Jugador() {
        nombre = "";
        color = 0;
        puntaje = 2;
    }

    void configurar(string nombreJugador, int colorJugador) {
        nombre = nombreJugador;
        color = colorJugador;
        puntaje = 2;
    }

    string getNombre() { 
        return nombre; 
    }
    int getColor() { 
        return color; 
    }
    int getPuntaje() { 
        return puntaje; 
    }

    void setPuntaje(int nuevoPuntaje) {
        puntaje = nuevoPuntaje;
    }
};