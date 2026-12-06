#pragma once

class Tablero {
private:
    static const int MAXIMO = 8;
    static const int MAXIMO_MOVIMIENTOS = 64;

    int matriz[MAXIMO][MAXIMO]; // 0 = vacia, 1 = negra, 2 = blanca
    int filas;
    int columnas;

    // Las 8 direcciones posibles alrededor de una casilla
    int direccionFila[8];
    int direccionColumna[8];

    // Vectores para guardar las jugadas validas del turno actual
    int movimientoFila[MAXIMO_MOVIMIENTOS];
    int movimientoColumna[MAXIMO_MOVIMIENTOS];
    int fichasQueVoltea[MAXIMO_MOVIMIENTOS];
    int cantidadMovimientos;

    // Llena toda la matriz con ceros usando recursividad
    void limpiarTablero(int fila, int columna) {
        if (fila == filas) return;
        if (columna == columnas) {
            limpiarTablero(fila + 1, 0);
            return;
        }
        matriz[fila][columna] = 0;
        limpiarTablero(fila, columna + 1);
    }

    // Avanza en una direccion y cuenta cuantas fichas del rival quedan encerradas
    int contarFichasEnDireccion(int fila, int columna, int pasoFila, int pasoColumna, int colorJugador, int contador) {
        if (fila < 0 || fila >= filas || columna < 0 || columna >= columnas) return 0;
        if (matriz[fila][columna] == 0) return 0;
        if (matriz[fila][columna] == colorJugador) return contador;

        return contarFichasEnDireccion(fila + pasoFila, columna + pasoColumna, pasoFila, pasoColumna, colorJugador, contador + 1);
    }

    // Voltea al color del jugador todas las fichas encerradas en esa direccion
    void voltearFichasEnDireccion(int fila, int columna, int pasoFila, int pasoColumna, int colorJugador) {
        if (matriz[fila][columna] == colorJugador) return;
        matriz[fila][columna] = colorJugador;
        voltearFichasEnDireccion(fila + pasoFila, columna + pasoColumna, pasoFila, pasoColumna, colorJugador);
    }

    // Intercambia dos valores usando punteros
    void intercambiarValores(int* primerNumero, int* segundoNumero) {
        int auxiliar = *primerNumero;
        *primerNumero = *segundoNumero;
        *segundoNumero = auxiliar;
    }

    // Ordena las jugadas de mayor a menor cantidad de fichas volteadas (Metodo Burbuja)
    void ordenarMovimientosConBurbuja() {
        for (int i = 0; i < cantidadMovimientos - 1; i++) {
            for (int j = 0; j < cantidadMovimientos - 1 - i; j++) {
                if (fichasQueVoltea[j] < fichasQueVoltea[j + 1]) {
                    intercambiarValores(&fichasQueVoltea[j], &fichasQueVoltea[j + 1]);
                    intercambiarValores(&movimientoFila[j], &movimientoFila[j + 1]);
                    intercambiarValores(&movimientoColumna[j], &movimientoColumna[j + 1]);
                }
            }
        }
    }

public:
    Tablero() {
        filas = 8;
        columnas = 8;
        cantidadMovimientos = 0;

        // Arriba-Izq, Arriba, Arriba-Der, Izq, Der, Abajo-Izq, Abajo, Abajo-Der
        int pasosFila[8]    = {-1, -1, -1,  0, 0,  1, 1, 1};
        int pasosColumna[8] = {-1,  0,  1, -1, 1, -1, 0, 1};
        for (int i = 0; i < 8; i++) {
            direccionFila[i] = pasosFila[i];
            direccionColumna[i] = pasosColumna[i];
        }

        inicializar();
    }

    void inicializar() {
        limpiarTablero(0, 0);

        // 4 fichas iniciales obligatorias en el centro
        matriz[3][3] = 2; // Blanca
        matriz[4][4] = 2; // Blanca
        matriz[3][4] = 1; // Negra
        matriz[4][3] = 1; // Negra

        cantidadMovimientos = 0;
    }

