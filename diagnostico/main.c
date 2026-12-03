#include <nds.h>
#include <stdio.h>

int main(void) {
    consoleDemoInit();
    iprintf("\x1b[2J");
    iprintf("DIAGNOSTICO DS\n");
    iprintf("----------------\n");
    iprintf("Si puedes leer esto, ARM9 arranco.\n");
    iprintf("La pantalla y el texto funcionan.\n\n");
    iprintf("Pulsa A, B o START.\n");
    unsigned int ticks = 0;
    while (1) {
        scanKeys();
        int down = keysDown();
        swiWaitForVBlank();
        if (down & KEY_A) iprintf("Boton A detectado\n");
        if (down & KEY_B) iprintf("Boton B detectado\n");
        if (down & KEY_START) iprintf("START detectado\n");
        if ((++ticks % 60) == 0) iprintf("ARM9 activo: %u s\n", ticks / 60);
    }
    return 0;
}
