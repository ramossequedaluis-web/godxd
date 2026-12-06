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

    if (game->scene == SCENE_TITLE) {
        if (input->down & (KEY_A | KEY_START | KEY_TOUCH))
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
    } else if ((input->down & KEY_TOUCH) && input->touch.py >= 120) {
        if (input->touch.px < 128) {
            ++game->approved;
            ++game->day;
        } else {
            ++game->denied;
            ++game->day;
        }
    }
}

static void renderTitle(const Game *game) {
    (void)game;
    consoleSetColor(14, 0);
    iprintf("PAPERS, PLEASE DS\n");
    consoleSetColor(15, 0);
    iprintf("==============================\n\n");
    consoleSetColor(11, 0);
    iprintf("PUESTO FRONTERIZO\n");
    consoleSetColor(15, 0);
    iprintf("\nTu turno acaba de comenzar.\n");
    iprintf("Revisa cada documento y decide\n");
    iprintf("si el solicitante puede pasar.\n\n");
    consoleSetColor(10, 0);
    iprintf("A / START / TOQUE: COMENZAR");
}

static void renderDeskTop(const Game *game) {
    consoleSetColor(14, 0);
    iprintf("PUESTO FRONTERIZO  |  DIA %u\n", game->day);
    consoleSetColor(15, 0);
    iprintf("================================\n");
    consoleSetColor(11, 0);
    iprintf("  TARJETA DE IDENTIDAD\n");
    consoleSetColor(15, 0);
    iprintf("  +--------------------------+\n");
    iprintf("  | REPUBLICA DE DEMOSTRACION|\n");
    iprintf("  |                          |\n");
    iprintf("  | NOMBRE: ALEX DEMO        |\n");
    iprintf("  | ID:     PP-0001          |\n");
    iprintf("  | VENCE:  30-12-1982       |\n");
    iprintf("  |                          |\n");
    iprintf("  +--------------------------+\n\n");
    consoleSetColor(11, 0);
    iprintf("  DOCUMENTO DE PRUEBA\n");
    consoleSetColor(15, 0);
    iprintf("  Datos ficticios de interfaz.\n");
    iprintf("  Comprueba nombre, ID y fecha.\n");
}

static void renderDeskBottom(const Game *game) {
    consoleSetColor(14, 0);
    iprintf("MESA DE INSPECCION\n");
    consoleSetColor(15, 0);
    iprintf("==============================\n");
    iprintf("Compara los datos del documento.\n\n");
    consoleSetColor(10, 0);
    iprintf("   +--------------------+\n");
    iprintf("   | A / TOCAR IZQUIERDA|\n");
    iprintf("   |      APROBAR       |\n");
    iprintf("   +--------------------+\n\n");
    consoleSetColor(12, 0);
    iprintf("   +--------------------+\n");
    iprintf("   | B / TOCAR DERECHA  |\n");
    iprintf("   |      DENEGAR       |\n");
    iprintf("   +--------------------+\n\n");
    consoleSetColor(15, 0);
    iprintf("APROBADOS: %u   DENEGADOS: %u\n", game->approved, game->denied);
    consoleSetColor(11, 0);
    iprintf("START: volver al menu");
}

void engineRender(const Game *game) {
    if (!game) return;
    consoleSelect(&topConsole);
    consoleClear();
    if (game->scene == SCENE_TITLE) renderTitle(game);
    else renderDeskTop(game);

    consoleSelect(&bottomConsole);
    consoleClear();
    if (game->scene == SCENE_TITLE) {
        consoleSetColor(14, 0);
        iprintf("CONTROLES\n");
        consoleSetColor(15, 0);
        iprintf("------------------------------\n");
        iprintf("A / START / TOQUE: comenzar\n");
        iprintf("\n");
        iprintf("Prototipo con datos ficticios.\n");
        iprintf("Arte y reglas ampliadas: pendiente.");
    } else {
        renderDeskBottom(game);
    }
}

void inputPoll(Input *input) {
    input->down = keysDown();
    input->held = keysHeld();
    touchRead(&input->touch);
}
