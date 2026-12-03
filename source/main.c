
#include <nds.h>

#define ANCHO 256
#define ALTO 192
#define TAM 32
#define SUELO_Y 160

#define FONDO ARGB16(1, 3, 8, 5)
#define SUELO ARGB16(1, 20, 12, 6)
#define PLATAFORMA ARGB16(1, 18, 24, 12)

#define MASCARA ARGB16(1, 30, 30, 28)
#define SOMBRA ARGB16(1, 22, 24, 25)
#define OJO ARGB16(1, 1, 1, 3)
#define BORDE ARGB16(1, 2, 3, 8)
#define CAPA ARGB16(1, 5, 8, 19)
#define CAPA_CLARA ARGB16(1, 10, 16, 31)
#define TURQUESA ARGB16(1, 12, 21, 25)

typedef struct {
    int x, y, w, h;
} Plataforma;

static Plataforma plataformas[] = {
    {35, 125, 55, 8},
    {115, 100, 55, 8},
    {190, 75, 50, 8}
};

#define NUM_PLATAFORMAS 3

// Sprite de perfil.
// . transparente
// O contorno
// W mascara
// S sombra de mascara
// E ojo
// B capa
// C sombra clara
// T detalle turquesa

static const char sprite[2][32][33] = {

    // FOTOGRAMA 1
    {
        "................................",
        "...........................O....",
        "........O...............OOOOO...",
        ".....OOOOO..............OOOWO...",
        ".....OOWOOO..............OWWOO..",
        "....OOWWWO...............OWWOO..",
        "....OOWWWO...............WWWO...",
        "....OOWWW....OOOOOOO....OWWOO...",
        ".....OOWWW.OOWWWWWWWOO..WWWOO...",
        ".....OOOWOOWWWWWWWWWWWOOWWOO....",
        "......OOOOWWWWWWWWWWWWWOOOOO....",
        ".......OOWWWWWWWWWWWWWWO.O.....",
        ".......OWWWWWWWWWWWWWWWWWW......",
        "......OWWWWWWWWWWWWWWWWWWWO.....",
        "......OWWWWWWWWWWWWWWEEWWWW......",
        "......OWWWWWWWWWWWWWEEEEWWW......",
        "......OWWWWWWWWWWWWWEEEEWWWW.....",
        "......OWWWWWWWWWWWWWEEEEWWW......",
        "......OOWWWWWWWWWWWWWEEWWWW......",
        ".......OOWWWWWWWWWWWWWWWWW.........",
        ".......OOOOOOOOOOOOOOOOWWW..........",
        ".......OOCCCCCCCCCCCCCOOOOO.........",
        "......OOOCCCCCCCCCCCCCCCOOOO........",
        ".....OOOOOOOOOCCCCCCCOOOOBBO........",
        ".....OOBBCBBOOOOOOOOBBTOBBBOO.......",
        "....OOOBCBBBTBBCBBBBBBBTBBBBOO......",
        "....OOOBCBBBBBCBBBBBBBBTBBBOOO.......",
        ".....OOBCBBBBBCBBBBBBBTBBBBOO........",
        ".....OOOOCCBBBCCBBBBBTBBBBOOO.........",
        "........OOOCCOOOCCOOOOOOOOOOO.........",
        "..........OOOOOOOOO.....O.............",
        "................O....................."
    },

    // FOTOGRAMA 2: cambia la posicion de los pies
    {
        "................................",
        "...........................O....",
        "........O...............OOOOO...",
        ".....OOOOO..............OOOWO...",
        ".....OOWOOO..............OWWOO..",
        "....OOWWWO...............OWWOO..",
        "....OOWWWO...............WWWO...",
        "....OOWWW....OOOOOOO....OWWOO...",
        ".....OOWWW.OOWWWWWWWOO..WWWOO...",
        ".....OOOWOOWWWWWWWWWWWOOWWOO....",
        "......OOOOWWWWWWWWWWWWWOOOOO....",
        ".......OOWWWWWWWWWWWWWWO.O.....",
        ".......OWWWWWWWWWWWWWWWWWW......",
        "......OWWWWWWWWWWWWWWWWWWWO.....",
        "......OWWWWWWWWWWWWWWEEWWWW......",
        "......OWWWWWWWWWWWWWEEEEWWW......",
        "......OWWWWWWWWWWWWWEEEEWWWW.....",
        "......OWWWWWWWWWWWWWEEEEWWW......",
        "......OOWWWWWWWWWWWWWEEWWWW......",
        ".......OOWWWWWWWWWWWWWWWWW.........",
        ".......OOOOOOOOOOOOOOOOWWW..........",
        ".......OOCCCCCCCCCCCCCOOOOO.........",
        "......OOOCCCCCCCCCCCCCCCOOOO........",
        ".....OOOOOOOOOCCCCCCCOOOOBBO........",
        ".....OOBBCBBOOOOOOOOBBTOBBBOO.......",
        "....OOOBCBBBTBBCBBBBBBBTBBBBOO......",
        ".....OOBCBBBBBCBBBBBBBBTBBBOOO.......",
        "......OOOOCCBBBCCBBBBBTBBBBOOO........",
        ".........OOOCCOOOCCOOOOOOOOOO..........",
        ".........OOOOOOOOO.....O..............",
        "...............O......................",
        "................................"
    }
};

