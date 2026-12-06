#include "engine.h"
#include <nds/arm9/console.h>
#include <stdio.h>
#include <string.h>
#include "title.h"

static PrintConsole topConsole, bottomConsole;

static bool titleBitmapMode = false;
static int titleBg = -1;
static u16 *titlePixels = NULL;
static int renderedTitleSelection = -1;
static int renderedModeSelection = -1;
static int renderedModeType = -1;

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
    renderedModeSelection=-1;
    renderedModeType=-1;
}
static void leaveTitleBitmap(void) {
    if(!titleBitmapMode) return;
    videoSetMode(MODE_0_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    consoleInit(&topConsole,0,BgType_Text4bpp,BgSize_T_256x256,31,0,true,true);
    titleBitmapMode=false;
    titlePixels=NULL;
    renderedTitleSelection=-1;
    renderedModeType=-1;
}
static const char *titleItems[2] = {"HISTORIA","ETERNO"};
static const char *modeItems[4] = {"NUEVA PARTIDA","CONTINUAR","OPCIONES","VOLVER"};


static void drawLabel3D(int x,int y,const char *s,int scale) {
    textPixels(x+1,y+1,s,RGB15(5,8,5),scale);
    textPixels(x,y+1,s,RGB15(11,15,11),scale);
    textPixels(x,y,s,RGB15(31,31,31),scale);
}
static void drawEagle(void) {
    /* Silueta geométrica original de águila, negra, dentro del escudo. */
    rect(110,33,36,3,RGB15(0,0,0));
    rect(106,36,12,4,RGB15(0,0,0));
    rect(138,36,12,4,RGB15(0,0,0));
    rect(115,36,26,5,RGB15(0,0,0));
    rect(119,41,18,4,RGB15(0,0,0));
    rect(123,45,10,4,RGB15(0,0,0));
    rect(126,49,4,4,RGB15(0,0,0));
    /* Cabeza y pico */
    rect(125,30,7,5,RGB15(0,0,0));
    rect(132,32,5,2,RGB15(0,0,0));
    /* Plumas escalonadas de las alas */
    rect(103,38,10,3,RGB15(0,0,0));
    rect(143,38,10,3,RGB15(0,0,0));
    rect(109,42,10,3,RGB15(0,0,0));
    rect(137,42,10,3,RGB15(0,0,0));
}
static void drawDeskBitmap(void) {
    const u16 wall=RGB15(8,10,10), rail=RGB15(14,16,15), glass=RGB15(5,7,10);
    const u16 skin=RGB15(18,17,15), hair=RGB15(3,4,7), coat=RGB15(5,7,12);
    const u16 desk=RGB15(10,14,11), trim=RGB15(18,22,18), paper=RGB15(24,23,19);
    rect(0,0,256,192,wall);
    rect(10,8,236,108,glass); frameRect(8,6,240,114,rail);
    for(int y=18;y<108;y+=13) rect(12,y,232,2,rail);
    rect(112,20,32,10,hair); rect(104,28,48,35,hair);
    rect(108,31,40,30,skin); rect(105,42,5,14,hair); rect(146,42,5,14,hair);
    rect(115,43,7,3,hair); rect(135,43,7,3,hair); rect(126,50,4,5,hair);
    rect(117,61,22,8,skin); rect(96,70,64,42,coat);
    rect(122,72,12,32,paper); rect(126,72,4,32,rail);
    rect(0,115,256,77,desk); rect(0,115,256,5,trim); rect(0,184,256,8,rail);
    rect(10,121,5,58,trim); rect(241,121,5,58,trim);
    frameRect(19,127,218,47,trim); textPixels(25,133,"PAPERS PLEASE",paper,1);
    textPixels(25,151,"INSPECTION DESK",paper,1);
}

static void drawMainMenuBitmap(int selection) {
    if (!titlePixels) return;

    /* Copia directa del bitmap de portada generado por grit. */
    dmaCopy(titleBitmap, titlePixels, titleBitmapLen);
    for (int i = 256 * 192; i < 256 * 256; ++i)
        titlePixels[i] = BIT(15);

    /* La portada se muestra intacta: no dibujar franjas encima del texto. */

    /* Indicador dinámico: permite ver qué opción está seleccionada. */
    {
        const u16 red = RGB15(24, 4, 5);
        int y = (selection == 0) ? 139 : 158;
        rect(88, y + 1, 2, 2, red);
        rect(90, y + 3, 2, 2, red);
        rect(88, y + 5, 2, 2, red);
    }
}

static void drawModeMenuBitmap(int selection, int mode) {
    int i;
    const u16 black = RGB15(0,0,0);
    const u16 white = RGB15(31,31,31);
    const u16 bright = RGB15(24,26,24);
    const u16 normal = RGB15(20,22,20);
    const u16 panel = RGB15(5,8,5);
    const u16 border = RGB15(13,17,13);
    const u16 red = RGB15(25,4,5);
    const char *heading = mode == 0 ? "HISTORIA" : "ETERNO";
    int headingWidth = (mode == 0 ? 8 : 6) * 18 - 3;

    if(!titlePixels) return;
    rect(0,0,256,192,black);

    /* Marco y cabecera: todo se dibuja directamente en píxeles 1:1. */
    frameRect(7,7,242,178,RGB15(7,10,7));
    textPixels(83,15,"PAPERS, PLEASE",bright,1);
    rect(22,29,212,1,border);

    /* Título grande, centrado y sin suavizado ni interpolación. */
    textPixels((256-headingWidth)/2,38,heading,white,3);
    rect(42,66,172,1,border);
    textPixels(92,72,"SELECCIONA",bright,1);

    /* Paneles independientes para que se lea como un menú y no como texto corrido. */
    for(i=0;i<4;++i) {
        int yy = 88 + i*22;
        if(i == selection) {
            rect(24,yy,208,19,panel);
            frameRect(24,yy,208,19,RGB15(18,22,18));
            rect(29,yy+4,3,11,red);
            textPixels(43,yy+5,modeItems[i],white,2);
        } else {
            textPixels(43,yy+5,modeItems[i],normal,2);
        }
    }

    rect(22,178,212,1,border);
    textPixels(67,183,"A: ELEGIR   B: VOLVER",bright,1);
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
    game->balance = 50;
    game->dailyPay = 0;
    game->mistakesToday = 0;
    game->correctToday = 0;
    game->daySettled = false;
    game->lastDecisionReason = 0;
    game->day = 1;
    game->approved = 0;
    game->denied = 0;
    game->applicantIndex = 0;
    game->processedToday = 0;
    game->menuSelection = 0;
    game->modeSelection = 0;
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
    game->lastDecisionReason = valid ? 1 : 2;
    if (game->lastDecisionCorrect) ++game->correctToday;
    else ++game->mistakesToday;
    if (approve) ++game->approved;
    else ++game->denied;
    game->scene = SCENE_RESULT;
}

static void continueAfterResult(Game *game) {
    ++game->processedToday;
    if (game->processedToday >= APPLICANTS_PER_DAY) {
        if (!game->daySettled) {
            game->dailyPay = (game->correctToday * DAILY_WAGE_PER_CORRECT) -
                             (game->mistakesToday * ERROR_FINE);
            game->balance += game->dailyPay - DAILY_LIVING_COST;
            game->daySettled = true;
        }
        game->scene = SCENE_DAY_END;
        return;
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
        if (input->down & KEY_UP) game->menuSelection = (game->menuSelection + 1) % 2;
        if (input->down & KEY_DOWN) game->menuSelection = (game->menuSelection + 1) % 2;
        if ((input->down & (KEY_A | KEY_START)) || tapped) {
            game->modeSelection = game->menuSelection;
            game->menuSelection = 0;
            game->scene = SCENE_MODE_MENU;
        }
        return;
    }
    if (game->scene == SCENE_MODE_MENU) {
        if (input->down & KEY_UP) game->menuSelection = (game->menuSelection + 3) % 4;
        if (input->down & KEY_DOWN) game->menuSelection = (game->menuSelection + 1) % 4;
        if ((input->down & (KEY_B)) ) { game->scene = SCENE_TITLE; game->menuSelection = game->modeSelection; return; }
        if ((input->down & (KEY_A | KEY_START)) || tapped) {
            switch (game->menuSelection) {
                case 0:
                    game->day=1; game->approved=0; game->denied=0;
                    game->balance=50; game->correctToday=0; game->mistakesToday=0;
                    game->daySettled=false;
                    game->applicantIndex=0; game->processedToday=0;
                    game->lastDecisionCorrect=false; game->lastDecisionApprove=false;
                    game->scene=SCENE_NEWSPAPER;
                    break;
                case 1:
                    /* Continuar requiere aún implementar guardado persistente. */
                    game->scene=SCENE_DESK;
                    break;
                case 2: game->scene=SCENE_OPTIONS; break;
                default: game->scene=SCENE_TITLE; game->menuSelection=game->modeSelection; break;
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

    if (game->scene == SCENE_DAY_END) {
        if ((input->down & (KEY_A | KEY_START)) || tapped) {
            ++game->day;
            game->processedToday = 0;
            game->applicantIndex = 0;
            game->correctToday = 0;
            game->mistakesToday = 0;
            game->dailyPay = 0;
            game->daySettled = false;
            game->scene = SCENE_NEWSPAPER;
        }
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

    if (game->scene == SCENE_TITLE || game->scene == SCENE_MODE_MENU || game->scene == SCENE_DESK) {
        enterTitleBitmap();
        if (game->scene == SCENE_TITLE) {
            if (renderedTitleSelection != (int)game->menuSelection || renderedTitleSelection < 0) {
                renderedTitleSelection=(int)game->menuSelection;
                drawMainMenuBitmap((int)game->menuSelection);
            }
        } else if (game->scene == SCENE_MODE_MENU) {
            if (renderedModeSelection != (int)game->menuSelection ||
                renderedModeType != (int)game->modeSelection ||
                renderedModeSelection < 0) {
                drawModeMenuBitmap((int)game->menuSelection, (int)game->modeSelection);
                renderedModeSelection=(int)game->menuSelection;
                renderedModeType=(int)game->modeSelection;
            }
            renderedTitleSelection=-1;
        } else {
            drawDeskBitmap();
            renderedTitleSelection=-1;
            renderedModeSelection=-1;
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
            case SCENE_DAY_END:
                printf("CIERRE DEL DIA %u\\n", game->day);
                printf("------------------------------\\n");
                printf("Aciertos: %d\\n", game->correctToday);
                printf("Errores: %d\\n", game->mistakesToday);
                printf("Pago: %d G\\n", game->dailyPay);
                printf("Gastos: -%d G\\n", DAILY_LIVING_COST);
                printf("SALDO: %d G\\n", game->balance);
                printf("\\nA / START: SIGUIENTE DIA");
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
    if (game->scene == SCENE_TITLE || game->scene == SCENE_MODE_MENU) return;
    switch (game->scene) {
        case SCENE_TITLE:
            printf("\n\n       PAPERS, PLEASE\n\n   HISTORIA       ETERNO");
            break;
        case SCENE_MODE_MENU:
            printf("\n\n       %s\n\n", game->modeSelection==0 ? "HISTORIA" : "ETERNO");
            printf("   NUEVA PARTIDA\n   CONTINUAR\n   OPCIONES\n   VOLVER");
            break;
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
        case SCENE_DAY_END:
            printf("RESUMEN DE JORNADA\\n");
            printf("Correctos: %d\\n", game->correctToday);
            printf("Errores: %d\\n", game->mistakesToday);
            printf("Pago: %d G\\n", game->dailyPay);
            printf("Gastos diarios: %d G\\n", DAILY_LIVING_COST);
            printf("\\nSALDO ACTUAL: %d G\\n", game->balance);
            printf("\\nA / START: SIGUIENTE DIA");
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
