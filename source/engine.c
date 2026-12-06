#include <stdio.h>
#include "engine.h"
static PrintConsole top,bot;
void engineInit(Game*g){consoleInit(&top,0,BgType_Text4bpp,BgSize_T_256x256,31,0,true,true);consoleInit(&bot,0,BgType_Text4bpp,BgSize_T_256x256,31,0,false,true);g->frame=0;g->running=true;}
void engineUpdate(Game*g,Input*i){if(i->down&KEY_START)g->running=false;++g->frame;}
void engineRender(Game*g){consoleSelect(&top);consoleClear();iprintf("PAPERS, PLEASE DS\nFase 1 - motor base\nFrame: %lu\n",(unsigned long)g->frame);consoleSelect(&bot);consoleClear();iprintf("AREA TACTIL\nDocumentos\nInspeccion\nHerramientas\n\nSTART: salir\n");}
void inputPoll(Input*i){i->down=keysDown();i->held=keysHeld();touchRead(&i->touch);}
