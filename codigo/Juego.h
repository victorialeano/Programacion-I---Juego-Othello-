#pragma once
#include "raylib.h"
#include "Tablero.h"
#include "Jugador.h"
#include "rlgl.h"
#include <cmath>
using namespace std;

class Juego {
private:
    static const int n=10;
    static const int tamanoCelda = 544/n;
    static const int bordeMadera = 28;
    static const int margenSuperior = 115;
    static const int anchoTablero = tamanoCelda * n;
    static const int anchoVentana = anchoTablero + bordeMadera * 2;
    static const int altoVentana = margenSuperior + anchoTablero + bordeMadera;

    Tablero tablero;
    Jugador jugadorNegro;
    Jugador jugadorBlanco;

    int turnoActual;
    bool juegoTerminado;
    bool mostrarPista;
    string mensajeEstado;
    Rectangle botonReiniciar;
    Rectangle botonPista;
    // --- Variables para Menu, Nombres y CPU ---
    bool enMenu;
    bool contraCPU;
    float tiempoEsperaCPU;
    string textoNombre1;
    string textoNombre2;
    int cajaActiva; // 1 = escribiendo nombre 1, 2 = escribiendo nombre 2

    Rectangle botonMenu;
    Rectangle botonModo2J;
    Rectangle botonModoCPU;
    Rectangle cajaNombre1;
    Rectangle cajaNombre2;
    Rectangle botonEmpezar;

    // Variables solo para efectos visuales y animacion de volteo
    int tableroAnterior[n][n];
    float progresoVolteo[n][n]; // de 0.0 a 1.0 (1.0 = sin animacion)
    int ultimaFilaJugada;
    int ultimaColumnaJugada;


    struct Particula {
        float x, y, vx, vy;
        float vida, vidaMax;
        float tamano, giro, velocidadGiro;
        Color color;
        int tipo;      // 0 = chispa, 1 = confeti
        bool activa;
    };
    static const int maxParticulas = 320;
    Particula particulas[maxParticulas];

    struct TextoFlotante {
        float x, y, vida;
        int cantidad;
        bool activo;
    };
    static const int maxTextos = 6;
    TextoFlotante textos[maxTextos];

    struct EstadoFicha {
        bool visible;
        float angulo;     // 0 = cara "frente", PI = cara "dorso"
        int frente;
        int dorso;
        float elevacion;  // altura sobre el tablero (pixeles)
        float alfa;
        float escala;
    };

    float tiempoVisual;
    float luzX, luzY;                 // fuente de luz que sigue al mouse
    float puntajeVisualNegro;         // puntajes animados (contador suave)
    float puntajeVisualBlanco;
    int filaVista, columnaVista;      // ultima jugada ya procesada por los efectos
    float tiempoDesdeJugada;
    bool chispasLanzadas;
    int volteadasPendientes;
    bool finVisto;
    float tiempoFin;
    string mensajeVisto;
    float tiempoMensaje;
    int turnoVisto;
    int turnoAnteriorVisual;
    float giroTurno;