// Dibujar rectangulo
static void rectangulo(
    u16 *pantalla,
    int x, int y,
    int w, int h,
    u16 color
) {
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
static void dibujarPersonaje(
    u16 *pantalla,
    int x, int y,
    int frame,
    int derecha
) {
    for (int fila = 0; fila < TAM; fila++) {
        for (int columna = 0; columna < TAM; columna++) {

            int origen = derecha ? columna : TAM - 1 - columna;
            char pixel = sprite[frame][fila][origen];

            u16 color;

            if (pixel == '.') continue;

            switch (pixel) {
                case 'W': color = MASCARA; break;
                case 'S': color = SOMBRA; break;
                case 'E': color = OJO; break;
                case 'O': color = BORDE; break;
                case 'C': color = CAPA_CLARA; break;
                case 'T': color = TURQUESA; break;
                default:  color = CAPA; break;
            }

            pantalla[(y + fila) * ANCHO + (x + columna)] = color;
        }
    }
}

// Restaurar escenario anterior
static void restaurarEscenario(
    u16 *pantalla,
    int x, int y
) {
    rectangulo(pantalla, x, y, TAM, TAM, FONDO);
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
        0, SUELO_Y,
        ANCHO, ALTO - SUELO_Y,
        SUELO
    );

    dibujarPlataformas(pantalla);

    // Posicion inicial
    int x = 112;
    int y = SUELO_Y - TAM;

    int vy = 0;
    int en_suelo = 1;
    int derecha = 1;

    // Animacion
    int frame_actual = 0;
    int contador_animacion = 0;

    dibujarPersonaje(pantalla, x, y, frame_actual, derecha);

    while (1) {

        scanKeys();

        int pulsado = keysHeld();
        int nuevo = keysDown();

        int nx = x;

        // Movimiento lateral
        if (pulsado & KEY_LEFT) {
            nx -= 2;
            derecha = 0;
        }

        if (pulsado & KEY_RIGHT) {
            nx += 2;
            derecha = 1;
        }

        if (nx < 0) nx = 0;
        if (nx > ANCHO - TAM) nx = ANCHO - TAM;

        // Animacion al caminar
        int frame_nuevo = frame_actual;

        if (nx != x && en_suelo) {
            contador_animacion++;

            if (contador_animacion >= 8) {
                frame_nuevo = 1 - frame_actual;
                contador_animacion = 0;
            }
        } else {
            frame_nuevo = 0;
            contador_animacion = 0;
        }

        // Salto
        if ((nuevo & KEY_A) && en_suelo) {
            vy = -9;
            en_suelo = 0;
        }

        // Gravedad
        vy += 1;
        if (vy > 8) vy = 8;

        int ny = y + vy;
        int aterrizo = 0;

        // Limite superior
        if (ny < 0) {
            ny = 0;
            vy = 0;
        }

        // Colisiones con plataformas al caer
        if (vy >= 0) {
            for (int i = 0; i < NUM_PLATAFORMAS; i++) {

                Plataforma p = plataformas[i];

                if (
                    nx + TAM > p.x &&
                    nx < p.x + p.w &&
                    y + TAM <= p.y &&
                    ny + TAM >= p.y
                ) {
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

        // Actualizar dibujo
        if (
            nx != x ||
            ny != y ||
            frame_nuevo != frame_actual ||
            derecha != 0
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
