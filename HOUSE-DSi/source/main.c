#include <nds.h>
#include "game.h"

Game g_game;
PrintConsole g_top_console;
PrintConsole g_bottom_console;

int main(void) {
    videoSetMode(MODE_0_2D);
    videoSetModeSub(MODE_0_2D);

    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankC(VRAM_C_SUB_BG);

    consoleInit(&g_top_console, 0, BgType_Text4bpp,
                BgSize_T_256x256, 31, 0, true, true);
    consoleInit(&g_bottom_console, 0, BgType_Text4bpp,
                BgSize_T_256x256, 31, 0, false, true);

    Game_Init();

    while (1) {
        swiWaitForVBlank();
        scanKeys();
        Game_Update();
        Game_Draw();
    }

    return 0;
}
