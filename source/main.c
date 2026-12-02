
#include <nds.h>

int main(void) {
    consoleDemoInit();

    iprintf("========================\n");
    iprintf(" FLIPANTE AVENTURA\n");
    iprintf("    DE NINO PALO\n");
    iprintf("========================\n\n");

    iprintf("PROTOTIPO 0.1\n\n");

    iprintf("ZONA:\n");
    iprintf("Bosque de los Susurros\n\n");

    iprintf("VIDA: 5 MASCARAS\n");
    iprintf("ENERGIA: 100\n\n");

    iprintf("Preparando aventura...");

    while (1) {
        scanKeys();
        swiWaitForVBlank();
    }

    return 0;
}

