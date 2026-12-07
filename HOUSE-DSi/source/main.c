#include <nds.h>
#include "game.h"

Game g_game;
u16 *g_top_pixels;
u16 *g_bottom_pixels;

int main(void) {
    videoSetMode(MODE_5_2D | DISPLAY_BG2_ACTIVE);
    videoSetModeSub(MODE_5_2D | DISPLAY_BG2_ACTIVE);
    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankC(VRAM_C_SUB_BG);

    int topBg = bgInit(2, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    g_top_pixels = (u16 *)bgGetGfxPtr(topBg);
    int bottomBg = bgInitSub(2, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    g_bottom_pixels = (u16 *)bgGetGfxPtr(bottomBg);

    Game_Init();
    Game_Draw();

    while (1) {
        scanKeys();
        Game_Update();
        Game_Draw();
        swiWaitForVBlank();
    }
    return 0;
}
