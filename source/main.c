#include <nds.h>
#include "engine.h"

int main(void) {
    Game game;
    Input input = {0};

    videoSetMode(MODE_0_2D);
    videoSetModeSub(MODE_0_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankC(VRAM_C_SUB_BG);

    engineInit(&game);

    while (game.running) {
        scanKeys();
        inputPoll(&input);
        engineUpdate(&game, &input);
        engineRender(&game);
        swiWaitForVBlank();
    }

    return 0;
}
