#include <nds.h>
#include <stdio.h>

static PrintConsole topConsole;
static PrintConsole bottomConsole;

int main(void) {
    // Initialize both DS screens explicitly so the diagnostic is visible
    // regardless of which display the emulator maps as the primary screen.
    videoSetMode(MODE_0_2D);
    videoSetModeSub(MODE_0_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankC(VRAM_C_SUB_BG);

    consoleInit(&topConsole, 0, BgType_Text4bpp, BgSize_T_256x256,
                31, 0, true, true);
    consoleInit(&bottomConsole, 0, BgType_Text4bpp, BgSize_T_256x256,
                31, 0, false, true);

    consoleSelect(&topConsole);
    iprintf("DIAGNOSTICO DS - PANTALLA SUPERIOR\n");
    iprintf("----------------------------------\n");
    iprintf("ARM9 inicio correctamente?\n");
    iprintf("Prueba botones A, B y START.\n");

    consoleSelect(&bottomConsole);
    iprintf("DIAGNOSTICO DS - PANTALLA INFERIOR\n");
    iprintf("----------------------------------\n");
    iprintf("Si ves este texto, la consola\n");
    iprintf("y el motor de video funcionan.\n");

    unsigned int ticks = 0;
    while (pmMainLoop()) {
        scanKeys();
        int down = keysDown();

        if (down & KEY_A) {
            consoleSelect(&bottomConsole);
            iprintf("Boton A detectado\n");
        }
        if (down & KEY_B) {
            consoleSelect(&bottomConsole);
            iprintf("Boton B detectado\n");
        }
        if (down & KEY_START) {
            consoleSelect(&bottomConsole);
            iprintf("START detectado\n");
        }

        if ((++ticks % 60) == 0) {
            consoleSelect(&topConsole);
            iprintf("ARM9 activo: %u s\n", ticks / 60);
        }
        swiWaitForVBlank();
    }
    return 0;
}
