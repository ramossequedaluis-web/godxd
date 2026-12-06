#include <nds.h>
#include "engine.h"
int main(void){Game g;Input i={0};videoSetMode(MODE_0_2D);videoSetModeSub(MODE_0_2D);vramSetBankA(VRAM_A_MAIN_BG);vramSetBankC(VRAM_C_SUB_BG);engineInit(&g);while(g.running){scanKeys();inputPoll(&i);engineUpdate(&g,&i);engineRender(&g);swiWaitForVBlank();}return 0;}