    int getFilas() { return filas; }
    int getColumnas() { return columnas; }

    int obtenerValor(int fila, int columna) {
        if (fila >= 0 && fila < filas && columna >= 0 && columna < columnas) {
            return matriz[fila][columna];
        }
        return -1;
    }

    void ponerValor(int numero, int fila, int columna) {
        if (fila >= 0 && fila < filas && columna >= 0 && columna < columnas) {
            matriz[fila][columna] = numero;
        }
    }

    // Cuenta cuantas fichas negras y blancas hay en todo el tablero usando punteros
    void contarFichas(int fila, int columna, int* totalNegras, int* totalBlancas) {
        if (fila == filas) return;
        if (columna == columnas) {
            contarFichas(fila + 1, 0, totalNegras, totalBlancas);
            return;
        }
        if (matriz[fila][columna] == 1) (*totalNegras)++;
        else if (matriz[fila][columna] == 2) (*totalBlancas)++;

        contarFichas(fila, columna + 1, totalNegras, totalBlancas);
    }

    // Calcula cuantas fichas voltearia en total si juega en (fila, columna)
    int calcularFichasVolteadas(int fila, int columna, int colorJugador) {
        if (fila < 0 || fila >= filas || columna < 0 || columna >= columnas) return 0;
        if (matriz[fila][columna] != 0) return 0;

        int totalVolteadas = 0;
        for (int direccion = 0; direccion < 8; direccion++) {
            int pasoFila = direccionFila[direccion];
            int pasoColumna = direccionColumna[direccion];
            totalVolteadas += contarFichasEnDireccion(fila + pasoFila, columna + pasoColumna, pasoFila, pasoColumna, colorJugador, 0);
        }
        return totalVolteadas;
    }

    bool esMovimientoValido(int fila, int columna, int colorJugador) {
        return calcularFichasVolteadas(fila, columna, colorJugador) > 0;
    }

    bool hacerMovimiento(int fila, int columna, int colorJugador) {
        if (fila < 0 || fila >= filas || columna < 0 || columna >= columnas) return false;
        if (matriz[fila][columna] != 0) return false;

        bool movimientoValido = false;
        for (int direccion = 0; direccion < 8; direccion++) {
            int pasoFila = direccionFila[direccion];
            int pasoColumna = direccionColumna[direccion];

            int cantidad = contarFichasEnDireccion(fila + pasoFila, columna + pasoColumna, pasoFila, pasoColumna, colorJugador, 0);
            if (cantidad > 0) {
                voltearFichasEnDireccion(fila + pasoFila, columna + pasoColumna, pasoFila, pasoColumna, colorJugador);
                movimientoValido = true;
            }
        }

        if (movimientoValido) {
            matriz[fila][columna] = colorJugador;
        }
        return movimientoValido;
    }

    // Guarda todas las jugadas validas del turno y las ordena de mejor a peor
    void calcularMovimientosValidos(int colorJugador) {
        cantidadMovimientos = 0;
        for (int fila = 0; fila < filas; fila++) {
            for (int columna = 0; columna < columnas; columna++) {
                int ganancia = calcularFichasVolteadas(fila, columna, colorJugador);
                if (ganancia > 0) {
                    movimientoFila[cantidadMovimientos] = fila;
                    movimientoColumna[cantidadMovimientos] = columna;
                    fichasQueVoltea[cantidadMovimientos] = ganancia;
                    cantidadMovimientos++;
                }
            }
        }
        ordenarMovimientosConBurbuja();
    }

    int getCantidadMovimientos() { return cantidadMovimientos; }

    int getMejorFila() {
        if (cantidadMovimientos > 0) return movimientoFila[0];
        return -1;
    }

    int getMejorColumna() {
        if (cantidadMovimientos > 0) return movimientoColumna[0];
        return -1;
    }

    int getMejorCantidadFichas() {
        if (cantidadMovimientos > 0) return fichasQueVoltea[0];
        return 0;
    }
};