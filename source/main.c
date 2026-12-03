
#include <nds.h>
#include "gfx/caminar.h"

#define ANCHO 256
#define ALTO 192

#define TAM_ANCHO 32
#define TAM_ALTO 56

#define SUELO_Y 160

#define FONDO ARGB16(1, 3, 8, 5)
#define SUELO ARGB16(1, 20, 12, 6)
#define PLATAFORMA ARGB16(1, 18, 24, 12)

typedef struct {
    int x, y, w, h;
} Plataforma;

static Plataforma plataformas[] = {
    {35, 125, 55, 8},
    {115, 100, 55, 8},
    {190, 75, 50, 8}
};

#define NUM_PLATAFORMAS 3

static void rectangulo(
    u16 *pantalla,
    int x, int y,
    int w, int h,
    u16 color
) {
    for (int j = 0; j < h; j++) {
        for (int i = 0; i < w; i++) {
            int px = x + i;
            int py = y + j;

            if (px >= 0 && px < ANCHO &&
                py >= 0 && py < ALTO) {
                pantalla[py * ANCHO + px] = color;
            }
        }
    }
}

static void dibujarPlataformas(u16 *pantalla) {
    for (int i = 0; i < NUM_PLATAFORMAS; i++) {
        rectangulo(
            pantalla,
            plataformas[i].x,
            plataformas[i].y,
            plataformas[i].w,
            plataformas[i].h,
            PLATAFORMA
        );
    }
}

static void dibujarPersonaje(
    u16 *pantalla,
    int x, int y,
    int frame,
    int derecha
) {
    if (frame < 0 || frame >= CAMINAR_FRAMES)
        frame = 0;

    for (int fila = 0; fila < CAMINAR_ALTO; fila++) {
        for (int columna = 0; columna < CAMINAR_W; columna++) {

            int origen = derecha
                ? columna
                : CAMINAR_W - 1 - columna;

            u16 pixel =
                caminar[frame][fila * CAMINAR_W + origen];

            // El color 0 es transparente.
            if (pixel == 0)
                continue;

            int px = x + columna;
            int py = y + fila;

            if (px >= 0 && px < ANCHO &&
                py >= 0 && py < ALTO) {
                pantalla[py * ANCHO + px] = pixel;
            }
        }
    }
}

static void restaurarEscenario(
    u16 *pantalla,
    int x, int y
) {
    rectangulo(
        pantalla,
        x, y,
        TAM_ANCHO, TAM_ALTO,
        FONDO
    );

    dibujarPlataformas(pantalla);
}

int main(void) {

    videoSetMode(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);

    bgInit(
        3,
        BgType_Bmp16,
        BgSize_B16_256x256,
        0,
        0
    );

    u16 *pantalla = bgGetGfxPtr(3);

    // Dibujar escenario.
    rectangulo(
        pantalla,
        0, 0,
        ANCHO, SUELO_Y,
        FONDO
    );

    rectangulo(
        pantalla,
        0, SUELO_Y,
        ANCHO, ALTO - SUELO_Y,
        SUELO
    );

    dibujarPlataformas(pantalla);

    // Posición inicial.
    int x = 112;
    int y = SUELO_Y - TAM_ALTO;

    int vy = 0;
    int en_suelo = 1;
    int derecha = 1;

    // Animación de caminar.
    int frame_actual = 0;
    int contador_animacion = 0;

    dibujarPersonaje(
        pantalla,
        x, y,
        frame_actual,
        derecha
    );

    while (1) {

        scanKeys();

        int pulsado = keysHeld();
        int nuevo = keysDown();

        int nx = x;
        int direccion_anterior = derecha;

        // Movimiento lateral.
        if (pulsado & KEY_LEFT) {
            nx -= 2;
            derecha = 0;
        }

        if (pulsado & KEY_RIGHT) {
            nx += 2;
            derecha = 1;
        }

        if (nx < 0)
            nx = 0;

        if (nx > ANCHO - TAM_ANCHO)
            nx = ANCHO - TAM_ANCHO;

        // Animación de siete fotogramas.
        int frame_nuevo = frame_actual;

        if (nx != x && en_suelo) {
            contador_animacion++;

            if (contador_animacion >= 7) {
                frame_nuevo++;

                if (frame_nuevo >= CAMINAR_FRAMES)
                    frame_nuevo = 0;

                contador_animacion = 0;
            }
        } else if (!en_suelo) {
            contador_animacion = 0;
            frame_nuevo = 0;
        } else {
            contador_animacion = 0;
            frame_nuevo = 0;
        }

        // Salto.
        if ((nuevo & KEY_A) && en_suelo) {
            vy = -9;
            en_suelo = 0;
        }

        // Gravedad.
        vy += 1;

        if (vy > 8)
            vy = 8;

        int ny = y + vy;
        int aterrizo = 0;

        if (ny < 0) {
            ny = 0;
            vy = 0;
        }

        // Colisiones con plataformas al caer.
        if (vy >= 0) {
            for (int i = 0; i < NUM_PLATAFORMAS; i++) {

                Plataforma p = plataformas[i];

                if (
                    nx + TAM_ANCHO > p.x &&
                    nx < p.x + p.w &&
                    y + TAM_ALTO <= p.y &&
                    ny + TAM_ALTO >= p.y
                ) {
                    ny = p.y - TAM_ALTO;
                    vy = 0;
                    aterrizo = 1;
                    break;
                }
            }
        }

        // Colisión con el suelo.
        if (ny >= SUELO_Y - TAM_ALTO) {
            ny = SUELO_Y - TAM_ALTO;
            vy = 0;
            aterrizo = 1;
        }

        en_suelo = aterrizo;

        swiWaitForVBlank();

        // Redibujar solamente cuando algo cambió.
        if (
            nx != x ||
            ny != y ||
            frame_nuevo != frame_actual ||
            derecha != direccion_anterior
        ) {
            restaurarEscenario(pantalla, x, y);

            x = nx;
            y = ny;
            frame_actual = frame_nuevo;

            dibujarPersonaje(
                pantalla,
                x, y,
                frame_actual,
                derecha
            );
        }
    }

    return 0;
}
