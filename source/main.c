
#include <nds.h>

#define ANCHO 256
#define ALTO 192
#define TAM 16
#define SUELO_Y 160

#define FONDO ARGB16(1, 3, 8, 5)
#define SUELO ARGB16(1, 20, 12, 6)
#define COLOR ARGB16(1, 31, 31, 31)
#define PLATAFORMA ARGB16(1, 18, 24, 12)

typedef struct {
    int x;
    int y;
    int w;
    int h;
} Plataforma;

// Plataformas del primer escenario
static Plataforma plataformas[] = {
    {35, 125, 55, 8},
    {115, 100, 55, 8},
    {190, 75, 50, 8}
};

#define NUM_PLATAFORMAS \
    (sizeof(plataformas) / sizeof(plataformas[0]))

// Dibujar un rectangulo
static void rectangulo(u16 *pantalla, int x, int y,
                       int w, int h, u16 color) {
    for (int j = 0; j < h; j++) {
        for (int i = 0; i < w; i++) {
            pantalla[(y + j) * ANCHO + (x + i)] = color;
        }
    }
}

// Dibujar todas las plataformas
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

int main(void) {

    // Configurar pantalla
    videoSetMode(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);

    bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);

    u16 *pantalla = bgGetGfxPtr(3);

    // Dibujar escenario
    rectangulo(pantalla, 0, 0, ANCHO, SUELO_Y, FONDO);

    rectangulo(
        pantalla,
        0,
        SUELO_Y,
        ANCHO,
        ALTO - SUELO_Y,
        SUELO
    );

    dibujarPlataformas(pantalla);

    // Posicion inicial del personaje
    int x = 120;
    int y = SUELO_Y - TAM;

    int vy = 0;
    int en_suelo = 1;

    rectangulo(pantalla, x, y, TAM, TAM, COLOR);

    // Bucle principal
    while (1) {

        scanKeys();

        int pulsado = keysHeld();
        int nuevo = keysDown();

        // Movimiento horizontal
        int nx = x;

        if (pulsado & KEY_LEFT) {
            nx -= 2;
        }

        if (pulsado & KEY_RIGHT) {
            nx += 2;
        }

        // Limites de pantalla
        if (nx < 0) {
            nx = 0;
        }

        if (nx > ANCHO - TAM) {
            nx = ANCHO - TAM;
        }

        // Salto
        if ((nuevo & KEY_A) && en_suelo) {
            vy = -9;
            en_suelo = 0;
        }

        // Gravedad
        vy += 1;

        if (vy > 8) {
            vy = 8;
        }

        // Movimiento vertical
        int ny = y + vy;
        int aterrizo = 0;

        // Limite superior
        if (ny < 0) {
            ny = 0;
            vy = 0;
        }

        // Colision con plataformas
        if (vy >= 0) {

            for (int i = 0; i < NUM_PLATAFORMAS; i++) {

                Plataforma p = plataformas[i];

                if (nx + TAM > p.x &&
                    nx < p.x + p.w &&
                    y + TAM <= p.y &&
                    ny + TAM >= p.y) {

                    ny = p.y - TAM;
                    vy = 0;
                    aterrizo = 1;

                    break;
                }
            }
        }

        // Colision con el suelo
        if (ny >= SUELO_Y - TAM) {
            ny = SUELO_Y - TAM;
            vy = 0;
            aterrizo = 1;
        }

        en_suelo = aterrizo;

        // Esperar actualizacion de pantalla
        swiWaitForVBlank();

        // Actualizar dibujo
        if (nx != x || ny != y) {

            // Borrar personaje anterior
            rectangulo(
                pantalla,
                x,
                y,
                TAM,
                TAM,
                FONDO
            );

            // Restaurar plataformas que pudieron borrarse
            dibujarPlataformas(pantalla);

            // Actualizar posicion
            x = nx;
            y = ny;

            // Dibujar personaje nuevo
            rectangulo(
                pantalla,
                x,
                y,
                TAM,
                TAM,
                COLOR
            );
        }
    }

    return 0;
}
