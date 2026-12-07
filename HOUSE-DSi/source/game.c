#include <stdio.h>
#include <string.h>
#include "game.h"

#define SCREEN_W 256
#define SCREEN_H 192
#define FLOOR_Y 166

#define COL(r,g,b) ((u16)(BIT(15) | RGB15((r),(g),(b))))

static void pixel(int x, int y, u16 color) {
    if (x >= 0 && x < SCREEN_W && y >= 0 && y < SCREEN_H)
        g_top_pixels[y * 256 + x] = color;
}

static void rect(int x, int y, int w, int h, u16 color) {
    if (w <= 0 || h <= 0) return;
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + w > SCREEN_W ? SCREEN_W : x + w;
    int y1 = y + h > SCREEN_H ? SCREEN_H : y + h;
    for (int py = y0; py < y1; py++)
        for (int px = x0; px < x1; px++)
            pixel(px, py, color);
}

static void draw_tabby(int x, int y, int frame) {
    const u16 outline = COL(2, 2, 4);
    const u16 hair = COL(13, 13, 15);
    const u16 skin = COL(14, 10, 9);
    const u16 dress = COL(5, 5, 9);
    const u16 red = COL(13, 2, 3);
    const u16 eye = COL(1, 1, 2);

    // Silueta pixelada original: cabello, vestido y zapatos.
    rect(x + 4, y, 10, 4, outline);
    rect(x + 2, y + 3, 14, 10, hair);
    rect(x + 4, y + 6, 10, 8, skin);
    rect(x + 3, y + 10, 12, 4, hair);
    rect(x + 5, y + 8, 2, 2, eye);
    rect(x + 11, y + 8, 2, 2, eye);
    rect(x + 5, y + 14, 10, 3, red);
    rect(x + 4, y + 17, 12, 12, dress);
    rect(x + 2, y + 18, 3, 8, hair);
    rect(x + 15, y + 18, 3, 8, hair);
    if (frame) {
        rect(x + 5, y + 28, 4, 4, outline);
        rect(x + 12, y + 27, 4, 5, outline);
    } else {
        rect(x + 5, y + 27, 4, 5, outline);
        rect(x + 12, y + 28, 4, 4, outline);
    }
}

static void draw_room(void) {
    const u16 wall = COL(4, 4, 8);
    const u16 wall2 = COL(6, 6, 11);
    const u16 floor = COL(9, 6, 7);
    const u16 wood = COL(7, 3, 3);
    const u16 dark = COL(1, 1, 3);
    const u16 light = COL(15, 11, 6);

    rect(0, 0, 256, 192, wall);
    rect(0, 0, 256, 18, dark);
    for (int x = 0; x < 256; x += 32)
        rect(x, 18, 1, 148, wall2);
    rect(0, FLOOR_Y, 256, 26, floor);
    rect(0, FLOOR_Y, 256, 3, wood);

    // Ventana y luz fría.
    rect(24, 35, 48, 55, dark);
    rect(27, 38, 42, 49, COL(5, 8, 14));
    rect(47, 38, 2, 49, wood);
    rect(27, 61, 42, 2, wood);
    rect(30, 42, 10, 8, COL(8, 11, 17));

    // Cuadro torcido.
    rect(105, 31, 38, 30, dark);
    rect(108, 34, 32, 24, wood);
    rect(112, 38, 24, 16, COL(3, 5, 8));

    // Mueble bajo y lámpara.
    rect(176, 119, 55, 47, dark);
    rect(172, 115, 63, 7, wood);
    rect(180, 123, 21, 22, COL(5, 3, 4));
    rect(207, 123, 19, 22, COL(5, 3, 4));
    rect(197, 88, 4, 27, dark);
    rect(190, 78, 18, 11, light);
    rect(194, 74, 10, 5, COL(12, 8, 4));

    // Puerta al siguiente cuarto.
    rect(238, 92, 18, 74, dark);
    rect(241, 96, 15, 70, wood);
    rect(244, 100, 9, 62, COL(4, 2, 3));
    rect(246, 130, 2, 2, light);

    // Sombras en el suelo.
    rect(0, 185, 256, 7, dark);
}

static void draw_title_scene(void) {
    rect(0, 0, 256, 192, COL(1, 1, 3));
    rect(0, 130, 256, 62, COL(3, 3, 6));
    // Casa en silueta.
    rect(43, 69, 170, 93, COL(2, 2, 4));
    rect(31, 67, 194, 10, COL(2, 2, 4));
    rect(55, 48, 146, 23, COL(2, 2, 4));
    rect(77, 92, 30, 42, COL(8, 3, 4));
    rect(149, 88, 28, 29, COL(7, 7, 11));
    rect(158, 97, 9, 9, COL(12, 9, 5));
    draw_tabby(118, 123, 0);
}

