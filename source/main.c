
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
    int x, y, w, h;
} Plataforma;

static Plataforma plataformas[] = {
    {35, 125, 55, 8},
    {115, 100, 55, 8},
    {190, 75, 50, 8}
};

static void rectangulo(u16 *pantalla, int x, int y,
                       int w, int h, u16 color) {
    for (int j = 0; j < h; j++) {
        for (int i = 0; i < w; i++) {
            pantalla[(y + j) * ANCHO + (x + i)] = color;
        }
    }
}

int main(void) {
    videoSetMode(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);

    u16 *pantalla = bgGetGfxPtr(3);

    rectangulo(pantalla, 0, 0, ANCHO, SUELO_Y, FONDO);
    rectangulo(pantalla, 0, SUELO_Y,
               ANCHO, ALTO - SUELO_Y, SUELO);

    for (int i = 0; i < 3; i++) {
        rectangulo(pantalla,
            plataformas[i].x,
            plataformas[i].y,
            plataformas[i].w,
            plataformas[i].h,
            PLATAFORMA);
    }

    int x = 120;
    int y = SUELO_Y - TAM;
    int vy = 0;
    int en_suelo = 1;

    rectangulo(pantalla, x, y, TAM, TAM, COLOR);

    while (1) {
        scanKeys();

        int pulsado = keysHeld();
        int nuevo = keysDown();

        int nx = x;

        if (pulsado & KEY_LEFT) nx -= 2;
        if (pulsado & KEY_RIGHT) nx += 2;

        if (nx < 0) nx = 0;
        if (nx > ANCHO - TAM) nx = ANCHO - TAM;

        if ((nuevo & KEY_A) && en_suelo) {
            vy = -9;
            en_suelo = 0;
        }

        vy += 1;
        if (vy > 8) vy = 8;

        int ny = y + vy;
        int aterrizo = 0;

        if (ny < 0) {
            ny = 0;
            vy = 0;
        }

        if (vy >= 0) {
            for (int i = 0; i < 3; i++) {
                Plataforma p = plataformas[i];

                if (x + TAM > p.x &&
                    x < p.x + p.w &&
                    y + TAM <= p.y &&
                    ny + TAM >= p.y) {

                    ny = p.y - TAM;
                    vy = 0;
                    aterrizo = 1;
                    break;
                }
            }
        }

        if (ny >= SUELO_Y - TAM) {
            ny = SUELO_Y - TAM;
            vy = 0;
            aterrizo = 1;
        }

        en_suelo = aterrizo;

        swiWaitForVBlank();

        if (nx != x || ny != y) {
    // Borrar la posición anterior del personaje
    rectangulo(pantalla, x, y, TAM, TAM, FONDO);

    // Restaurar las plataformas
    for (int i = 0; i < 3; i++) {
        rectangulo(pantalla,
            plataformas[i].x,
            plataformas[i].y,
            plataformas[i].w,
            plataformas[i].h,
            PLATAFORMA);
    }

    // Actualizar posición
    x = nx;
    y = ny;

    // Dibujar al personaje
    rectangulo(pantalla, x, y, TAM, TAM, COLOR);
}}
    }

    return 0;
}
