#include <stdio.h>
#include "engine.h"

static PrintConsole topConsole, bottomConsole;
static int topBg, bottomBg;
static u16 *topPixels, *bottomPixels;

#define C(r,g,b) (RGB15((r),(g),(b)) | BIT(15))
#define W 256
#define H 256

static void clearPixels(u16 *p, u16 color) {
    int i;
    for (i=0;i<W*H;i++) p[i]=color;
}
static void rect(u16 *p,int x,int y,int w,int h,u16 color) {
    int xx,yy;
    if(x<0){w+=x;x=0;} if(y<0){h+=y;y=0;}
    if(x+w>W)w=W-x; if(y+h>H)h=H-y;
    for(yy=y;yy<y+h;yy++) for(xx=x;xx<x+w;xx++) p[yy*W+xx]=color;
}
static void frame(u16 *p,int x,int y,int w,int h,u16 edge,u16 fill) {
    rect(p,x,y,w,h,edge); rect(p,x+2,y+2,w-4,h-4,fill);
}
static void person(u16 *p,int cx,int top) {
    u16 coat=C(4,12,13), face=C(22,20,17), hair=C(9,10,15), shadow=C(3,5,8);
    rect(p,cx-31,top+78,62,45,shadow);
    rect(p,cx-43,top+91,86,38,coat);
    rect(p,cx-25,top+27,50,54,face);
    rect(p,cx-27,top+20,54,18,hair);
    rect(p,cx-32,top+29,12,20,hair);
    rect(p,cx+20,top+29,12,20,hair);
    rect(p,cx-16,top+49,8,4,shadow);
    rect(p,cx+8,top+49,8,4,shadow);
    rect(p,cx-7,top+67,14,3,shadow);
    rect(p,cx-14,top+84,28,9,C(8,18,19));
}
static void drawTitle(void) {
    clearPixels(topPixels,C(1,2,3));
    rect(topPixels,34,28,188,5,C(12,18,16));
    rect(topPixels,34,38,188,5,C(12,18,16));
    rect(topPixels,104,20,48,25,C(18,3,5));
    rect(topPixels,113,24,30,18,C(28,5,7));
    frame(topPixels,30,76,196,80,C(18,22,18),C(2,3,3));
    rect(topPixels,44,91,168,4,C(26,27,24));
    rect(topPixels,55,108,146,4,C(26,27,24));
    rect(topPixels,68,126,120,4,C(26,27,24));
    clearPixels(bottomPixels,C(1,2,3));
    frame(bottomPixels,30,36,196,178,C(13,18,15),C(2,3,3));
    rect(bottomPixels,54,66,148,4,C(22,24,20));
    rect(bottomPixels,72,84,112,4,C(22,24,20));
    rect(bottomPixels,54,150,148,3,C(22,24,20));
}
static void drawNewspaper(void) {
    clearPixels(topPixels,C(1,2,3));
    frame(topPixels,42,22,172,212,C(19,20,15),C(25,25,19));
    rect(topPixels,52,35,152,17,C(12,13,10));
    rect(topPixels,54,62,148,4,C(5,6,5));
    rect(topPixels,54,72,142,3,C(5,6,5));
    rect(topPixels,54,81,148,3,C(5,6,5));
    rect(topPixels,54,99,65,58,C(20,20,14));
    rect(topPixels,126,99,76,58,C(20,20,14));
    rect(topPixels,54,164,148,3,C(5,6,5));
    rect(topPixels,54,174,148,3,C(5,6,5));
    rect(topPixels,54,184,148,3,C(5,6,5));
    clearPixels(bottomPixels,C(1,2,3));
    frame(bottomPixels,28,46,200,150,C(17,20,15),C(24,24,18));
    rect(bottomPixels,48,75,160,5,C(6,7,6));
    rect(bottomPixels,48,90,150,4,C(6,7,6));
    rect(bottomPixels,48,105,160,4,C(6,7,6));
    rect(bottomPixels,65,145,126,5,C(6,7,6));
}
static void drawLottery(void) {
    clearPixels(topPixels,C(1,2,3));
    rect(topPixels,62,28,132,132,C(22,4,7));
    rect(topPixels,72,38,112,112,C(26,12,5));
    rect(topPixels,119,52,18,72,C(2,2,2));
    rect(topPixels,96,78,64,18,C(2,2,2));
    clearPixels(bottomPixels,C(1,2,3));
    frame(bottomPixels,30,42,196,166,C(17,18,15),C(2,3,3));
    rect(bottomPixels,53,72,150,4,C(22,24,20));
    rect(bottomPixels,53,91,150,4,C(22,24,20));
    rect(bottomPixels,53,110,138,4,C(22,24,20));
    rect(bottomPixels,53,129,150,4,C(22,24,20));
}
static void drawDeskTop(void) {
    clearPixels(topPixels,C(8,9,9));
    rect(topPixels,0,0,256,56,C(17,18,17));
    rect(topPixels,0,50,256,7,C(6,7,7));
    rect(topPixels,0,58,256,119,C(12,10,11));
    for(int y=72;y<170;y+=16) rect(topPixels,0,y,256,3,C(20,16,15));
    rect(topPixels,8,60,8,110,C(25,22,14));
    rect(topPixels,18,60,3,110,C(4,5,5));
    person(topPixels,128,62);
    frame(topPixels,15,181,226,65,C(18,22,18),C(5,9,9));
    rect(topPixels,25,191,206,3,C(18,22,18));
    rect(topPixels,25,202,160,3,C(18,22,18));
}
static void drawDeskBottom(void) {
    clearPixels(bottomPixels,C(4,5,6));
    for(int y=0;y<256;y+=8) rect(bottomPixels,0,y,256,1,C(7,8,9));
    frame(bottomPixels,24,28,208,150,C(17,14,11),C(22,21,17));
    rect(bottomPixels,35,40,186,24,C(25,24,19));
    rect(bottomPixels,42,76,105,4,C(7,8,8));
    rect(bottomPixels,42,88,116,4,C(7,8,8));
    rect(bottomPixels,42,100,98,4,C(7,8,8));
    rect(bottomPixels,42,112,110,4,C(7,8,8));
    frame(bottomPixels,164,78,52,60,C(13,12,10),C(16,16,14));
    rect(bottomPixels,176,91,27,3,C(6,7,7));
    rect(bottomPixels,176,101,27,3,C(6,7,7));
    rect(bottomPixels,176,111,27,3,C(6,7,7));
    rect(bottomPixels,10,198,108,42,C(15,5,6));
    rect(bottomPixels,138,198,108,42,C(6,15,5));
    rect(bottomPixels,20,208,88,5,C(24,7,7));
    rect(bottomPixels,148,208,88,5,C(13,25,7));
}
void engineInit(Game *game) {
    topBg=bgInit(2,BgType_Bmp16,BgSize_B16_256x256,0,0);
    bottomBg=bgInitSub(2,BgType_Bmp16,BgSize_B16_256x256,0,0);
    topPixels=(u16*)bgGetGfxPtr(topBg);
    bottomPixels=(u16*)bgGetGfxPtr(bottomBg);
    consoleInit(&topConsole,0,BgType_Text4bpp,BgSize_T_256x256,31,0,true,true);
    consoleInit(&bottomConsole,0,BgType_Text4bpp,BgSize_T_256x256,31,0,false,true);
    game->frame=0; game->day=1; game->approved=0; game->denied=0;
    game->running=true; game->scene=SCENE_TITLE;
}
void engineUpdate(Game *game,const Input *input) {
    bool tapped;
    if(!game||!input)return;
    ++game->frame; tapped=(input->down&KEY_TOUCH)!=0;
    if(game->scene==SCENE_TITLE) {
        if((input->down&(KEY_A|KEY_START))||tapped)game->scene=SCENE_NEWSPAPER;
        return;
    }
    if(game->scene==SCENE_NEWSPAPER) {
        if((input->down&(KEY_A|KEY_START|KEY_B))||tapped)game->scene=SCENE_LOTTERY;
        return;
    }
    if(game->scene==SCENE_LOTTERY) {
        if((input->down&(KEY_A|KEY_START|KEY_B))||tapped)game->scene=SCENE_DESK;
        return;
    }
    if(input->down&KEY_START){game->scene=SCENE_TITLE;return;}
    if(input->down&KEY_A){++game->approved;++game->day;}
    else if(input->down&KEY_B){++game->denied;++game->day;}
    else if(tapped&&input->touch.py>=100) {
        if(input->touch.px<128){++game->approved;++game->day;}
        else{++game->denied;++game->day;}
    }
}
static void drawScene(const Game *g) {
    switch(g->scene) {
        case SCENE_TITLE: drawTitle(); break;
        case SCENE_NEWSPAPER: drawNewspaper(); break;
        case SCENE_LOTTERY: drawLottery(); break;
        case SCENE_DESK: drawDeskTop(); drawDeskBottom(); break;
    }
}
void engineRender(const Game *game) {
    if(!game)return;
    drawScene(game);
    consoleSelect(&topConsole); consoleClear();
    if(game->scene==SCENE_TITLE) {
        iprintf("\n\n       PAPERS, PLEASE\n");
        iprintf("       PUESTO FRONTERIZO\n\n");
        iprintf("       HISTORIA\n");
        iprintf("       ETERNO (PROX.)\n\n");
        iprintf("       A / START: COMENZAR");
    } else if(game->scene==SCENE_NEWSPAPER) {
        iprintf("\n  LA GACETA DE ARSTOTZKA\n");
        iprintf("  23 NOVIEMBRE 1982\n\n");
        iprintf("  REAPERTURA DE FRONTERA\n");
        iprintf("  La frontera vuelve a abrir.\n");
        iprintf("  A / TOQUE: IR A TRABAJAR");
    } else if(game->scene==SCENE_LOTTERY) {
        iprintf("\n\n       AVISO OFICIAL\n");
        iprintf("       LOTERIA LABORAL\n\n");
        iprintf("  Has sido seleccionado para\n");
        iprintf("  ocupar un puesto fronterizo.\n\n");
        iprintf("       A / TOQUE: SIGUIENTE");
    } else {
        iprintf("CONTROL FRONTERIZO  DIA %u\n",game->day);
        iprintf("      VENTANILLA 01\n");
        iprintf("      [SOLICITANTE]\n");
        iprintf("      [RETRATO PIXEL]\n\n");
        iprintf(" ARCHIVO DE IDENTIDAD\n");
        iprintf(" NOMBRE: ELENA DEMO\n");
        iprintf(" ID: PP-0001  HUELLA: 12345");
    }
    consoleSelect(&bottomConsole); consoleClear();
    if(game->scene==SCENE_TITLE) {
        iprintf("\n\n      PAPERS PLEASE DS\n");
        iprintf("      PROTOTIPO PIXEL ART\n");
        iprintf("      A / START / TOQUE");
    } else if(game->scene==SCENE_NEWSPAPER) {
        iprintf("\n\n      RESUMEN DEL DIA\n");
        iprintf("      La frontera reabre.\n");
        iprintf("      A / TOQUE: CONTINUAR");
    } else if(game->scene==SCENE_LOTTERY) {
        iprintf("\n\n      NOTIFICACION\n");
        iprintf("      Tu nuevo empleo te espera.\n");
        iprintf("      A / TOQUE: SIGUIENTE");
    } else {
        iprintf(" MESA DE INSPECCION\n");
        iprintf(" DOCUMENTO DE VIAJE\n");
        iprintf(" REPUBLICA DEMO\n");
        iprintf(" ELENA DEMO  /  F\n");
        iprintf(" NAC. 1942.11.25\n");
        iprintf(" EXP. 1983.12.29\n\n");
        iprintf(" A: APROBAR   B: DENEGAR\n");
        iprintf(" APROBADOS: %u\n",game->approved);
        iprintf(" DENEGADOS: %u\n",game->denied);
        iprintf(" START: MENU");
    }
}
void inputPoll(Input *input) {
    input->down=keysDown(); input->held=keysHeld(); touchRead(&input->touch);
}
