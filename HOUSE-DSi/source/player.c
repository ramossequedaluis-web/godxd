#include <nds.h>
#include "game.h"
#include "player.h"

static int player_x = 120;
static int player_y = 128;
static int jump_velocity = 0;
static int grounded = 1;
static unsigned int animation_clock = 0;
static int walking = 0;

void Player_Init(void) {
    player_x = 120;
    player_y = 128;
    jump_velocity = 0;
    grounded = 1;
    animation_clock = 0;
    walking = 0;
}

void Player_Update(void) {
    const int held = keysHeld();
    walking = 0;

    if (held & KEY_LEFT) {
        player_x -= 2;
        walking = 1;
    }
    if (held & KEY_RIGHT) {
        player_x += 2;
        walking = 1;
    }

    if (player_x < 4) player_x = 4;
    if (player_x > 236) player_x = 236;

    if ((keysDown() & KEY_A) && grounded) {
        jump_velocity = -7;
        grounded = 0;
    }

    if (!grounded) {
        player_y += jump_velocity;
        jump_velocity++;
        if (player_y >= 128) {
            player_y = 128;
            jump_velocity = 0;
            grounded = 1;
        }
    }

    if (walking) animation_clock++;
    else animation_clock = 0;
}

void Player_Draw(void) {
    const int frame = walking && ((animation_clock / 8) & 1);
    Tabby_Draw(player_x, player_y, frame);
}
