#include "engine.h"
#include <nds/arm9/console.h>
#include <stdio.h>
#include <string.h>

static PrintConsole topConsole, bottomConsole;

static bool titleBitmapMode = false;
static int titleBg = -1;
static u16 *titlePixels = NULL;
static int renderedTitleSelection = -1;

static void pixel(int x, int y, u16 color) {
    if (titlePixels && x >= 0 && x < 256 && y >= 0 && y < 192)
        titlePixels[y * 256 + x] = color | BIT(15);
}
static void rect(int x, int y, int w, int h, u16 color) {
    int xx, yy;
    for (yy=y; yy<y+h; ++yy) for (xx=x; xx<x+w; ++xx) pixel(xx,yy,color);
}
static void frameRect(int x,int y,int w,int h,u16 color) {
    rect(x,y,w,2,color); rect(x,y+h-2,w,2,color);
    rect(x,y,2,h,color); rect(x+w-2,y,2,h,color);
}
static const unsigned char font5x7[38][7] = {
{14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},{7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},{17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},{17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
{14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},{14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,1,14},{0,0,0,0,0,0,0},{0,0,0,4,0,4,0}
};
static int glyph(char ch) {
    if(ch>='A'&&ch<='Z') return ch-'A';
    if(ch>='0'&&ch<='9') return 26+ch-'0';
    if(ch=='.') return 36;
    return 37;
}
static void textPixels(int x,int y,const char *s,u16 color,int scale) {
    while(*s) {
        if(*s==' ') { x+=4*scale; ++s; continue; }
        int g=glyph(*s++), row,col;
        for(row=0;row<7;++row) for(col=0;col<5;++col)
            if(font5x7[g][row]&(1<<(4-col)))
                rect(x+col*scale,y+row*scale,scale,scale,color);
        x+=6*scale;
    }
}
static void enterTitleBitmap(void) {
    if(titleBitmapMode) return;
    videoSetMode(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    titleBg=bgInit(2,BgType_Bmp16,BgSize_B16_256x256,0,0);
    titlePixels=(u16*)bgGetGfxPtr(titleBg);
    titleBitmapMode=true;
    renderedTitleSelection=-1;
}
static void leaveTitleBitmap(void) {
    if(!titleBitmapMode) return;
    videoSetMode(MODE_0_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    consoleInit(&topConsole,0,BgType_Text4bpp,BgSize_T_256x256,31,0,true,true);
    titleBitmapMode=false;
    titlePixels=NULL;
    renderedTitleSelection=-1;
}
static const char *titleItems[4] = {"NUEVA PARTIDA","CONTINUAR","OPCIONES","CREDITOS"};

static void drawTitleSelection(int selection, bool selected) {
    const u16 cream=RGB15(27,25,18), gold=RGB15(25,19,8);
    const u16 dim=RGB15(14,14,11);
    int yy;
    if (!titlePixels || selection < 0 || selection > 3) return;
    yy = 96 + selection * 9;
    /* Restaurar siempre una sola fila; resaltar solo la opción activa. */
    rect(47, yy-1, 106, 8, RGB15(7,8,6));
    if (selected) {
        rect(47, yy-1, 106, 8, RGB15(19,15,7));
        textPixels(50, yy, ">", gold, 1);
        textPixels(59, yy, titleItems[selection], cream, 1);
    } else {
        textPixels(59, yy, titleItems[selection], dim, 1);
    }
}

static void drawTitleBitmap(void) {
    int x,y;
    const u16 cream=RGB15(27,25,18), gold=RGB15(25,19,8);
    const u16 dim=RGB15(14,14,11), red=RGB15(24,5,4);
    const u16 wall=RGB15(8,9,8), dark=RGB15(3,5,5);
    if(!titlePixels) return;

    /* Oficina fronteriza original: noche, ventanilla y escritorio. */
    for(y=0;y<192;++y) for(x=0;x<256;++x)
        pixel(x,y,RGB15(3+y/55,4+y/70,4+y/85));
    frameRect(5,5,246,182,RGB15(13,14,11));
    rect(12,12,232,168,wall);

    /* Ventana nocturna y edificios lejanos. */
    rect(145,19,83,62,dark);
    frameRect(145,19,83,62,RGB15(18,17,11));
    rect(185,20,2,60,RGB15(16,15,10));
    rect(146,49,81,2,RGB15(16,15,10));
    for(x=151;x<224;x+=13) {
        int h=8+((x*5)%25);
        rect(x,48-h,8,h,RGB15(5,8,8));
        rect(x+2,49-h,2,2,RGB15(19,16,8));
    }
    rect(151,26,3,2,RGB15(23,20,12));
    rect(211,34,2,2,RGB15(23,20,12));

    /* Panel de cabecera con rótulo propio. */
    rect(20,17,116,54,RGB15(6,8,7));
    frameRect(20,17,116,54,RGB15(21,18,11));
    textPixels(28,25,"PAPERS",cream,2);
    textPixels(28,45,"PLEASE",gold,2);
    rect(106,57,20,7,red);
    textPixels(109,58,"DS",cream,1);

    /* Mostrador, carpetas y lámpara. */
    rect(20,84,216,84,RGB15(10,8,6));
    rect(20,84,216,3,RGB15(23,17,9));
    rect(164,94,57,38,RGB15(20,18,13));
    frameRect(164,94,57,38,RGB15(8,8,6));
    rect(170,100,45,25,RGB15(24,22,16));
    rect(175,105,30,2,RGB15(9,10,8));
    rect(175,111,35,2,RGB15(9,10,8));
    rect(175,117,24,2,RGB15(9,10,8));
    rect(188,136,24,3,RGB15(17,13,8));
    rect(194,139,12,5,RGB15(17,13,8));
    /* Sello rojo sobre un pequeño taco de madera. */
    rect(197,145,17,8,RGB15(16,10,6));
    rect(202,134,7,14,red);
    rect(204,130,3,6,RGB15(23,20,13));
    rect(195,151,22,2,gold);

    /* Panel de selección separado del decorado. */
    rect(27,78,126,73,RGB15(5,6,5));
    frameRect(27,78,126,73,RGB15(21,17,10));
    textPixels(36,84,"MENU",gold,1);
    rect(35,94,110,1,RGB15(17,15,10));
    for(y=0;y<4;++y)
        textPixels(44,101+y*10,titleItems[y],dim,1);

    /* Etiquetas inferiores y pequeños detalles del puesto. */
    rect(27,158,126,10,RGB15(6,7,6));
    textPixels(32,160,"FRONTERA 1982",gold,1);
    textPixels(166,160,"A START ELEGIR",cream,1);
    frameRect(12,12,232,168,RGB15(11,12,9));
}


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

    if (game->scene == SCENE_TITLE) {
        enterTitleBitmap();
        if (renderedTitleSelection == -1) {
            drawTitleBitmap();
            drawTitleSelection((int)game->menuSelection, true);
            renderedTitleSelection = (int)game->menuSelection;
        } else if (renderedTitleSelection != (int)game->menuSelection) {
            drawTitleSelection(renderedTitleSelection, false);
            drawTitleSelection((int)game->menuSelection, true);
            renderedTitleSelection = (int)game->menuSelection;
        }
    } else {
        leaveTitleBitmap();
        consoleSelect(&topConsole);
        consoleClear();
        switch (game->scene) {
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
                printf("DIA %u  PERSONA %u/%u\n", game->day,
                       game->processedToday + 1, APPLICANTS_PER_DAY);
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
                printf("EVALUACION: %s\n",
                       game->lastDecisionCorrect ? "CORRECTA" : "INCORRECTA");
                printf("------------------------------\n");
                printf("SOLICITANTE: %s\n", person->name);
                printf("DOCUMENTO: %s\n", valid ? "VIGENTE" : "VENCIDO");
                printf("REVISA ABAJO EL MOTIVO");
                break;
            default:
                break;
        }
    }

    consoleSelect(&bottomConsole);
    consoleClear();
    switch (game->scene) {
        case SCENE_TITLE:
            printf("\n\n   PUESTO FRONTERIZO\n   A: ACEPTAR");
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
            printf("\nA: APROBAR\nB: DENEGAR\n");
            printf("\nHECHOS: %u/%u\n", game->processedToday, APPLICANTS_PER_DAY);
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
                printf("La respuesta correcta era:\nA: APROBAR");
            } else {
                printf("El documento ya estaba vencido.\n");
                printf("La respuesta correcta era:\nB: DENEGAR");
            }
            printf("\n\nA / B: SIGUIENTE");
            break;
        default:
            break;
    }
}

void inputPoll(Input *input) {
    input->down = keysDown();
    input->held = keysHeld();
    touchRead(&input->touch);
}