void Game_Init(void) {
    memset(&g_game, 0, sizeof(g_game));
    g_game.state = STATE_TITLE;
    g_game.clock.hour = 20;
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
    g_game.player_x = 48;
    g_game.walk_frame = 0;
    g_game.diary_open = false;
    g_game.inventory.count = 0;
    g_game.inventory.selected = -1;
    memset(&g_game.endings, 0, sizeof(g_game.endings));
    g_game.family.lisa.alive = true;
    g_game.family.melody.alive = true;
    g_game.family.james.alive = true;
    g_game.family.neighbor.alive = true;
}

void Game_UpdateClock(void) {
    if (g_game.clock.frozen) return;
    if (++g_game.clock.frame_counter < HOUSE_FRAMES_PER_MINUTE) return;
    g_game.clock.frame_counter = 0;
    if (++g_game.clock.minute >= 60) {
        g_game.clock.minute = 0;
        if (++g_game.clock.hour >= 24) {
            g_game.clock.hour = 0;
            g_game.state = STATE_TIME_RESET;
        }
    }
}

void Game_HandleTouch(void) {
    if (!(keysDown() & KEY_TOUCH)) return;
    touchPosition touch;
    touchRead(&touch);
    for (int i = 0; i < g_game.inventory.count; i++) {
        int x = 8 + (i % 4) * 62;
        int y = 48 + (i / 4) * 54;
        if (touch.px >= x && touch.px < x + 48 &&
            touch.py >= y && touch.py < y + 42) {
            g_game.inventory.selected = (int8_t)i;
            break;
        }
    }
}

void Game_Update(void) {
    int down = keysDown();
    int held = keysHeld();

    if (g_game.state == STATE_TITLE) {
        if (down & (KEY_START | KEY_A)) Game_StartNewRun();
        return;
    }
    if (g_game.state == STATE_TIME_RESET) {
        if (down & (KEY_A | KEY_START)) Game_StartNewRun();
        return;
    }
    if (g_game.state != STATE_GAMEPLAY) return;

    if (down & KEY_SELECT) g_game.diary_open = !g_game.diary_open;
    if (down & KEY_B) g_game.diary_open = false;

    int moved = 0;
    if (held & KEY_LEFT) { g_game.player_x -= 2; moved = 1; }
    if (held & KEY_RIGHT) { g_game.player_x += 2; moved = 1; }
    if (g_game.player_x < 4) g_game.player_x = 4;
    if (g_game.player_x > 232) g_game.player_x = 232;
    if (moved && (++g_game.walk_frame >= 10)) g_game.walk_frame = 0;

    // La puerta lleva a una segunda habitación de prueba.
    if (g_game.player_x >= 228 && (down & KEY_A)) {
        g_game.current_room = (g_game.current_room + 1) % 2;
        g_game.player_x = 12;
    } else if (g_game.player_x <= 8 && (down & KEY_A)) {
        g_game.current_room = (g_game.current_room + 1) % 2;
        g_game.player_x = 228;
    }

    Game_HandleTouch();
    Game_UpdateClock();
}

void Game_Draw(void) {
    consoleSelect(&g_bottom_console);
    consoleClear();

    if (g_game.state == STATE_TITLE) {
        draw_title_scene();
        iprintf("HOUSE DSi     A/START: JUGAR\n");
        iprintf("------------------------------\n");
        iprintf("Una noche que no termina...\n");
        iprintf("Controles: cruceta + A\n");
        return;
    }

    if (g_game.state == STATE_TIME_RESET) {
        rect(0, 0, 256, 192, COL(1, 1, 3));
        iprintf("       LA NOCHE SE REPITE\n");
        iprintf("\n");
        iprintf("   El reloj ha llegado a medianoche.\n");
        iprintf("   Pulsa A para comenzar otra vez.\n");
        return;
    }

    draw_room();
    draw_tabby(g_game.player_x, 132, g_game.walk_frame / 5);

    iprintf("HOUSE DSi | HABITACION %u\n", (unsigned)(g_game.current_room + 1));
    iprintf("------------------------------\n");
    if (g_game.diary_open) {
        iprintf("DIARIO\n");
        iprintf("La casa esta demasiado silenciosa.\n");
        iprintf("Debo encontrar una salida.\n");
        iprintf("B: cerrar diario\n");
    } else {
        iprintf("CRUCETA: caminar   A: puerta\n");
        iprintf("SELECT: diario     B: cerrar\n");
        iprintf("INVENTARIO: %u/16\n", (unsigned)g_game.inventory.count);
        iprintf("TOCA UN ESPACIO PARA SELECCIONAR\n");
        for (int i = 0; i < 8; i++) {
            if (i < g_game.inventory.count)
                iprintf("%c[%d] OBJETO %d  ", g_game.inventory.selected == i ? '>' : ' ', i + 1, (int)g_game.inventory.items[i]);
            else
                iprintf(" [%d] ---       ", i + 1);
            if ((i & 1) == 1) iprintf("\n");
        }
    }
    iprintf("\nRELOJ %02u:%02u  |  LISA %s MELODY %s\n",
            g_game.clock.hour, g_game.clock.minute,
            g_game.family.lisa.alive ? "OK" : "--",
            g_game.family.melody.alive ? "OK" : "--");
}
