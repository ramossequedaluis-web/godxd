#include <string.h>
#include "game.h"

void Game_Init(void) {
    memset(&g_game, 0, sizeof(g_game));

    g_game.state = STATE_TITLE;
    g_game.clock.hour = 20;
    g_game.clock.minute = 0;
    g_game.inventory.selected = -1;

    g_game.family.lisa.alive = true;
    g_game.family.melody.alive = true;
    g_game.family.james.alive = true;
    g_game.family.neighbor.alive = true;
}

void Game_StartNewRun(void) {
    g_game.state = STATE_GAMEPLAY;
    g_game.clock.hour = 20;
    g_game.clock.minute = 0;
    g_game.clock.frame_counter = 0;
    g_game.clock.frozen = false;
    g_game.current_room = 0;

    g_game.family.lisa.alive = true;
    g_game.family.melody.alive = true;
    g_game.family.james.alive = true;
    g_game.family.neighbor.alive = true;

    g_game.inventory.count = 0;
    g_game.inventory.selected = -1;
}

void Game_Update(void) {
    const int down = keysDown();

    switch (g_game.state) {
        case STATE_TITLE:
            if (down & KEY_START) {
                Game_StartNewRun();
            }
            break;

        case STATE_GAMEPLAY:
            if (down & KEY_SELECT) {
                g_game.diary_open = !g_game.diary_open;
            }
            Game_HandleTouch();
            Game_UpdateClock();
            break;

        case STATE_INVENTORY:
            Game_HandleTouch();
            if (down & KEY_B) {
                g_game.state = STATE_GAMEPLAY;
            }
            break;

        case STATE_TIME_RESET:
            if (down & (KEY_A | KEY_START)) {
                Game_StartNewRun();
            }
            break;

        case STATE_ENDING:
            if (down & KEY_START) {
                g_game.state = STATE_TITLE;
            }
            break;

        default:
            g_game.state = STATE_TITLE;
            break;
    }
}

void Game_UpdateClock(void) {
    if (g_game.clock.frozen) {
        return;
    }

    g_game.clock.frame_counter++;

    if (g_game.clock.frame_counter < HOUSE_FRAMES_PER_MINUTE) {
        return;
    }

    g_game.clock.frame_counter = 0;
    g_game.clock.minute++;

    if (g_game.clock.minute >= 60) {
        g_game.clock.minute = 0;
        g_game.clock.hour++;
    }

    if (g_game.clock.hour >= 24) {
        g_game.clock.hour = 0;
        g_game.state = STATE_TIME_RESET;
    }
}

void Game_HandleTouch(void) {
    if (!(keysDown() & KEY_TOUCH)) {
        return;
    }

    touchPosition touch;
    touchRead(&touch);

    // La pantalla inferior reserva una cuadrícula de 4 columnas x 2 filas.
    for (int i = 0; i < g_game.inventory.count; i++) {
        const int x = 8 + (i % 4) * 62;
        const int y = 48 + (i / 4) * 54;

        if (touch.px >= x && touch.px < x + 48 &&
            touch.py >= y && touch.py < y + 42) {
            g_game.inventory.selected = (int8_t)i;
            break;
        }
    }
}

void Game_Draw(void) {
    consoleSelect(&g_top_console);
    consoleClear();

    if (g_game.state == STATE_TITLE) {
        iprintf("HOUSE DSi\n");
        iprintf("--------------------------\n");
        iprintf("\n");
        iprintf("A haunted house awaits.\n");
        iprintf("\n");
        iprintf("START: New game\n");
    } else if (g_game.state == STATE_TIME_RESET) {
        iprintf("THE NIGHT REPEATS\n");
        iprintf("\n");
        iprintf("Press A to begin again.\n");
    } else if (g_game.state == STATE_ENDING) {
        iprintf("ENDING\n");
        iprintf("Press START for title.\n");
    } else {
        iprintf("HOUSE DSi - EXPLORATION\n");
        iprintf("--------------------------\n");
        iprintf("Room: %u\n", g_game.current_room);
        iprintf("Use the D-pad to explore\n");
        iprintf("SELECT: Diary\n");
        if (g_game.diary_open) {
            iprintf("\nDIARY\nNo notes yet.\n");
        }
    }

    consoleSelect(&g_bottom_console);
    consoleClear();

    iprintf("INVENTORY                 \n");
    iprintf("--------------------------\n");
    iprintf("Touch an item slot.       \n");
    iprintf("                         \n");

    for (int i = 0; i < 8; i++) {
        if (i < g_game.inventory.count) {
            iprintf("%c[%d] ITEM %d ",
                    (g_game.inventory.selected == i) ? '>' : ' ',
                    i + 1,
                    (int)g_game.inventory.items[i]);
        } else {
            iprintf(" [%d] ---     ", i + 1);
        }

        if ((i % 2) == 1) {
            iprintf("\n");
        }
    }

    iprintf("\nTIME %02u:%02u\n",
            g_game.clock.hour, g_game.clock.minute);
    iprintf("LISA %s  MELODY %s\n",
            g_game.family.lisa.alive ? "OK" : "--",
            g_game.family.melody.alive ? "OK" : "--");
}
