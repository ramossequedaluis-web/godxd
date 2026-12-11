#ifndef HOUSE_DSI_SAVE_H
#define HOUSE_DSI_SAVE_H

#include <stdbool.h>
#include "game.h"

bool Save_Init(void);
bool Save_HasData(void);
bool Save_Load(Game *game);
bool Save_Write(const Game *game);

#endif
