#include "engine.h"
#include <nds/arm9/console.h>
#include <stdio.h>
#include <string.h>

static PrintConsole topConsole, bottomConsole;

typedef struct {
    const char *name;
    const char *alias;
    const char *country;
    const char *sex;
    const char *birth;
    const char *expiry;
    const char *id;
    const char *fingerprint;
} Applicant;

/* Datos ficticios de prueba: cinco personas distintas por jornada. */
static const Applicant applicants[APPLICANTS_PER_DAY] = {
    {"ELENA DEMO", "NINGUNO", "REPUBLICA DEMO", "F", "1942.11.25", "1983.12.29", "PP-0001", "[1][2][3][4][5]"},
    {"MARCOS VEGA", "NINGUNO", "KOLCHIA", "M", "1951.04.08", "1984.02.17", "PP-0002", "[2][4][1][3][5]"},
    {"IRINA SOL", "I. SOL", "OBRISTAN", "F", "1938.09.14", "1982.12.01", "PP-0003", "[3][1][5][2][4]"},
    {"TOMAS RUIZ", "NINGUNO", "REPUBLICA DEMO", "M", "1947.06.30", "1985.07.22", "PP-0004", "[4][2][3][5][1]"},
    {"NADIA CRUZ", "N. CRUZ", "ANTEGRIA", "F", "1955.01.19", "1982.11.03", "PP-0005", "[5][3][2][1][4]"}
};

static const Applicant *currentApplicant(const Game *game) {
    unsigned int index = game->applicantIndex % APPLICANTS_PER_DAY;
    return &applicants[index];
}

void engineInit(Game *game) {
    consoleInit(&topConsole, 0, BgType_Text4bpp, BgSize_T_256x256, 31, 0, true, true);
    consoleInit(&bottomConsole, 0, BgType_Text4bpp, BgSize_T_256x256, 31, 0, false, true);

    game->frame = 0;
    game->day = 1;
    game->approved = 0;
    game->denied = 0;
    game->applicantIndex = 0;
    game->processedToday = 0;
    game->menuSelection = 0;
    game->running = true;
    game->lastDecisionCorrect = false;
    game->lastDecisionApprove = false;
    game->scene = SCENE_TITLE;
}

static bool documentIsValid(const Applicant *person) {
    /* Regla inicial: documento vigente al 23-11-1982. */
    return strcmp(person->expiry, "1982.11.23") >= 0;
}

static void decideApplicant(Game *game, bool approve) {
    const Applicant *person = currentApplicant(game);
    bool valid = documentIsValid(person);

    game->lastDecisionApprove = approve;
    game->lastDecisionCorrect = (approve == valid);
    if (approve) ++game->approved;
    else ++game->denied;
    game->scene = SCENE_RESULT;
}

static void continueAfterResult(Game *game) {
    ++game->processedToday;
    if (game->processedToday >= APPLICANTS_PER_DAY) {
        ++game->day;
        game->processedToday = 0;
        game->applicantIndex = 0;
    } else {
        ++game->applicantIndex;
    }
    game->scene = SCENE_DESK;
}

