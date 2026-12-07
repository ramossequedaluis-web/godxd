#ifndef HOUSE_DSI_GAME_H
#define HOUSE_DSI_GAME_H

#include <nds.h>
#include <stdbool.h>
#include <stdint.h>
#include "states.h"

#define HOUSE_MAX_ITEMS 16
#define HOUSE_FRAMES_PER_MINUTE 180

typedef enum {
    ITEM_NONE = 0,
    ITEM_AXE,
    ITEM_SLINGSHOT,
    ITEM_BOWLING_BALL,
    ITEM_BEAR_TRAP,
    ITEM_MILK,
    ITEM_SHOTGUN,
    ITEM_DOLLY,
    ITEM_KEYS
} ItemID;

typedef struct {
    ItemID items[HOUSE_MAX_ITEMS];
    uint8_t count;
    int8_t selected;
} Inventory;

typedef struct {
    uint8_t hour;
    uint8_t minute;
    uint16_t frame_counter;
    bool frozen;
} GameClock;

typedef struct {
    bool alive;
    bool undead;
    bool rescued;
} FamilyMember;

typedef struct {
    FamilyMember lisa;
    FamilyMember melody;
    FamilyMember james;
    FamilyMember neighbor;
} FamilyState;

typedef struct {
    bool patricide;
    bool good_girl;
    bool the_song;
    bool family;
    bool the_end;
    bool a_new_friend;
    uint8_t frogs_found;
} EndingFlags;

typedef struct {
    GameState state;
    Inventory inventory;
    GameClock clock;
    FamilyState family;
    EndingFlags endings;
    uint16_t current_room;
    bool diary_open;
    int16_t player_x;
    int16_t player_y;
    uint8_t walk_frame;
    uint16_t scene_timer;
    uint16_t loading_target_room;
    bool loading_to_intro;
} Game;

extern Game g_game;
extern PrintConsole g_bottom_console;
extern u16 *g_top_pixels;

void Game_Init(void);
void Game_Update(void);
void Game_Draw(void);
void Game_StartNewRun(void);
void Game_UpdateClock(void);
void Game_HandleTouch(void);

#endif
