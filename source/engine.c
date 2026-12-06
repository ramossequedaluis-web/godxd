#include "engine.h"
#include <nds/arm9/console.h>
#include <stdio.h>

static PrintConsole topConsole, bottomConsole;

void engineInit(Game *game) {
    consoleInit(&topConsole, 0, BgType_Text4bpp, BgSize_T_256x256, 31, 0, true, true);
    consoleInit(&bottomConsole, 0, BgType_Text4bpp, BgSize_T_256x256, 31, 0, false, true);

    game->frame = 0;
    game->day = 1;
    game->approved = 0;
    game->denied = 0;
    game->running = true;
    game->scene = SCENE_TITLE;
}

void engineUpdate(Game *game, const Input *input) {
    bool tapped;

    if (!game || !input) return;
    ++game->frame;
    tapped = (input->down & KEY_TOUCH) != 0;

    if (game->scene == SCENE_TITLE) {
        if ((input->down & (KEY_A | KEY_START)) || tapped)
            game->scene = SCENE_NEWSPAPER;
        return;
    }

    if (game->scene == SCENE_NEWSPAPER) {
        if ((input->down & (KEY_A | KEY_START | KEY_B)) || tapped)
            game->scene = SCENE_LOTTERY;
        return;
    }

    if (game->scene == SCENE_LOTTERY) {
        if ((input->down & (KEY_A | KEY_START | KEY_B)) || tapped)
            game->scene = SCENE_DESK;
        return;
    }

    if (input->down & KEY_START) {
        game->scene = SCENE_TITLE;
        return;
    }

    if (input->down & KEY_A) {
        ++game->approved;
        ++game->day;
    } else if (input->down & KEY_B) {
        ++game->denied;
        ++game->day;
    } else if (tapped && input->touch.py >= 100) {
        if (input->touch.px < 128) {
            ++game->approved;
            ++game->day;
        } else {
            ++game->denied;
            ++game->day;
        }
    }
}

void engineRender(const Game *game) {
    if (!game) return;

    consoleSelect(&topConsole);
    consoleClear();

    switch (game->scene) {
        case SCENE_TITLE:
            printf("\n\n       PAPERS, PLEASE\n");
            printf("       PUESTO FRONTERIZO\n\n");
            printf("       HISTORIA\n");
            printf("       ETERNO (PROX.)\n\n");
            printf("       A / START: COMENZAR");
            break;

        case SCENE_NEWSPAPER:
            printf("\n  LA GACETA DE ARSTOTZKA\n");
            printf("  23 NOVIEMBRE 1982\n\n");
            printf("  REAPERTURA DE FRONTERA\n");
            printf("  La frontera vuelve a abrir.\n\n");
            printf("  A / TOQUE: IR A TRABAJAR");
            break;

        case SCENE_LOTTERY:
            printf("\n\n       AVISO OFICIAL\n");
            printf("       LOTERIA LABORAL\n\n");
            printf("  Has sido seleccionado para\n");
            printf("  ocupar un puesto fronterizo.\n\n");
            printf("       A / TOQUE: SIGUIENTE");
            break;

        case SCENE_DESK:
            printf("CONTROL FRONTERIZO  DIA %u\n", game->day);
            printf("------------------------------\n");
            printf("       VENTANILLA 01\n\n");
            printf("       [ SOLICITANTE ]\n");
            printf("       [ RETRATO DEMO ]\n\n");
            printf("ARCHIVO DE IDENTIDAD\n");
            printf("NOMBRE: ELENA DEMO\n");
            printf("ALIAS: NINGUNO\n");
            printf("ID: PP-0001\n");
            printf("HUELLA: [1][2][3][4][5]\n");
            break;
    }

    consoleSelect(&bottomConsole);
    consoleClear();

    switch (game->scene) {
        case SCENE_TITLE:
            printf("\n\n      PAPERS PLEASE DS\n");
            printf("      PROTOTIPO DE INTERFAZ\n\n");
            printf("      A / START / TOQUE: COMENZAR");
            break;

        case SCENE_NEWSPAPER:
            printf("\n\n      RESUMEN DEL DIA\n");
            printf("      La frontera vuelve a abrir.\n\n");
            printf("      A / TOQUE: CONTINUAR");
            break;

        case SCENE_LOTTERY:
            printf("\n\n      NOTIFICACION\n");
            printf("      Tu nuevo empleo te espera.\n\n");
            printf("      A / TOQUE: SIGUIENTE");
            break;

        case SCENE_DESK:
            printf("MESA DE INSPECCION\n");
            printf("------------------------------\n");
            printf("DOCUMENTO DE VIAJE\n");
            printf("REPUBLICA DEMO\n");
            printf("NOMBRE: ELENA DEMO\n");
            printf("SEXO: F\n");
            printf("NAC.: 1942.11.25\n");
            printf("EXP.: 1983.12.29\n");
            printf("ID: PP-0001\n\n");
            printf("A: APROBAR\n");
            printf("B: DENEGAR\n\n");
            printf("APROBADOS: %u\n", game->approved);
            printf("DENEGADOS: %u\n", game->denied);
            printf("START: MENU");
            break;
    }
}

void inputPoll(Input *input) {
    input->down = keysDown();
    input->held = keysHeld();
    touchRead(&input->touch);
}
