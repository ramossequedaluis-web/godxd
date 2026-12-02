
#include <nds.h>
#include <stdio.h>

int main(void) {
    consoleDemoInit();

    printf("========================\n");
    printf(" FLIPANTE AVENTURA\n");
    printf("    DE NINO PALO\n");
    printf("========================\n\n");

    printf("PROTOTIPO 0.1\n\n");

    printf("ZONA:\n");
    printf("Bosque de los Susurros\n\n");

    printf("VIDA: 5 MASCARAS\n");
    printf("ENERGIA: 100\n\n");

    printf("Preparando aventura...");

    while (1) {
        scanKeys();
        swiWaitForVBlank();
    }

    return 0;
}

