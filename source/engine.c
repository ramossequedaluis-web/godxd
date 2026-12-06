#include <stdio.h>
#include "engine.h"

static PrintConsole topConsole;
static PrintConsole bottomConsole;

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
    if (!game || !input) return;
    ++game->frame;
    if (input->down & KEY_START) {
        if (game->scene == SCENE_TITLE) game->scene = SCENE_DESK;
        else game->running = false;
    }
    if (game->scene == SCENE_TITLE) {
        if ((input->down & KEY_A) || (input->down & KEY_TOUCH))
            game->scene = SCENE_DESK;
        return;
    }
    if (input->down & KEY_A) { ++game->approved; ++game->day; }
    if (input->down & KEY_B) { ++game->denied; ++game->day; }
    if ((input->down & KEY_TOUCH) && input->touch.py >= 128) {
        if (input->touch.px < 128) { ++game->approved; ++game->day; }
        else { ++game->denied; ++game->day; }
    }
}

void engineRender(const Game *game) {
    if (!game) return;
    consoleSelect(&topConsole);
    consoleClear();
    if (game->scene == SCENE_TITLE) {
        iprintf("PAPERS, PLEASE DS\n");
        iprintf("------------------------------\n\n");
        iprintf("PROTOTIPO HOMEbrew\n\n");
        iprintf("Un puesto fronterizo espera.\n");
        iprintf("Revisa los documentos con\natencion antes de decidir.\n\n");
        iprintf("A o toque: comenzar\nSTART: comenzar");
    } else {
        iprintf("PUESTO FRONTERIZO\n");
        iprintf("------------------------------\n");
        iprintf("DIA DE PRUEBA: %u\n\n", game->day);
        iprintf("SOLICITANTE\n");
        iprintf("Nombre: Alex Demo\n");
        iprintf("Numero: PP-0001\n");
        iprintf("Vence: 30-12-1982\n\n");
        iprintf("DOCUMENTO DE PRUEBA\n");
        iprintf("Datos ficticios para probar\nla interfaz.\n");
    }
    consoleSelect(&bottomConsole);
    consoleClear();
    if (game->scene == SCENE_TITLE) {
        iprintf("PANTALLA INFERIOR\n");
        iprintf("------------------------------\n");
        iprintf("Controles\n");
        iprintf("A / tocar: iniciar\n");
        iprintf("START: iniciar\n");
    } else {
        iprintf("MESA DE INSPECCION\n");
        iprintf("------------------------------\n");
        iprintf("A / mitad izquierda:\n");
        iprintf("  APROBAR\n\n");
        iprintf("B / mitad derecha:\n");
        iprintf("  DENEGAR\n\n");
        iprintf("Aprobados: %u\n", game->approved);
        iprintf("Denegados: %u\n", game->denied);
        iprintf("\nSTART: salir al menu");
    }
}

void inputPoll(Input *input) {
    input->down = keysDown();
    input->held = keysHeld();
    touchRead(&input->touch);
}