void engineUpdate(Game *game, const Input *input) {
    bool tapped;

    if (!game || !input) return;
    ++game->frame;
    tapped = (input->down & KEY_TOUCH) != 0;

    if (game->scene == SCENE_TITLE) {
        if (input->down & KEY_UP)
            game->menuSelection = (game->menuSelection + 3) % 4;
        if (input->down & KEY_DOWN)
            game->menuSelection = (game->menuSelection + 1) % 4;
        if ((input->down & (KEY_A | KEY_START)) || tapped) {
            switch (game->menuSelection) {
                case 0: game->scene = SCENE_NEWSPAPER; break;
                case 1: game->scene = SCENE_DESK; break;
                case 2: game->scene = SCENE_OPTIONS; break;
                case 3: game->scene = SCENE_CREDITS; break;
            }
        }
        return;
    }
    if (game->scene == SCENE_OPTIONS || game->scene == SCENE_CREDITS) {
        if ((input->down & (KEY_B | KEY_START | KEY_A)) || tapped)
            game->scene = SCENE_TITLE;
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

    if (game->scene == SCENE_RESULT) {
        if ((input->down & (KEY_A | KEY_B | KEY_START)) || tapped)
            continueAfterResult(game);
        return;
    }

    if (input->down & KEY_START) {
        game->scene = SCENE_TITLE;
        return;
    }

    if (input->down & KEY_A) {
        decideApplicant(game, true);
    } else if (input->down & KEY_B) {
        decideApplicant(game, false);
    } else if (tapped && input->touch.py >= 100) {
        if (input->touch.px < 128) decideApplicant(game, true);
        else decideApplicant(game, false);
    }
}

void engineRender(const Game *game) {
    const Applicant *person;
    bool valid;

    if (!game) return;
    person = currentApplicant(game);
    valid = documentIsValid(person);

    consoleSelect(&topConsole);
    consoleClear();

    switch (game->scene) {
        case SCENE_TITLE:
            printf("\n\n       PAPERS, PLEASE DS\n");
            printf("      LA FRONTERA TE ESPERA\n\n");
            printf("%s NUEVA PARTIDA\n", game->menuSelection == 0 ? ">" : " ");
            printf("%s CONTINUAR\n", game->menuSelection == 1 ? ">" : " ");
            printf("%s OPCIONES\n", game->menuSelection == 2 ? ">" : " ");
            printf("%s CREDITOS\n\n", game->menuSelection == 3 ? ">" : " ");
            printf("   ARRIBA/ABAJO: ELEGIR\n");
            printf("      A: CONFIRMAR");
            break;
        case SCENE_OPTIONS:
            printf("\n\n          OPCIONES\n\n");
            printf("  Configuracion en desarrollo.\n\n");
            printf("  A / B: VOLVER AL MENU");
            break;
        case SCENE_CREDITS:
            printf("\n\n           CREDITOS\n\n");
            printf("  PAPERS PLEASE DS\n");
            printf("  Proyecto homebrew independiente.\n");
            printf("  Recursos originales en desarrollo.\n\n");
            printf("  A / B: VOLVER AL MENU");
            break;

        case SCENE_NEWSPAPER:
            printf("\n  LA GACETA DE LA FRONTERA\n");
            printf("  23 NOVIEMBRE 1982\n\n");
            printf("  REAPERTURA DE FRONTERA\n");
            printf("  La frontera vuelve a abrir.\n\n");
            printf("  A / TOQUE: IR A TRABAJAR");
            break;

        case SCENE_LOTTERY:
            printf("\n\n       AVISO OFICIAL\n");
            printf("       SELECCION LABORAL\n\n");
            printf("  Has sido seleccionado para\n");
            printf("  ocupar un puesto fronterizo.\n\n");
            printf("       A / TOQUE: SIGUIENTE");
            break;

        case SCENE_DESK:
            printf("CONTROL FRONTERIZO\n");
            printf("DIA %u  PERSONA %u/%u\n",
                   game->day, game->processedToday + 1,
                   APPLICANTS_PER_DAY);
            printf("------------------------------\n");
            printf("FICHA DEL SOLICITANTE\n");
            printf("RETRATO: %s\n", person->name);
            printf("NOMBRE: %s\n", person->name);
            printf("ALIAS: %s\n", person->alias);
            printf("PAIS: %s\n", person->country);
            printf("ID: %s\n", person->id);
            printf("HUELLA: %s\n", person->fingerprint);
            printf("------------------------------\n");
            printf("EL DOCUMENTO ESTA ABAJO");
            break;

        case SCENE_RESULT:
            printf("RESULTADO DE INSPECCION\n");
            printf("------------------------------\n");
            printf("TU DECISION: %s\n",
                   game->lastDecisionApprove ? "APROBAR" : "DENEGAR");
            if (game->lastDecisionCorrect)
                printf("EVALUACION: CORRECTA\n");
            else
                printf("EVALUACION: INCORRECTA\n");
            printf("------------------------------\n");
            printf("SOLICITANTE: %s\n", person->name);
            printf("DOCUMENTO: %s\n", valid ? "VIGENTE" : "VENCIDO");
            printf("REVISA ABAJO EL MOTIVO");
            break;
    }

    consoleSelect(&bottomConsole);
    consoleClear();

    switch (game->scene) {
        case SCENE_TITLE:
            printf("\n\n     PUESTO FRONTERIZO\n");
            printf("   --------------------------\n\n");
            printf("   Selecciona una opcion\n");
            printf("   con ARRIBA y ABAJO.\n\n");
            printf("   A: ACEPTAR");
            break;
        case SCENE_OPTIONS:
            printf("\n\n       CONFIGURACION\n\n");
            printf("   Sonido: PROXIMAMENTE\n");
            printf("   Idioma: ESPANOL\n\n");
            printf("   B: REGRESAR");
            break;
        case SCENE_CREDITS:
            printf("\n\n         CREDITOS\n\n");
            printf("   Juego original independiente\n");
            printf("   para Nintendo DS / DSi.\n\n");
            printf("   B: REGRESAR");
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
            printf("DOCUMENTO DE VIAJE\n");
            printf("------------------------------\n");
            printf("PAIS: %s\n", person->country);
            printf("NOMBRE: %s\n", person->name);
            printf("SEXO: %s\n", person->sex);
            printf("NACIMIENTO: %s\n", person->birth);
            printf("VENCIMIENTO: %s\n", person->expiry);
            printf("FECHA ACTUAL: 1982.11.23\n");
            printf("------------------------------\n");
            printf("ESTADO: %s\n", valid ? "VIGENTE" : "VENCIDO");
            printf("\nA: APROBAR\n");
            printf("B: DENEGAR\n");
            printf("\nHECHOS: %u/%u\n",
                   game->processedToday, APPLICANTS_PER_DAY);
            printf("Aprobados: %u\n", game->approved);
            printf("Denegados: %u", game->denied);
            break;

        case SCENE_RESULT:
            printf("EXPLICACION DE LA DECISION\n");
            printf("------------------------------\n");
            printf("FECHA DE HOY: 1982.11.23\n");
            printf("VENCE: %s\n", person->expiry);
            if (valid) {
                printf("El documento NO ha vencido.\n");
                printf("La respuesta correcta era:\n");
                printf("A: APROBAR");
            } else {
                printf("El documento ya estaba vencido.\n");
                printf("La respuesta correcta era:\n");
                printf("B: DENEGAR");
            }
            printf("\n\nA / B: SIGUIENTE");
            break;
    }
}

void inputPoll(Input *input) {
    input->down = keysDown();
    input->held = keysHeld();
    touchRead(&input->touch);
}
