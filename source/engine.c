#include "engine.h"
#include <nds/arm9/console.h>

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
            iprintf("\n\n       PAPERS, PLEASE\n");
            iprintf("       PUESTO FRONTERIZO\n\n");
            iprintf("       HISTORIA\n");
            iprintf("       ETERNO (PROX.)\n\n");
            iprintf("       A / START: COMENZAR");
            break;

        case SCENE_NEWSPAPER:
            iprintf("\n  LA GACETA DE ARSTOTZKA\n");
            iprintf("  23 NOVIEMBRE 1982\n\n");
            iprintf("  REAPERTURA DE FRONTERA\n");
            iprintf("  La frontera vuelve a abrir.\n\n");
            iprintf("  A / TOQUE: IR A TRABAJAR");
            break;

        case SCENE_LOTTERY:
            iprintf("\n\n       AVISO OFICIAL\n");
            iprintf("       LOTERIA LABORAL\n\n");
            iprintf("  Has sido seleccionado para\n");
            iprintf("  ocupar un puesto fronterizo.\n\n");
            iprintf("       A / TOQUE: SIGUIENTE");
            break;

        case SCENE_DESK:
            iprintf("CONTROL FRONTERIZO  DIA %u\n", game->day);
            iprintf("------------------------------\n");
            iprintf("       VENTANILLA 01\n\n");
            iprintf("       [ SOLICITANTE ]\n");
            iprintf("       [ RETRATO DEMO ]\n\n");
            iprintf("ARCHIVO DE IDENTIDAD\n");
            iprintf("NOMBRE: ELENA DEMO\n");
            iprintf("ALIAS: NINGUNO\n");
            iprintf("ID: PP-0001\n");
            iprintf("HUELLA: [1][2][3][4][5]\n");
            break;
    }

    consoleSelect(&bottomConsole);
    consoleClear();

    switch (game->scene) {
        case SCENE_TITLE:
            iprintf("\n\n      PAPERS PLEASE DS\n");
            iprintf("      PROTOTIPO DE INTERFAZ\n\n");
            iprintf("      A / START / TOQUE: COMENZAR");
            break;

        case SCENE_NEWSPAPER:
            iprintf("\n\n      RESUMEN DEL DIA\n");
            iprintf("      La frontera vuelve a abrir.\n\n");
            iprintf("      A / TOQUE: CONTINUAR");
            break;

        case SCENE_LOTTERY:
            iprintf("\n\n      NOTIFICACION\n");
            iprintf("      Tu nuevo empleo te espera.\n\n");
            iprintf("      A / TOQUE: SIGUIENTE");
            break;

        case SCENE_DESK:
            iprintf("MESA DE INSPECCION\n");
            iprintf("------------------------------\n");
            iprintf("DOCUMENTO DE VIAJE\n");
            iprintf("REPUBLICA DEMO\n");
            iprintf("NOMBRE: ELENA DEMO\n");
            iprintf("SEXO: F\n");
            iprintf("NAC.: 1942.11.25\n");
            iprintf("EXP.: 1983.12.29\n");
            iprintf("ID: PP-0001\n\n");
            iprintf("A: APROBAR\n");
            iprintf("B: DENEGAR\n\n");
            iprintf("APROBADOS: %u\n", game->approved);
            iprintf("DENEGADOS: %u\n", game->denied);
            iprintf("START: MENU");
            break;
    }
}

void inputPoll(Input *input) {
    input->down = keysDown();
    input->held = keysHeld();
    touchRead(&input->touch);
}
