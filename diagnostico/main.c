#include <nds.h>
#include <stdio.h>

int main(void) {
    // Use the standard libnds demo console exactly as in the official examples.
    consoleDemoInit();

    iprintf("\x1b[2J");
    iprintf("DIAGNOSTICO DS\n");
    iprintf("------------------------------\n");
    iprintf("Si puedes leer esto, ARM9 inicio.\n");
    iprintf("Prueba los botones A, B y START.\n\n");

    unsigned int ticks = 0;
    while (pmMainLoop()) {
        scanKeys();
        int down = keysDown();

        if (down & KEY_A) iprintf("Boton A detectado\n");
        if (down & KEY_B) iprintf("Boton B detectado\n");
        if (down & KEY_START) iprintf("START detectado\n");

        if ((++ticks % 60) == 0) {
            iprintf("ARM9 activo: %u s\n", ticks / 60);
        }
        swiWaitForVBlank();
    }

    return 0;
}
