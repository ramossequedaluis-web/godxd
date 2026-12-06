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
    bool tapped;
    if (!game || !input) return;
    ++game->frame;
    tapped = (input->down & KEY_TOUCH) != 0;

    if (game->scene == SCENE_TITLE) {
        if (input->down & (KEY_A | KEY_START) || tapped)
            game->scene = SCENE_NEWSPAPER;
        return;
    }
    if (game->scene == SCENE_NEWSPAPER) {
        if (input->down & (KEY_A | KEY_START | KEY_B) || tapped)
            game->scene = SCENE_LOTTERY;
        return;
    }
    if (game->scene == SCENE_LOTTERY) {
        if (input->down & (KEY_A | KEY_START | KEY_B) || tapped)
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

static void renderTitle(void) {
    iprintf("\n\n");
    iprintf("       PAPERS, PLEASE\n");
    iprintf("       ==============\n\n");
    iprintf("       PUESTO FRONTERIZO\n\n");
    iprintf("       HISTORIA\n");
    iprintf("       ETERNO (PROXIMAMENTE)\n\n");
    iprintf("       ------------------\n");
    iprintf("       A / START: COMENZAR\n");
}

static void renderNewspaper(void) {
    iprintf("\n");
    iprintf("  LA GACETA DE ARSTOTZKA\n");
    iprintf("  ======================\n");
    iprintf("       23 NOVIEMBRE 1982\n\n");
    iprintf("  REAPERTURA DE LA FRONTERA\n");
    iprintf("  ------------------------\n");
    iprintf("  Tras anos de aislamiento,\n");
    iprintf("  el puesto fronterizo vuelve\n");
    iprintf("  a recibir viajeros.\n\n");
    iprintf("  POLITICA     DEPORTES\n");
    iprintf("  [======]     [======]\n");
    iprintf("  [======]     [======]\n");
    iprintf("  [======]     [======]\n\n");
    iprintf("  REUNIFICACION FAMILIAR\n");
    iprintf("  [====================]\n\n");
    iprintf("  A / TOQUE: IR A TRABAJAR");
}

static void renderLottery(void) {
    iprintf("\n\n\n");
    iprintf("       [ AVISO OFICIAL ]\n");
    iprintf("       =================\n\n");
    iprintf("       LOTERIA LABORAL\n");
    iprintf("       OCTUBRE DE 1982\n\n");
    iprintf("  Tu nombre ha sido seleccionado\n");
    iprintf("  para ocupar un puesto en el\n");
    iprintf("  control fronterizo.\n\n\n");
    iprintf("       A / TOQUE: SIGUIENTE");
}

static void renderDeskTop(const Game *game) {
    iprintf("CONTROL FRONTERIZO  DIA %u\n", game->day);
    iprintf("--------------------------------\n");
    iprintf("        VENTANILLA 01\n\n");
    iprintf("      .----------------.\n");
    iprintf("      |   SOLICITANTE  |\n");
    iprintf("      |                |\n");
    iprintf("      |   [ RETRATO ]  |\n");
    iprintf("      |    PERSONA     |\n");
    iprintf("      '----------------'\n\n");
    iprintf("   ARCHIVO DE IDENTIDAD\n");
    iprintf("   NOMBRE: ELENA DEMO\n");
    iprintf("   ALIAS:  NINGUNO\n");
    iprintf("   ID:     PP-0001\n");
    iprintf("   HUELLA: [1][2][3][4][5]\n");
    iprintf("   DATOS FICTICIOS DE PRUEBA");
}

static void renderDeskBottom(const Game *game) {
    iprintf("MESA DE INSPECCION\n");
    iprintf("==============================\n");
    iprintf(" DOCUMENTO DE VIAJE\n");
    iprintf(" +--------------------------+\n");
    iprintf(" |       REPUBLICA DEMO     |\n");
    iprintf(" | NOMBRE: ELENA DEMO       |\n");
    iprintf(" | NAC.:   1942.11.25       |\n");
    iprintf(" | SEXO:   F                |\n");
    iprintf(" | EXP.:   1983.12.29       |\n");
    iprintf(" | ID:     7LUM4-QEF1B      |\n");
    iprintf(" +--------------------------+\n\n");
    iprintf(" [A / IZQ]       [B / DER]\n");
    iprintf("   APROBAR         DENEGAR\n\n");
    iprintf(" APROBADOS: %u\n", game->approved);
    iprintf(" DENEGADOS: %u\n", game->denied);
    iprintf(" START: MENU");
}

void engineRender(const Game *game) {
    if (!game) return;
    consoleSelect(&topConsole);
    consoleClear();
    switch (game->scene) {
        case SCENE_TITLE:
            renderTitle();
            break;
        case SCENE_NEWSPAPER:
            renderNewspaper();
            break;
        case SCENE_LOTTERY:
            renderLottery();
            break;
        case SCENE_DESK:
            renderDeskTop(game);
            break;
    }

    consoleSelect(&bottomConsole);
    consoleClear();
    if (game->scene == SCENE_TITLE) {
        iprintf("PAPERS PLEASE DS\n");
        iprintf("------------------------------\n");
        iprintf("PROTOTIPO DE INTERFAZ\n");
        iprintf("A / START / TOQUE: comenzar");
    } else if (game->scene == SCENE_NEWSPAPER) {
        iprintf("RESUMEN DEL DIA\n");
        iprintf("------------------------------\n");
        iprintf("La frontera vuelve a abrir.\n");
        iprintf("Tu nuevo empleo te espera.\n\n");
        iprintf("A / TOQUE: continuar");
    } else if (game->scene == SCENE_LOTTERY) {
        iprintf("NOTIFICACION\n");
        iprintf("------------------------------\n");
        iprintf("Has sido elegido para trabajar.\n");
        iprintf("Presentate en el puesto.\n\n");
        iprintf("A / TOQUE: siguiente");
    } else {
        renderDeskBottom(game);
    }
}

void inputPoll(Input *input) {
    input->down = keysDown();
    input->held = keysHeld();
    touchRead(&input->touch);
}
