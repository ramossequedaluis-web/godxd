#include <nds.h>

int main(void) {
    videoSetMode(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);

    int bg = bgInit(2, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    u16 *pixels = (u16 *)bgGetGfxPtr(bg);

    if (pixels) {
        for (int y = 0; y < 192; y++) {
            u16 color;
            if (y < 64)       color = RGB15(31, 0, 0) | BIT(15);
            else if (y < 128) color = RGB15(0, 31, 0) | BIT(15);
            else              color = RGB15(0, 0, 31) | BIT(15);

            for (int x = 0; x < 256; x++) {
                pixels[y * 256 + x] = color;
            }
        }
    }

    while (1) {
        swiWaitForVBlank();
    }

    return 0;
}
