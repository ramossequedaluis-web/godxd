
#include <nds.h>

#define ANCHO 256
#define ALTO 192
#define TAM 16
#define SUELO_Y 160

#define FONDO ARGB16(1, 3, 8, 5)
#define SUELO ARGB16(1, 20, 12, 6)
#define PLATAFORMA ARGB16(1, 18, 24, 12)

#define MASCARA ARGB16(1, 30, 30, 27)
#define OJOS ARGB16(1, 2, 3, 7)
#define CAPA ARGB16(1, 4, 5, 10)
#define DETALLE ARGB16(1, 9, 15, 18)

typedef struct {
    int x;
    int y;
    int w;
    int h;
} Plataforma;

// Plataformas
static Plataforma plataformas[] = {
    {35, 125, 55, 8},
    {115, 100, 55, 8},
    {190, 75, 50, 8}
};

#define NUM_PLATAFORMAS 3

// Sprite del protagonista
// . = transparente
// W = mascara
// E = ojos
// D = capa
// C = detalle de capa

static const char personaje[TAM][TAM + 1] = {
    "....W......W....",
    "...WW........WW.",
    "..WW..........WW",
    "..WWWWWWWWWWWW..",
    ".WWWWWWWWWWWWWW.",
    ".WWWWWWWWWWWWWW.",
    ".WWWEEEWWEEEWWW.",
    ".WWWWWWWWWWWWWW.",
    "..WWWWWWWWWWWW..",
    "...WWWWWWWWWW...",
    "....DDCCCCDD....",
    "...DDCCDDCCDD...",
    "..DDDDCCCCDDDD..",
    ".DDDDDDDDDDDDDD.",
    ".DD..DDDD..DD...",
    "..D...DD..D....."
};

// Dibujar un rectangulo
static void rectangulo(u16 *pantalla, int x, int y,
                       int w, int h, u16 color) {

    for (int j = 0; j < h; j++) {
        for (int i = 0; i < w; i++) {
            pantalla[(y + j) * ANCHO + (x + i)] = color;
        }
    }
}

// Dibujar plataformas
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

// Dibujar protagonista
static void dibujarPersonaje(u16 *pantalla, int x, int y) {

    for (int fila = 0; fila < TAM; fila++) {
        for (int columna = 0; columna < TAM; columna++) {

            char pixel = personaje[fila][columna];
            u16 color;

            if (pixel == '.') {
                continue;
            }
            else if (pixel == 'W') {
                color = MASCARA;
            }
            else if (pixel == 'E') {
                color = OJOS;
            }
            else if (pixel == 'C') {
                color = DETALLE;
            }
            else {
                color = CAPA;
            }

            pantalla[(y + fila) * ANCHO + (x + columna)] = color;
        }
    }
}

// Restaurar escenario donde estaba el personaje
static void restaurarEscenario(u16 *pantalla, int x, int y) {

    rectangulo(pantalla, x, y, TAM, TAM, FONDO);

    // Restaurar plataformas
    dibujarPlataformas(pantalla);
}

int main(void) {

    videoSetMode(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);

    bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);

    u16 *pantalla = bgGetGfxPtr(3);

    // Escenario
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

    // Posicion inicial
    int x = 120;
    int y = SUELO_Y - TAM;

    int vy = 0;
    int en_suelo = 1;

    dibujarPersonaje(pantalla, x, y);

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

        int ny = y + vy;
        int aterrizo = 0;

        // Limite superior
        if (ny < 0) {
            ny = 0;
            vy = 0;
        }

        // Colisiones con plataformas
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

        // Colision con suelo
        if (ny >= SUELO_Y - TAM) {

            ny = SUELO_Y - TAM;
            vy = 0;
            aterrizo = 1;
        }

        en_suelo = aterrizo;

        swiWaitForVBlank();

        // Actualizar personaje
        if (nx != x || ny != y) {

            restaurarEscenario(pantalla, x, y);

            x = nx;
            y = ny;

            dibujarPersonaje(pantalla, x, y);
        }
    }

    return 0;
}