    // ---------------- Utilidades visuales ----------------
    static float limitar01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }

    static float suavizar(float t) {
        t = limitar01(t);
        return t * t * (3.0f - 2.0f * t);
    }

    static float rebote(float t) { // ease-out-back
        t = limitar01(t);
        const float c1 = 1.70158f;
        const float c3 = c1 + 1.0f;
        float u = t - 1.0f;
        return 1.0f + c3 * u * u * u + c1 * u * u;
    }

    static Color mezclar(Color a, Color b, float t) {
        t = limitar01(t);
        Color r;
        r.r = (unsigned char)(a.r + (b.r - a.r) * t);
        r.g = (unsigned char)(a.g + (b.g - a.g) * t);
        r.b = (unsigned char)(a.b + (b.b - a.b) * t);
        r.a = (unsigned char)(a.a + (b.a - a.a) * t);
        return r;
    }

    static Color conAlfa(Color c, float a) {
        c.a = (unsigned char)(c.a * limitar01(a));
        return c;
    }

    static void textoConSombra(const char* texto, int x, int y, int tam, Color color) {
        DrawText(texto, x + 1, y + 2, tam, conAlfa(BLACK, (color.a / 255.0f) * 0.6f));
        DrawText(texto, x, y, tam, color);
    }

    // Circulo con degradado (compatible con cualquier version de raylib)
    static void circuloDegradado(float cx, float cy, float radio, Color centro, Color borde) {
        rlBegin(RL_TRIANGLES);
        for (int i = 0; i < 360; i += 10) {
            float a0 = i * DEG2RAD, a1 = (i + 10) * DEG2RAD;
            rlColor4ub(centro.r, centro.g, centro.b, centro.a);
            rlVertex2f(cx, cy);
            rlColor4ub(borde.r, borde.g, borde.b, borde.a);
            rlVertex2f(cx + cosf(a1) * radio, cy + sinf(a1) * radio);
            rlColor4ub(borde.r, borde.g, borde.b, borde.a);
            rlVertex2f(cx + cosf(a0) * radio, cy + sinf(a0) * radio);
        }
        rlEnd();
    }

    static void paleta(int color, Color& borde, Color& base, Color& claro) {
        if (color == 1) {
            borde = Color{10, 10, 14, 255};
            base  = Color{30, 31, 38, 255};
            claro = Color{80, 82, 98, 255};
        } else {
            borde = Color{158, 162, 172, 255};
            base  = Color{220, 223, 230, 255};
            claro = Color{255, 255, 255, 255};
        }
    }

    void lanzarParticula(float x, float y, float vx, float vy, float vida, float tamano, Color color, int tipo) {
        for (int i = 0; i < maxParticulas; i++) {
            if (!particulas[i].activa) {
                Particula& p = particulas[i];
                p.x = x; p.y = y; p.vx = vx; p.vy = vy;
                p.vida = vida; p.vidaMax = vida;
                p.tamano = tamano;
                p.giro = (float)GetRandomValue(0, 360);
                p.velocidadGiro = (float)GetRandomValue(-360, 360);
                p.color = color;
                p.tipo = tipo;
                p.activa = true;
                return;
            }
        }
    }

    // Detecta cambios del juego y dispara efectos. Solo LEE el estado.
    void actualizarEfectos() {
        float dt = GetFrameTime();
        if (dt > 0.05f) dt = 0.05f;
        tiempoVisual += dt;

        // Luz que sigue suavemente al mouse (da sensacion 3D)
        Vector2 m = GetMousePosition();
        float objetivoX = anchoVentana * 0.5f + (m.x - anchoVentana * 0.5f) * 0.55f;
        float objetivoY = (margenSuperior - 140.0f) + (m.y - altoVentana * 0.5f) * 0.35f;
        float k = limitar01(dt * 4.0f);
        luzX += (objetivoX - luzX) * k;
        luzY += (objetivoY - luzY) * k;

        // Contadores de puntaje animados
        float kp = limitar01(dt * 7.0f);
        puntajeVisualNegro  += (jugadorNegro.getPuntaje()  - puntajeVisualNegro)  * kp;
        puntajeVisualBlanco += (jugadorBlanco.getPuntaje() - puntajeVisualBlanco) * kp;

        // Se reinicio la partida
        if (ultimaFilaJugada == -1 && filaVista != -1) {
            filaVista = -1;
            columnaVista = -1;
            chispasLanzadas = true;
        }

        // Hubo una jugada nueva
        if (ultimaFilaJugada != -1 &&
            (ultimaFilaJugada != filaVista || ultimaColumnaJugada != columnaVista)) {
            filaVista = ultimaFilaJugada;
            columnaVista = ultimaColumnaJugada;
            tiempoDesdeJugada = 0.0f;
            chispasLanzadas = false;
            volteadasPendientes = 0;
            for (int fila = 0; fila < tablero.getFilas(); fila++) {
                for (int columna = 0; columna < tablero.getColumnas(); columna++) {
                    int viejo = tableroAnterior[fila][columna];
                    int nuevo = tablero.obtenerValor(fila, columna);
                    if (viejo != 0 && viejo != nuevo) volteadasPendientes++;
                }
            }
        }
        tiempoDesdeJugada += dt;

        // Chispas cuando la ficha "aterriza"
        if (!chispasLanzadas && ultimaFilaJugada >= 0 && tiempoDesdeJugada >= 0.16f) {
            chispasLanzadas = true;
            float cx = (float)(bordeMadera + ultimaColumnaJugada * tamanoCelda + tamanoCelda / 2);
            float cy = (float)(margenSuperior + ultimaFilaJugada * tamanoCelda + tamanoCelda / 2);
            int valor = tablero.obtenerValor(ultimaFilaJugada, ultimaColumnaJugada);
            Color colorFicha = (valor == 1) ? Color{90, 92, 110, 255} : Color{250, 250, 255, 255};
            for (int i = 0; i < 30; i++) {
                float ang = GetRandomValue(0, 360) * DEG2RAD;
                float vel = (float)GetRandomValue(60, 230);
                Color c = (i % 3 == 0) ? Color{255, 210, 90, 255} : colorFicha;
                lanzarParticula(cx + cosf(ang) * 20.0f, cy + sinf(ang) * 20.0f,
                                cosf(ang) * vel, sinf(ang) * vel - 60.0f,
                                0.45f + GetRandomValue(0, 40) / 100.0f,
                                2.0f + GetRandomValue(0, 25) / 10.0f, c, 0);
            }
            if (volteadasPendientes > 0) {
                for (int i = 0; i < maxTextos; i++) {
                    if (!textos[i].activo) {
                        textos[i].x = cx;
                        textos[i].y = cy - 40.0f;
                        textos[i].vida = 1.1f;
                        textos[i].cantidad = volteadasPendientes;
                        textos[i].activo = true;
                        break;
                    }
                }
            }
        }

        // Fin de partida: lluvia de confeti
        if (juegoTerminado && !finVisto) {
            finVisto = true;
            tiempoFin = 0.0f;
            Color coloresConfeti[5] = {
                Color{240, 195, 70, 255}, Color{250, 250, 255, 255}, Color{40, 40, 48, 255},
                Color{110, 190, 255, 255}, Color{230, 90, 100, 255}
            };
            for (int i = 0; i < 170; i++) {
                lanzarParticula((float)GetRandomValue(0, anchoVentana), (float)GetRandomValue(-420, -10),
                                (float)GetRandomValue(-60, 60), (float)GetRandomValue(60, 180),
                                3.0f + GetRandomValue(0, 250) / 100.0f,
                                (float)GetRandomValue(6, 11), coloresConfeti[i % 5], 1);
            }
        }
        if (!juegoTerminado) finVisto = false;
        tiempoFin += dt;

        // Mensaje nuevo -> animacion de entrada
        if (mensajeEstado != mensajeVisto) {
            mensajeVisto = mensajeEstado;
            tiempoMensaje = 0.0f;
        }
        tiempoMensaje += dt;

        // Cambio de turno -> la ficha indicadora gira
        if (turnoActual != turnoVisto) {
            turnoAnteriorVisual = turnoVisto;
            turnoVisto = turnoActual;
            giroTurno = 0.0f;
        }
        giroTurno += dt * 2.2f;
        if (giroTurno > 1.0f) giroTurno = 1.0f;

        // Fisica de particulas
        for (int i = 0; i < maxParticulas; i++) {
            Particula& p = particulas[i];
            if (!p.activa) continue;
            p.vida -= dt;
            if (p.vida <= 0.0f) { p.activa = false; continue; }
            p.x += p.vx * dt;
            p.y += p.vy * dt;
            p.vy += (p.tipo == 1 ? 70.0f : 380.0f) * dt;
            p.vx *= (1.0f - dt * 1.5f);
            p.giro += p.velocidadGiro * dt;
        }

        // Textos flotantes "+N"
        for (int i = 0; i < maxTextos; i++) {
            if (!textos[i].activo) continue;
            textos[i].vida -= dt;
            textos[i].y -= 45.0f * dt;
            if (textos[i].vida <= 0.0f) textos[i].activo = false;
        }
    }

    // Calcula como se ve una ficha (giro, altura) a partir de progresoVolteo
    EstadoFicha calcularEstadoFicha(int fila, int columna) {
        EstadoFicha e;
        e.visible = false; e.angulo = 0.0f; e.frente = 0; e.dorso = 0;
        e.elevacion = 0.0f; e.alfa = 1.0f; e.escala = 1.0f;

        int actual = tablero.obtenerValor(fila, columna);
        if (actual == 0) return e;

        e.visible = true;
        e.frente = actual;
        e.dorso = (actual == 1) ? 2 : 1;

        float p = progresoVolteo[fila][columna];
        int viejo = tableroAnterior[fila][columna];
        if (p >= 1.0f) return e;

        if (viejo == 0) {
            // Ficha recien colocada: cae desde arriba
            float t = limitar01((p - 0.55f) / 0.45f);
            float caida = 1.0f - t;
            e.elevacion = caida * caida * 55.0f;
            e.alfa = limitar01(t * 3.0f + 0.2f);
            e.escala = 1.0f + caida * 0.15f;
        } else if (viejo != actual) {
            // Ficha volteada: gira en 3D, en ola desde la jugada
            float retraso = 0.0f;
            if (ultimaFilaJugada >= 0) {
                float df = (float)(fila - ultimaFilaJugada);
                float dc = (float)(columna - ultimaColumnaJugada);
                retraso = sqrtf(df * df + dc * dc) * 0.075f;
                if (retraso > 0.5f) retraso = 0.5f;
            }
            float t = suavizar((p - retraso) / (1.0f - retraso));
            e.frente = viejo;
            e.dorso = actual;
            e.angulo = t * PI;
            e.elevacion = sinf(t * PI) * 18.0f;
        }
        return e;
    }

    void dibujarSombraFicha(float cx, float cy, float radio, float angulo, float elevacion, float alfa) {
        float sx = fabsf(cosf(angulo));
        if (sx < 0.22f) sx = 0.22f;
        float dx = cx - luzX, dy = cy - luzY;
        float largo = sqrtf(dx * dx + dy * dy);
        if (largo < 1.0f) largo = 1.0f;
        float nx = dx / largo, ny = dy / largo;

        float desplazamiento = 3.0f + elevacion * 0.75f;
        float sxp = cx + nx * desplazamiento;
        float syp = cy + ny * desplazamiento + 2.0f;
        float crecer = 1.0f + elevacion * 0.008f;
        float intensidad = 0.42f * (1.0f - elevacion / 80.0f) * alfa;
        if (intensidad < 0.0f) intensidad = 0.0f;

        DrawEllipse((int)sxp, (int)syp, radio * sx * crecer + 4.0f, radio * crecer + 4.0f, conAlfa(BLACK, intensidad * 0.35f));
        DrawEllipse((int)sxp, (int)syp, radio * sx * crecer + 1.0f, radio * crecer + 1.0f, conAlfa(BLACK, intensidad));
    }

    // Ficha con grosor, cupula iluminada y brillo especular que sigue a la luz
    void dibujarCuerpoFicha(float cx, float cy, float radio, float angulo, int frente, int dorso, float elevacion, float alfa) {
        float c = cosf(angulo), s = sinf(angulo);
        float sx = fabsf(c);
        int visible = (c >= 0.0f) ? frente : dorso;
        int oculto  = (c >= 0.0f) ? dorso : frente;

        float grosor = radio * 0.2f;
        float by = cy - elevacion;
        float rx = radio * sx;
        if (rx < 1.5f) rx = 1.5f;
        float lado = grosor * 1.3f * fabsf(s);

        Color bordeV, baseV, claroV;
        Color bordeO, baseO, claroO;
        paleta(visible, bordeV, baseV, claroV);
        paleta(oculto, bordeO, baseO, claroO);

        // Canto de la ficha (se ve el otro color por debajo)
        DrawEllipse((int)(cx + lado), (int)(by + grosor), rx + lado * 0.5f, radio, conAlfa(mezclar(baseO, BLACK, 0.35f), alfa));
        DrawEllipse((int)(cx + lado * 0.5f), (int)(by + grosor * 0.5f), rx + lado * 0.25f, radio, conAlfa(mezclar(bordeV, BLACK, 0.2f), alfa));

        // Cara superior
        DrawEllipse((int)cx, (int)by, rx, radio, conAlfa(bordeV, alfa));

        float dx = cx - luzX, dy = cy - luzY;
        float largo = sqrtf(dx * dx + dy * dy);
        if (largo < 1.0f) largo = 1.0f;
        float nx = dx / largo, ny = dy / largo;

        for (int i = 0; i <= 6; i++) {
            float t = i / 6.0f;
            float r = 0.9f - t * 0.78f;
            Color col = mezclar(baseV, claroV, t * t);
            float ox = -nx * radio * 0.3f * t * sx;
            float oy = -ny * radio * 0.3f * t;
            DrawEllipse((int)(cx + ox), (int)(by + oy), rx * r, radio * r, conAlfa(col, alfa));
        }

        // Surco circular y brillo especular
        DrawEllipseLines((int)cx, (int)by, rx * 0.66f, radio * 0.66f, conAlfa(bordeV, 0.35f * alfa));
        DrawEllipse((int)(cx - nx * radio * 0.42f * sx), (int)(by - ny * radio * 0.42f),
                    rx * 0.2f, radio * 0.12f, conAlfa(WHITE, (visible == 1 ? 0.28f : 0.7f) * alfa));
    }

    // ---------------- Funciones originales de dibujo (mejoradas) ----------------
    void actualizarPuntajes() {
        int totalNegras = 0;
        int totalBlancas = 0;
        tablero.contarFichas(0, 0, &totalNegras, &totalBlancas);
        jugadorNegro.setPuntaje(totalNegras);
        jugadorBlanco.setPuntaje(totalBlancas);
    }

    void guardarEstadoParaAnimacion() {
        for (int fila = 0; fila < tablero.getFilas(); fila++) {
            for (int columna = 0; columna < tablero.getColumnas(); columna++) {
                tableroAnterior[fila][columna] = tablero.obtenerValor(fila, columna);
            }
        }
    }

    void activarAnimacionesDeCambio() {
        for (int fila = 0; fila < tablero.getFilas(); fila++) {
            for (int columna = 0; columna < tablero.getColumnas(); columna++) {
                int valorNuevo = tablero.obtenerValor(fila, columna);
                int valorViejo = tableroAnterior[fila][columna];

                if (valorViejo == 0 && valorNuevo != 0) {
                    // Ficha recien colocada: aparece creciendo suave
                    progresoVolteo[fila][columna] = 0.55f;
                } else if (valorViejo != 0 && valorViejo != valorNuevo) {
                    // Ficha volteada: gira completa de un color al otro
                    progresoVolteo[fila][columna] = 0.0f;
                }
            }
        }
    }

    // Se conserva la funcion original; ahora dibuja la ficha en 3D
    void dibujarFichaConVolumen(int centroX, int centroY, float radioHorizontal, float radioVertical, int colorFicha) {
        float escala = radioHorizontal / (radioVertical > 0.0f ? radioVertical : 1.0f);
        float angulo = acosf(limitar01(escala));
        dibujarSombraFicha((float)centroX, (float)centroY, radioVertical, angulo, 0.0f, 1.0f);
        dibujarCuerpoFicha((float)centroX, (float)centroY, radioVertical, angulo, colorFicha, colorFicha, 0.0f, 1.0f);
    }

    void dibujarBoton(Rectangle rectangulo, const char* texto, Color colorNormal, Color colorHover, Vector2 mouse) {
        bool encima = CheckCollisionPointRec(mouse, rectangulo);
        bool presionado = encima && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
        Color colorFondo = encima ? colorHover : colorNormal;
        Color colorBase = mezclar(colorNormal, BLACK, 0.45f);

        float altoCara = rectangulo.height - 6.0f;
        float y0 = rectangulo.y - 2.0f;
        float hundir = presionado ? 3.0f : (encima ? -1.0f : 0.0f);

        // Sombra y base 3D del boton
        DrawRectangleRounded(Rectangle{rectangulo.x + 1, y0 + 5, rectangulo.width, altoCara}, 0.4f, 8, conAlfa(BLACK, 0.4f));
        DrawRectangleRounded(Rectangle{rectangulo.x, y0 + 3, rectangulo.width, altoCara}, 0.4f, 8, colorBase);

        Rectangle cara = { rectangulo.x, y0 + hundir, rectangulo.width, altoCara };
        if (encima) {
            Rectangle brillo = { cara.x - 3, cara.y - 3, cara.width + 6, cara.height + 6 };
            DrawRectangleRounded(brillo, 0.5f, 8, conAlfa(colorHover, 0.3f));
        }
        DrawRectangleRounded(cara, 0.4f, 8, colorFondo);
        DrawRectangleRounded(Rectangle{cara.x + 3, cara.y + 2, cara.width - 6, cara.height * 0.45f}, 0.5f, 8, conAlfa(WHITE, 0.16f));

        int anchoTexto = MeasureText(texto, 16);
        int textoX = (int)(cara.x + (cara.width - anchoTexto) / 2);
        int textoY = (int)(cara.y + (cara.height - 16) / 2);
        textoConSombra(texto, textoX, textoY, 16, WHITE);
    }

    void dibujarFondo() {
        float t = tiempoVisual;
        DrawRectangleGradientV(0, 0, anchoVentana, altoVentana, Color{30, 36, 52, 255}, Color{12, 14, 20, 255});

        Color colores[4] = {
            Color{60, 110, 200, 255}, Color{130, 80, 200, 255},
            Color{40, 160, 140, 255}, Color{200, 150, 60, 255}
        };
        for (int i = 0; i < 4; i++) {
            float ox = anchoVentana * (0.5f + 0.45f * sinf(t * 0.13f + i * 1.7f));
            float oy = altoVentana * (0.5f + 0.45f * cosf(t * 0.11f + i * 2.3f));
            float r = 220.0f + 40.0f * sinf(t * 0.3f + i);
            circuloDegradado((int)ox, (int)oy, r, conAlfa(colores[i], 0.12f), conAlfa(colores[i], 0.0f));
        }

        // Polvo brillante flotando en la cabecera
        for (int i = 0; i < 30; i++) {
            float px = fmodf(i * 97.3f + t * (4.0f + (i % 5) * 2.0f), (float)anchoVentana);
            float py = 6.0f + fmodf(i * 37.1f, 90.0f) + sinf(t + i) * 3.0f;
            float a = 0.15f + 0.15f * sinf(t * 2.0f + i);
            DrawCircleV(Vector2{px, py}, 1.2f, conAlfa(WHITE, a));
        }
    }

    void dibujarTarjeta(Rectangle r, int color, const char* etiqueta, float puntaje, bool activa) {
        float t = tiempoVisual;
        float pul = 0.5f + 0.5f * sinf(t * 5.0f);
        Color dorado = Color{240, 195, 70, 255};

        DrawRectangleRounded(Rectangle{r.x, r.y + 3, r.width, r.height}, 0.3f, 8, conAlfa(BLACK, 0.35f));
        if (activa) {
            float g = 3.0f + pul * 1.5f;
            Rectangle brillo = { r.x - g, r.y - g, r.width + g * 2, r.height + g * 2 };
            DrawRectangleRounded(brillo, 0.4f, 10, conAlfa(dorado, 0.18f + 0.15f * pul));
            Rectangle borde = { r.x - 2, r.y - 2, r.width + 4, r.height + 4 };
            DrawRectangleRounded(borde, 0.3f, 8, dorado);
        }
        DrawRectangleRounded(r, 0.3f, 8, Color{40, 46, 58, 255});
        DrawRectangleRounded(Rectangle{r.x + 2, r.y + 2, r.width - 4, r.height * 0.45f}, 0.4f, 8, conAlfa(WHITE, 0.05f));

        float elev = activa ? 3.0f + 2.0f * sinf(t * 3.0f) : 0.0f;
        float ang = activa ? sinf(t * 2.4f) * 0.45f : 0.0f;
        dibujarSombraFicha(r.x + 24, r.y + 25, 13, ang, elev, 1.0f);
        dibujarCuerpoFicha(r.x + 24, r.y + 25, 13, ang, color, color, elev, 1.0f);

        DrawText(etiqueta, (int)(r.x + 46), (int)(r.y + 8), 12, Color{150, 160, 182, 255});
        textoConSombra(TextFormat("%d", (int)(puntaje + 0.5f)), (int)(r.x + 46), (int)(r.y + 21), 24, RAYWHITE);

        if (activa) {
            DrawCircle((int)(r.x + r.width - 16), (int)(r.y + r.height / 2), 4.0f + pul * 1.5f, conAlfa(dorado, 0.6f + 0.4f * pul));
        }
    }

    void dibujarBarraPuntaje() {
        float total = puntajeVisualNegro + puntajeVisualBlanco;
        if (total < 1.0f) total = 1.0f;
        float fn = puntajeVisualNegro / total;
        Rectangle barra = { 24.0f, 68.0f, (float)(anchoVentana - 48), 4.0f };

        DrawRectangleRounded(Rectangle{barra.x - 1, barra.y - 1, barra.width + 2, barra.height + 2}, 1.0f, 6, conAlfa(WHITE, 0.12f));
        DrawRectangleRounded(barra, 1.0f, 6, Color{22, 22, 28, 255});
        DrawRectangleRounded(Rectangle{barra.x + barra.width * fn, barra.y, barra.width * (1.0f - fn), barra.height}, 1.0f, 6, Color{232, 234, 240, 255});
        float corte = barra.x + barra.width * fn;
        circuloDegradado((int)corte, (int)(barra.y + 2), 9.0f, conAlfa(Color{255, 210, 90, 255}, 0.5f), conAlfa(Color{255, 210, 90, 255}, 0.0f));
        DrawCircle((int)corte, (int)(barra.y + 2), 3.5f, Color{255, 210, 90, 255});
    }

    void dibujarIndicadorTurno() {
        float cx = anchoVentana / 2.0f;
        if (juegoTerminado) {
            const char* txt = "FIN DEL JUEGO";
            int w = MeasureText(txt, 19);
            float p = 0.5f + 0.5f * sinf(tiempoVisual * 4.0f);
            textoConSombra(txt, (int)(cx - w / 2), 30, 19, mezclar(Color{250, 210, 80, 255}, WHITE, p * 0.3f));
            return;
        }
        float ang = suavizar(giroTurno) * PI + sinf(tiempoVisual * 2.0f) * 0.25f;
        float elev = 2.0f + 2.0f * sinf(tiempoVisual * 3.0f);
        dibujarSombraFicha(cx, 27, 11, ang, elev, 1.0f);
        dibujarCuerpoFicha(cx, 27, 11, ang, turnoAnteriorVisual, turnoVisto, elev, 1.0f);

        const char* txt = TextFormat("Turno: %s", (turnoActual == 1 ? jugadorNegro.getNombre().c_str() : jugadorBlanco.getNombre().c_str()));
        int w = MeasureText(txt, 15);
        textoConSombra(txt, (int)(cx - w / 2), 45, 15, Color{215, 222, 235, 255});
    }

    void dibujarMarcoMadera() {
        Rectangle marco = { 12, (float)(margenSuperior - 16), (float)(anchoVentana - 24), (float)(anchoTablero + bordeMadera + 16) };

        // Sombra del tablero sobre la mesa
        DrawRectangleRounded(Rectangle{marco.x - 6, marco.y - 2, marco.width + 12, marco.height + 12}, 0.05f, 10, conAlfa(BLACK, 0.25f));
        DrawRectangleRounded(Rectangle{marco.x - 2, marco.y + 2, marco.width + 4, marco.height + 6}, 0.05f, 10, conAlfa(BLACK, 0.45f));
        DrawRectangleRounded(marco, 0.04f, 8, Color{104, 64, 36, 255});

        // Vetas de la madera
        int x0 = (int)marco.x + 10;
        int ancho = (int)marco.width - 20;
        for (int y = (int)marco.y + 2; y < (int)(marco.y + marco.height) - 2; y += 2) {
            float v = sinf(y * 0.21f) * 0.5f + sinf(y * 0.053f + 1.3f) * 0.35f + sinf(y * 0.91f) * 0.15f;
            DrawRectangle(x0, y, ancho, 2, conAlfa(Color{58, 34, 18, 255}, 0.12f + 0.12f * v));
        }

        // Biselado (luz arriba, sombra abajo)
        Color luzMadera = Color{255, 220, 170, 255};
        DrawRectangleGradientV(x0, (int)marco.y + 1, ancho, 10, conAlfa(luzMadera, 0.28f), conAlfa(luzMadera, 0.0f));
        DrawRectangleGradientV(x0, (int)(marco.y + marco.height) - 12, ancho, 11, conAlfa(BLACK, 0.0f), conAlfa(BLACK, 0.35f));

        // Reflejo que se desliza sobre el borde siguiendo la luz
        int brilloX = (int)luzX;
        DrawRectangleGradientH(brilloX - 90, (int)marco.y + 1, 90, 5, conAlfa(luzMadera, 0.0f), conAlfa(luzMadera, 0.35f));
        DrawRectangleGradientH(brilloX, (int)marco.y + 1, 90, 5, conAlfa(luzMadera, 0.35f), conAlfa(luzMadera, 0.0f));

        // Hendidura donde va el pano verde
        DrawRectangle(bordeMadera - 5, margenSuperior - 5, anchoTablero + 10, anchoTablero + 10, Color{48, 28, 14, 255});
        DrawRectangle(bordeMadera - 3, margenSuperior - 3, anchoTablero + 6, anchoTablero + 6, Color{22, 12, 6, 255});
        DrawRectangle(bordeMadera - 5, margenSuperior + anchoTablero + 4, anchoTablero + 10, 1, conAlfa(luzMadera, 0.25f));
    }

    void dibujarMensaje() {
        if (mensajeEstado.empty()) return;
        float a = suavizar(tiempoMensaje * 4.0f);
        bool esPista = mensajeEstado.rfind("Pista", 0) == 0;
        Color acento = esPista ? Color{110, 190, 255, 255} : Color{245, 210, 95, 255};
        int tam = 15;
        int w = MeasureText(mensajeEstado.c_str(), tam);
        float x = 24.0f - (1.0f - a) * 14.0f;
        Rectangle pastilla = { x, 76.0f, (float)(w + 32), 24.0f };
        float pul = 0.5f + 0.5f * sinf(tiempoVisual * 5.0f);

        DrawRectangleRounded(Rectangle{pastilla.x, pastilla.y + 2, pastilla.width, pastilla.height}, 0.5f, 8, conAlfa(BLACK, 0.3f * a));
        DrawRectangleRounded(pastilla, 0.5f, 8, conAlfa(Color{40, 46, 58, 255}, a));
        DrawCircle((int)(pastilla.x + 12), (int)(pastilla.y + 12), 3.0f + pul, conAlfa(acento, a));
        DrawText(mensajeEstado.c_str(), (int)(pastilla.x + 22), (int)(pastilla.y + 5), tam, conAlfa(acento, a));
    }

    void dibujarParticulas(int tipo) {
        for (int i = 0; i < maxParticulas; i++) {
            const Particula& p = particulas[i];
            if (!p.activa || p.tipo != tipo) continue;
            float r = p.vida / p.vidaMax;
            if (tipo == 0) {
                DrawCircleV(Vector2{p.x, p.y}, p.tamano * (0.4f + 0.6f * r), conAlfa(p.color, r));
            } else {
                float ancho = p.tamano * (0.3f + 0.7f * fabsf(cosf(p.giro * DEG2RAD * 2.0f)));
                DrawRectanglePro(Rectangle{p.x, p.y, ancho, p.tamano * 0.6f}, Vector2{ancho / 2.0f, p.tamano * 0.3f},
                                 p.giro, conAlfa(p.color, limitar01(r * 3.0f)));
            }
        }
    }
    // Ejecuta una jugada (la usa tanto el humano al hacer clic como la CPU)
    void ejecutarJugada(int fila, int columna) {
        guardarEstadoParaAnimacion();

        if (tablero.hacerMovimiento(fila, columna, turnoActual)) {
            ultimaFilaJugada = fila;
            ultimaColumnaJugada = columna;
            activarAnimacionesDeCambio();

            mostrarPista = false;
            tiempoEsperaCPU = 0.0f;
            actualizarPuntajes();

            int colorRival = (turnoActual == 1) ? 2 : 1;

            tablero.calcularMovimientosValidos(colorRival);
            if (tablero.getCantidadMovimientos() > 0) {
                turnoActual = colorRival;
                mensajeEstado = "";
            } else {
                tablero.calcularMovimientosValidos(turnoActual);
                if (tablero.getCantidadMovimientos() > 0) {
                    string nombreRival = (colorRival == 1) ? jugadorNegro.getNombre() : jugadorBlanco.getNombre();
                    string nombreActual = (turnoActual == 1) ? jugadorNegro.getNombre() : jugadorBlanco.getNombre();
                    mensajeEstado = nombreRival + " pasa! Repite " + nombreActual;
                } else {
                    juegoTerminado = true;
                    mensajeEstado = "Fin de la partida.";
                }
            }
        }
    }

    void actualizarMenu() {
        Vector2 mouse = GetMousePosition();

        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            // Elegir modo de juego
            if (CheckCollisionPointRec(mouse, botonModo2J)) {
                contraCPU = false;
                if (textoNombre2 == "CPU") textoNombre2 = "Blancas";
            } else if (CheckCollisionPointRec(mouse, botonModoCPU)) {
                contraCPU = true;
                textoNombre2 = "CPU";
                if (cajaActiva == 2) cajaActiva = 1;
            }
            // Seleccionar caja de texto para escribir nombre
            else if (CheckCollisionPointRec(mouse, cajaNombre1)) {
                cajaActiva = 1;
            } else if (!contraCPU && CheckCollisionPointRec(mouse, cajaNombre2)) {
                cajaActiva = 2;
            }
            // Boton Jugar
            else if (CheckCollisionPointRec(mouse, botonEmpezar)) {
                string nombre1 = textoNombre1.empty() ? "Negras" : textoNombre1;
                string nombre2 = contraCPU ? "CPU" : (textoNombre2.empty() ? "Blancas" : textoNombre2);
                jugadorNegro.configurar(nombre1, 1);
                jugadorBlanco.configurar(nombre2, 2);
                enMenu = false;
                reiniciar();
                return;
            } else {
                cajaActiva = 0;
            }
        }

        // Escribir letras con el teclado en la caja seleccionada
        if (cajaActiva == 1 || (cajaActiva == 2 && !contraCPU)) {
            string& textoActual = (cajaActiva == 1) ? textoNombre1 : textoNombre2;

            int tecla = GetCharPressed();
            while (tecla > 0) {
                if (tecla >= 32 && tecla <= 125 && textoActual.length() < 12) {
                    textoActual += (char)tecla;
                }
                tecla = GetCharPressed();
            }

            if (IsKeyPressed(KEY_BACKSPACE) && !textoActual.empty()) {
                textoActual.pop_back();
            }
        }
    }

    void dibujarMenu(Vector2 mouse) {
        Color dorado = Color{240, 195, 70, 255};
        float centroX = anchoVentana / 2.0f;

        // Titulo
        const char* titulo = "OTHELLO";
        int anchoTitulo = MeasureText(titulo, 52);
        textoConSombra(titulo, (int)(centroX - anchoTitulo / 2), 70, 52, dorado);

        const char* subtitulo = "Proyecto Final - Programacion I";
        int anchoSub = MeasureText(subtitulo, 18);
        DrawText(subtitulo, (int)(centroX - anchoSub / 2), 130, 18, Color{180, 190, 210, 255});

        // Tarjeta central del menu
        Rectangle panel = { centroX - 210, 180, 420, 420 };
        DrawRectangleRounded(Rectangle{panel.x - 4, panel.y + 4, panel.width + 8, panel.height + 8}, 0.08f, 10, conAlfa(BLACK, 0.45f));
        DrawRectangleRounded(panel, 0.08f, 10, Color{34, 40, 52, 255});
        DrawRectangleRoundedLinesEx(panel, 0.08f, 10, 2, conAlfa(dorado, 0.45f));

        // Selector de modo
        DrawText("Modo de juego:", (int)panel.x + 35, (int)panel.y + 28, 18, RAYWHITE);
        dibujarBoton(botonModo2J, "2 Jugadores",
                     !contraCPU ? Color{38, 130, 82, 255} : Color{58, 65, 80, 255},
                     !contraCPU ? Color{48, 155, 98, 255} : Color{75, 84, 102, 255}, mouse);
        dibujarBoton(botonModoCPU, "Contra CPU",
                     contraCPU ? Color{38, 130, 82, 255} : Color{58, 65, 80, 255},
                     contraCPU ? Color{48, 155, 98, 255} : Color{75, 84, 102, 255}, mouse);

        // Caja Nombre Jugador 1 (Negras)
        DrawText("Jugador 1 (Negras):", (int)cajaNombre1.x, (int)cajaNombre1.y - 24, 16, Color{210, 218, 230, 255});
        DrawRectangleRounded(cajaNombre1, 0.25f, 8, Color{22, 26, 35, 255});
        DrawRectangleRoundedLinesEx(cajaNombre1, 0.25f, 8, 2, (cajaActiva == 1) ? dorado : Color{90, 100, 120, 255});
        string texto1Mostrar = textoNombre1 + ((cajaActiva == 1 && ((int)(tiempoVisual * 2) % 2 == 0)) ? "_" : "");
        DrawText(texto1Mostrar.c_str(), (int)cajaNombre1.x + 12, (int)cajaNombre1.y + 11, 20, RAYWHITE);

        // Caja Nombre Jugador 2 (Blancas o CPU)
        DrawText(contraCPU ? "Jugador 2 (Robot):" : "Jugador 2 (Blancas):", (int)cajaNombre2.x, (int)cajaNombre2.y - 24, 16, Color{210, 218, 230, 255});
        DrawRectangleRounded(cajaNombre2, 0.25f, 8, contraCPU ? Color{30, 34, 42, 255} : Color{22, 26, 35, 255});
        DrawRectangleRoundedLinesEx(cajaNombre2, 0.25f, 8, 2, (cajaActiva == 2) ? dorado : Color{90, 100, 120, 255});
        string texto2Mostrar = textoNombre2 + ((cajaActiva == 2 && !contraCPU && ((int)(tiempoVisual * 2) % 2 == 0)) ? "_" : "");
        DrawText(texto2Mostrar.c_str(), (int)cajaNombre2.x + 12, (int)cajaNombre2.y + 11, 20, contraCPU ? GRAY : RAYWHITE);

        // Boton Empezar
        dibujarBoton(botonEmpezar, "JUGAR", Color{38, 105, 195, 255}, Color{58, 130, 225, 255}, mouse);
    }
    void actualizar() {
        actualizarEfectos();

        if (enMenu) {
            actualizarMenu();
            return;
        }

        // Avanzar animaciones de giro de las fichas
        float delta = GetFrameTime();
        for (int fila = 0; fila <tablero.getFilas(); fila++) {
            for (int columna = 0; columna < tablero.getColumnas(); columna++) {
                if (progresoVolteo[fila][columna] < 1.0f) {
                    progresoVolteo[fila][columna] += delta * 2.8f;
                    if (progresoVolteo[fila][columna] > 1.0f) {
                        progresoVolteo[fila][columna] = 1.0f;
                    }
                }
            }
        }

        // Clics en botones de navegacion (funcionan en cualquier momento)
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            Vector2 posicionMouse = GetMousePosition();

            if (CheckCollisionPointRec(posicionMouse, botonMenu)) {
                enMenu = true;
                return;
            }
            if (CheckCollisionPointRec(posicionMouse, botonReiniciar)) {
                reiniciar();
                return;
            }
        }

        // --- TURNO DE LA CPU (usa la mejor jugada ordenada por Burbuja) ---
        if (!juegoTerminado && contraCPU && turnoActual == 2) {
            tiempoEsperaCPU += delta;
            if (tiempoEsperaCPU >= 0.75f) {
                tiempoEsperaCPU = 0.0f;
                int mejorFila = tablero.getMejorFila();
                int mejorColumna = tablero.getMejorColumna();
                if (mejorFila != -1 && mejorColumna != -1) {
                    ejecutarJugada(mejorFila, mejorColumna);
                }
            }
            return; // Mientras la CPU piensa, bloqueamos clics en el tablero
        }

        // --- TURNO DEL HUMANO ---
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            Vector2 posicionMouse = GetMousePosition();

            // Clic en boton Pista
            if (!juegoTerminado && CheckCollisionPointRec(posicionMouse, botonPista)) {
                if (tablero.getCantidadMovimientos() > 0) {
                    mostrarPista = true;
                    mensajeEstado = TextFormat("Pista: voltea %d ficha(s)", tablero.getMejorCantidadFichas());
                }
                return;
            }

            // Clic dentro del tablero
            int inicioX = bordeMadera;
            int inicioY = margenSuperior;

            if (!juegoTerminado &&
                posicionMouse.x >= inicioX && posicionMouse.x < inicioX + anchoTablero &&
                posicionMouse.y >= inicioY && posicionMouse.y < inicioY + anchoTablero) {

                int columna = ((int)posicionMouse.x - inicioX) / tamanoCelda;
                int fila = ((int)posicionMouse.y - inicioY) / tamanoCelda;
                ejecutarJugada(fila, columna);
            }
        }
    }

    void dibujar() {
        Vector2 mouse = GetMousePosition();
        float pulso = (float)(0.5 + 0.5 * sin(GetTime() * 5.0)); // efecto suave de latido
        float t = tiempoVisual;
        Color dorado = Color{240, 195, 70, 255};

        BeginDrawing();
        ClearBackground(Color{18, 21, 28, 255});
        dibujarFondo();
        if (enMenu) {
             dibujarMenu(mouse);
            EndDrawing();
            return;
        }

        // --- TARJETAS DE JUGADORES ---
        Rectangle tarjetaNegras = { 24, 14, 165, 50 };
        Rectangle tarjetaBlancas = { (float)(anchoVentana - 189), 14, 165, 50 };
        dibujarTarjeta(tarjetaNegras, 1, jugadorNegro.getNombre().c_str(), puntajeVisualNegro, !juegoTerminado && turnoActual == 1);
        dibujarTarjeta(tarjetaBlancas, 2, jugadorBlanco.getNombre().c_str(), puntajeVisualBlanco, !juegoTerminado && turnoActual == 2);
        dibujarBarraPuntaje();

        // --- INDICADOR DE TURNO EN EL CENTRO ---
        dibujarIndicadorTurno();

        // --- MARCO DE MADERA DEL TABLERO ---
        dibujarMarcoMadera();

        // Coordenadas A-H y 1-8
        const char* letras = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
        Color colorCoordenada = Color{230, 200, 155, 255};
        for (int i = 0; i < tablero.maximo(); i++) {
            char letra[2] = { letras[i], '\0' };
            textoConSombra(letra, bordeMadera + i * tamanoCelda + tamanoCelda / 2 - 4, margenSuperior - 14, 12, colorCoordenada);
            textoConSombra(TextFormat("%d", i + 1), 16, margenSuperior + i * tamanoCelda + tamanoCelda / 2 - 6, 12, colorCoordenada);
        }

        // Detectar que casilla esta debajo del mouse
        int filaHover = -1;
        int columnaHover = -1;
        if (!juegoTerminado &&
            mouse.x >= bordeMadera && mouse.x < bordeMadera + anchoTablero &&
            mouse.y >= margenSuperior && mouse.y < margenSuperior + anchoTablero) {
            columnaHover = ((int)mouse.x - bordeMadera) / tamanoCelda;
            filaHover = ((int)mouse.y - margenSuperior) / tamanoCelda;
        }

        int mejorFila = tablero.getMejorFila();
        int mejorColumna = tablero.getMejorColumna();

        // --- PANO VERDE CON RELIEVE ---
        for (int fila = 0; fila < tablero.getFilas(); fila++) {
            for (int columna = 0; columna < tablero.getColumnas(); columna++) {
                int posicionX = bordeMadera + columna * tamanoCelda;
                int posicionY = margenSuperior + fila * tamanoCelda;
                Color colorCasilla = ((fila + columna) % 2 == 0)
                    ? Color{28, 128, 76, 255}
                    : Color{22, 110, 64, 255};
                DrawRectangleGradientV(posicionX, posicionY, tamanoCelda, tamanoCelda,
                                       mezclar(colorCasilla, WHITE, 0.06f), mezclar(colorCasilla, BLACK, 0.12f));
            }
        }

        // Foco de luz dinamico + vineta en los bordes
        BeginScissorMode(bordeMadera, margenSuperior, anchoTablero, anchoTablero);
        Color colorFoco = Color{255, 255, 220, 255};
        circuloDegradado((int)luzX, (int)(luzY + 330.0f), 420.0f, conAlfa(colorFoco, 0.11f), conAlfa(colorFoco, 0.0f));
        DrawRectangleGradientV(bordeMadera, margenSuperior, anchoTablero, 50, conAlfa(BLACK, 0.28f), conAlfa(BLACK, 0.0f));
        DrawRectangleGradientV(bordeMadera, margenSuperior + anchoTablero - 60, anchoTablero, 60, conAlfa(BLACK, 0.0f), conAlfa(BLACK, 0.32f));
        DrawRectangleGradientH(bordeMadera, margenSuperior, 50, anchoTablero, conAlfa(BLACK, 0.25f), conAlfa(BLACK, 0.0f));
        DrawRectangleGradientH(bordeMadera + anchoTablero - 50, margenSuperior, 50, anchoTablero, conAlfa(BLACK, 0.0f), conAlfa(BLACK, 0.25f));
        EndScissorMode();

        // --- CASILLAS: bordes, ultima jugada y marcadores ---
        int filaFantasma = -1;
        int columnaFantasma = -1;
        for (int fila = 0; fila < tablero.getFilas(); fila++) {
            for (int columna = 0; columna < tablero.getColumnas(); columna++) {
                int posicionX = bordeMadera + columna * tamanoCelda;
                int posicionY = margenSuperior + fila * tamanoCelda;
                int centroX = posicionX + tamanoCelda / 2;
                int centroY = posicionY + tamanoCelda / 2;

                // Resaltar la ultima jugada con un marco dorado que late
                if (fila == ultimaFilaJugada && columna == ultimaColumnaJugada) {
                    DrawRectangle(posicionX, posicionY, tamanoCelda, tamanoCelda, conAlfa(YELLOW, 0.10f + 0.06f * pulso));
                    Rectangle marcoJugada = { (float)posicionX + 2, (float)posicionY + 2, (float)tamanoCelda - 4, (float)tamanoCelda - 4 };
                    DrawRectangleLinesEx(marcoJugada, 2, conAlfa(dorado, 0.45f + 0.35f * pulso));
                }

                // Borde sutil + bisel de luz en cada casilla
                DrawRectangleLines(posicionX, posicionY, tamanoCelda, tamanoCelda, Fade(BLACK, 0.35f));
                DrawLine(posicionX + 1, posicionY + 1, posicionX + tamanoCelda - 1, posicionY + 1, conAlfa(WHITE, 0.06f));

                int fichaActual = tablero.obtenerValor(fila, columna);
                if (fichaActual == 0 && !juegoTerminado && tablero.esMovimientoValido(fila, columna, turnoActual)) {
                    if (fila == filaHover && columna == columnaHover) {
                        // Vista previa: ficha fantasma flotando (se dibuja mas abajo)
                        DrawRectangle(posicionX, posicionY, tamanoCelda, tamanoCelda, Fade(WHITE, 0.12f + 0.05f * pulso));
                        filaFantasma = fila;
                        columnaFantasma = columna;
                    } else if (mostrarPista && fila == mejorFila && columna == mejorColumna) {
                        // Pista: anillos giratorios con brillo celeste
                        circuloDegradado(centroX, centroY, 30.0f + pulso * 6.0f, conAlfa(SKYBLUE, 0.45f), conAlfa(SKYBLUE, 0.0f));
                        float giro = t * 180.0f;
                        Vector2 centro = { (float)centroX, (float)centroY };
                        DrawRing(centro, 17.0f, 21.0f, giro, giro + 100.0f, 24, SKYBLUE);
                        DrawRing(centro, 17.0f, 21.0f, giro + 180.0f, giro + 280.0f, 24, SKYBLUE);
                        DrawCircle(centroX, centroY, 7.0f + pulso * 2.0f, WHITE);
                        DrawCircle(centroX, centroY, 5.0f + pulso * 2.0f, SKYBLUE);
                    } else {
                        // Punto de jugada valida que late en ola
                        float fase = 0.5f + 0.5f * sinf(t * 3.5f - (fila + columna) * 0.6f);
                        Color amarillo = Color{255, 225, 110, 255};
                        circuloDegradado(centroX, centroY, 14.0f + fase * 4.0f, conAlfa(amarillo, 0.1f + 0.3f * fase), conAlfa(amarillo, 0.0f));
                        DrawCircle(centroX, centroY, 5.0f + fase * 1.5f, conAlfa(amarillo, 0.85f));
                    }
                }
            }
        }

        // 4 puntos guia clasicos del tablero de Othello
        int colFin = tablero.getColumnas() - 2;
        int filaFin = tablero.getFilas() - 2;

        DrawCircle(bordeMadera + 2 * tamanoCelda,      margenSuperior + 2 * tamanoCelda,       4, Color{15, 65, 38, 255});
        DrawCircle(bordeMadera + colFin * tamanoCelda, margenSuperior + 2 * tamanoCelda,       4, Color{15, 65, 38, 255});
        DrawCircle(bordeMadera + 2 * tamanoCelda,      margenSuperior + filaFin * tamanoCelda, 4, Color{15, 65, 38, 255});
        DrawCircle(bordeMadera + colFin * tamanoCelda, margenSuperior + filaFin * tamanoCelda, 4, Color{15, 65, 38, 255});

        // --- FICHAS 3D (en capas: sombras, apoyadas, en el aire) ---
        for (int capa = 0; capa < 3; capa++) {
            for (int fila = 0; fila < tablero.getFilas(); fila++) {
                for (int columna = 0; columna < tablero.getColumnas(); columna++) {
                    EstadoFicha e = calcularEstadoFicha(fila, columna);
                    if (!e.visible) continue;
                    float cx = (float)(bordeMadera + columna * tamanoCelda + tamanoCelda / 2);
                    float cy = (float)(margenSuperior + fila * tamanoCelda + tamanoCelda / 2);
                    float radio = (tamanoCelda * 0.38) * e.escala;

                    if (capa == 0) {
                        dibujarSombraFicha(cx, cy, radio, e.angulo, e.elevacion, e.alfa);
                    } else if (capa == 1 && e.elevacion < 0.5f) {
                        dibujarCuerpoFicha(cx, cy, radio, e.angulo, e.frente, e.dorso, e.elevacion, e.alfa);
                    } else if (capa == 2 && e.elevacion >= 0.5f) {
                        dibujarCuerpoFicha(cx, cy, radio, e.angulo, e.frente, e.dorso, e.elevacion, e.alfa);
                    }
                }
            }
        }

        // Ficha fantasma flotando sobre la casilla del mouse
        if (filaFantasma >= 0) {
            float cx = (float)(bordeMadera + columnaFantasma * tamanoCelda + tamanoCelda / 2);
            float cy = (float)(margenSuperior + filaFantasma * tamanoCelda + tamanoCelda / 2);
            float elev = 12.0f + 3.0f * sinf(t * 4.0f);
            dibujarSombraFicha(cx, cy, 24.0f, 0.0f, elev, 0.5f);
            dibujarCuerpoFicha(cx, cy, 24.0f, 0.0f, turnoActual, turnoActual, elev, 0.6f);
        }

        // Onda expansiva al aterrizar la ficha
        if (ultimaFilaJugada >= 0) {
            float tr = (tiempoDesdeJugada - 0.16f) / 0.65f;
            if (tr > 0.0f && tr < 1.0f) {
                Vector2 c = { (float)(bordeMadera + ultimaColumnaJugada * tamanoCelda + tamanoCelda / 2),
                              (float)(margenSuperior + ultimaFilaJugada * tamanoCelda + tamanoCelda / 2) };
                float rr = 26.0f + tr * 34.0f;
                DrawRing(c, rr, rr + 3.0f, 0.0f, 360.0f, 48, conAlfa(dorado, (1.0f - tr) * 0.7f));
            }
        }

        dibujarParticulas(0);

        // Texto flotante "+N fichas volteadas"
        for (int i = 0; i < maxTextos; i++) {
            if (!textos[i].activo) continue;
            float r = textos[i].vida / 1.1f;
            const char* s = TextFormat("+%d", textos[i].cantidad);
            int w = MeasureText(s, 24);
            textoConSombra(s, (int)(textos[i].x - w / 2), (int)textos[i].y, 24, conAlfa(Color{255, 215, 90, 255}, limitar01(r * 2.0f)));
        }

        // --- MENSAJE Y BOTONES ---
        
        dibujarMensaje();
        dibujarBoton(botonMenu, "Menu", Color{75, 82, 98, 255}, Color{98, 108, 128, 255}, mouse);
        dibujarBoton(botonPista, "Pista", Color{38, 105, 195, 255}, Color{58, 130, 225, 255}, mouse);
        dibujarBoton(botonReiniciar, "Reiniciar", Color{175, 52, 62, 255}, Color{205, 72, 82, 255}, mouse);

        // --- CARTEL FINAL ---
        if (juegoTerminado) {
            float a = limitar01(tiempoFin * 3.0f);
            float s = rebote(tiempoFin * 2.2f);
            DrawRectangle(0, 0, anchoVentana, altoVentana, conAlfa(BLACK, 0.55f * a));

            Vector2 centro = { anchoVentana / 2.0f, altoVentana / 2.0f };

            // Rayos de luz girando detras del cartel
            for (int i = 0; i < 12; i++) {
                float ang = t * 15.0f + i * 30.0f;
                DrawCircleSector(centro, 420.0f, ang, ang + 12.0f, 6, conAlfa(dorado, 0.07f * a));
            }

            float w = 420.0f * s;
            float h = 236.0f * s;
            Rectangle cartel = { centro.x - w / 2, centro.y - h / 2, w, h };
            if (s > 0.02f) {
                DrawRectangleRounded(Rectangle{cartel.x - 8, cartel.y - 2, cartel.width + 16, cartel.height + 16}, 0.15f, 10, conAlfa(BLACK, 0.4f * a));
                DrawRectangleRounded(Rectangle{cartel.x - 3, cartel.y - 3, cartel.width + 6, cartel.height + 6}, 0.15f, 10, conAlfa(dorado, a));
                DrawRectangleRounded(cartel, 0.15f, 10, Color{28, 33, 44, 255});
                DrawRectangleRounded(Rectangle{cartel.x + 4, cartel.y + 4, cartel.width - 8, cartel.height * 0.4f}, 0.2f, 10, conAlfa(WHITE, 0.04f));
            }

            float ta = limitar01((tiempoFin - 0.3f) * 3.0f);
            if (ta > 0.0f) {
                int puntosNegras = jugadorNegro.getPuntaje();
                int puntosBlancas = jugadorBlanco.getPuntaje();

                string textoGanador = "EMPATE!";
                int ganador = 0;
                if (puntosNegras > puntosBlancas) { textoGanador = "GANA " + jugadorNegro.getNombre() + "!"; ganador = 1; }
                else if (puntosBlancas > puntosNegras) { textoGanador = "GANA " + jugadorBlanco.getNombre() + "!"; ganador = 2; }
                const char* tituloGanador = textoGanador.c_str();

                float arriba = centro.y - 118.0f;

                // Ficha(s) ganadora(s) girando en 3D
                float giro = t * 3.0f;
                float elev = 6.0f + 3.0f * sinf(t * 2.5f);
                if (ganador == 0) {
                    dibujarSombraFicha(centro.x - 26, arriba + 48, 20, giro, elev, ta);
                    dibujarCuerpoFicha(centro.x - 26, arriba + 48, 20, giro, 1, 1, elev, ta);
                    dibujarSombraFicha(centro.x + 26, arriba + 48, 20, giro + 1.0f, elev, ta);
                    dibujarCuerpoFicha(centro.x + 26, arriba + 48, 20, giro + 1.0f, 2, 2, elev, ta);
                } else {
                    dibujarSombraFicha(centro.x, arriba + 48, 22, giro, elev, ta);
                    dibujarCuerpoFicha(centro.x, arriba + 48, 22, giro, ganador, ganador, elev, ta);
                }

                int anchoTitulo = MeasureText(tituloGanador, 28);
                textoConSombra(tituloGanador, (int)(centro.x - anchoTitulo / 2), (int)(arriba + 82), 28, conAlfa(Color{250, 210, 80, 255}, ta));

                const char* marcador = TextFormat("Marcador final: %d - %d", puntosNegras, puntosBlancas);
                int anchoMarcador = MeasureText(marcador, 21);
                textoConSombra(marcador, (int)(centro.x - anchoMarcador / 2), (int)(arriba + 122), 21, conAlfa(RAYWHITE, ta));

                // Barra de proporcion final
                int totalFinal = puntosNegras + puntosBlancas;
                float fn = (totalFinal > 0) ? (float)puntosNegras / totalFinal : 0.5f;
                Rectangle barra = { centro.x - 150.0f, arriba + 156.0f, 300.0f, 10.0f };
                DrawRectangleRounded(Rectangle{barra.x - 2, barra.y - 2, barra.width + 4, barra.height + 4}, 1.0f, 8, conAlfa(dorado, 0.6f * ta));
                DrawRectangleRounded(barra, 1.0f, 8, conAlfa(Color{20, 20, 26, 255}, ta));
                DrawRectangleRounded(Rectangle{barra.x + barra.width * fn, barra.y, barra.width * (1.0f - fn), barra.height}, 1.0f, 8, conAlfa(Color{235, 237, 242, 255}, ta));

                const char* aviso = "Presiona 'Reiniciar' para jugar otra vez";
                int anchoAviso = MeasureText(aviso, 16);
                DrawText(aviso, (int)(centro.x - anchoAviso / 2), (int)(arriba + 190), 16, conAlfa(LIGHTGRAY, ta * (0.6f + 0.4f * pulso)));
            }
        }
        
        // Mantener el boton Reiniciar brillante encima del fondo oscuro
        dibujarBoton(botonReiniciar, "Reiniciar", Color{175, 52, 62, 255}, Color{205, 72, 82, 255}, mouse);
        

        dibujarParticulas(1); // confeti encima de todo

        EndDrawing();
    }

