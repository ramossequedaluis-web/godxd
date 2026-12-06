#ifndef PPDS_ENGINE_H
#define PPDS_ENGINE_H
#include <nds.h>
#include <stdbool.h>
typedef struct { unsigned int frame; bool running; } Game;
typedef struct { u32 down,held; touchPosition touch; } Input;
void engineInit(Game*); void engineUpdate(Game*,Input*); void engineRender(Game*); void inputPoll(Input*);
#endif
