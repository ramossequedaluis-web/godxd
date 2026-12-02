#include <nds.h>

#define ANCHO 256
#define ALTO 192
#define TAM 16

#define FONDO ARGB16(1, 3, 8, 5)
#define COLOR ARGB16(1, 31, 31, 31)

static void dibujar(u16 *pantalla, int x, int y, u16 color) {
    for (int j = 0; j < TAM; j++) {
        for (int i = 0; i < TAM; i++) {
            pantalla[(y + j) * ANCHO + (x + i)] = color;
        }
    }
}

int main(void) {
    videoSetMode(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);

    u16 *pantalla = bgGetGfxPtr(3);

    for (int i = 0; i < ANCHO * ALTO; i++) {
        pantalla[i] = FONDO;
    }

    int x = 120;
    int y = 88;

    dibujar(pantalla, x, y, COLOR);

    while (1) {
        scanKeys();
        int pulsado = keysHeld();

        int nx = x;
        int ny = y;

        if (pulsado & KEY_LEFT)  nx -= 2;
        if (pulsado & KEY_RIGHT) nx += 2;
        if (pulsado & KEY_UP)    ny -= 2;
        if (pulsado & KEY_DOWN)  ny += 2;

        if (nx < 0) nx = 0;
        if (nx > ANCHO - TAM) nx = ANCHO - TAM;
        if (ny < 0) ny = 0;
        if (ny > ALTO - TAM) ny = ALTO - TAM;

        swiWaitForVBlank();

        if (nx != x || ny != y) {
            dibujar(pantalla, x, y, FONDO);
            x = nx;
            y = ny;
            dibujar(pantalla, x, y, COLOR);
        }
    }

    return 0;
}