public:
    Juego() {
        // --- Inicializacion de efectos visuales (nuevo) ---
        for (int i = 0; i < maxParticulas; i++) particulas[i].activa = false;
        for (int i = 0; i < maxTextos; i++) textos[i].activo = false;
        tiempoVisual = 0.0f;
        luzX = anchoVentana * 0.5f;
        luzY = margenSuperior - 140.0f;
        puntajeVisualNegro = 2.0f;
        puntajeVisualBlanco = 2.0f;
        filaVista = -1;
        columnaVista = -1;
        tiempoDesdeJugada = 10.0f;
        chispasLanzadas = true;
        volteadasPendientes = 0;
        finVisto = false;
        tiempoFin = 0.0f;
        tiempoMensaje = 0.0f;
        turnoVisto = 1;
        turnoAnteriorVisual = 1;
        giroTurno = 1.0f;

        // --- Original ---
        jugadorNegro.configurar("Negras", 1);
        jugadorBlanco.configurar("Blancas", 2);
        enMenu = true;
     contraCPU = false;
     tiempoEsperaCPU = 0.0f;
     textoNombre1 = "Jugador 1";
     textoNombre2 = "Jugador 2";
     cajaActiva = 1;

     float centroX = anchoVentana / 2.0f;
     botonModo2J  = { centroX - 175, 240, 165, 40 };
     botonModoCPU = { centroX + 10,  240, 165, 40 };
     cajaNombre1  = { centroX - 175, 330, 350, 42 };
     cajaNombre2  = { centroX - 175, 415, 350, 42 };
     botonEmpezar = { centroX - 100, 505, 200, 46 };

     botonMenu      = { (float)(anchoVentana - 295), 75, 75, 30 };
     botonPista     = { (float)(anchoVentana - 210), 75, 80, 30 };
     botonReiniciar = { (float)(anchoVentana - 120), 75, 96, 30 };
        reiniciar();
    }

    void reiniciar() {
        tablero.inicializar();
        turnoActual =1;
        juegoTerminado =false;
        mostrarPista =false;
        tiempoEsperaCPU =0.0f;
        ultimaFilaJugada =-1;
        ultimaColumnaJugada = -1;
        mensajeEstado = "Haz clic en una casilla marcada";

        // Limpiar confeti, chispas y textos flotantes de la partida anterior
        for (int i=0;i<maxParticulas;i++) particulas[i].activa=false;
        for (int i= 0; i<maxTextos;i++) textos[i].activo=false;
        finVisto=false;
        tiempoFin=0.0f;
        filaVista=-1;
        columnaVista=-1;
        chispasLanzadas=true;

        for (int fila = 0; fila < tablero.getFilas(); fila++) {
            for (int columna = 0; columna<tablero.getColumnas();columna++) {
                tableroAnterior[fila][columna]=tablero.obtenerValor(fila,columna);
                progresoVolteo[fila][columna]=1.0f;
            }
        }

        tablero.calcularMovimientosValidos(turnoActual);
        actualizarPuntajes();
    }

    void iniciar() {
        SetConfigFlags(FLAG_MSAA_4X_HINT|FLAG_VSYNC_HINT);
        InitWindow(anchoVentana,altoVentana,"Othello-Proyecto Final Programacion I");
        SetTargetFPS(60);

        while (!WindowShouldClose()) {
            actualizar();
            dibujar();
        }

        CloseWindow();
    }
};