#ifndef PPDS_ENGINE_H
#define PPDS_ENGINE_H
#include <nds.h>
#include <stdbool.h>
#define APPLICANTS_PER_DAY 5
typedef enum { SCENE_TITLE=0, SCENE_MODE_MENU, SCENE_NEWSPAPER, SCENE_LOTTERY, SCENE_DESK, SCENE_RESULT, SCENE_OPTIONS, SCENE_CREDITS } Scene;
typedef struct {
    unsigned int frame, day, approved, denied;
    unsigned int applicantIndex, processedToday, menuSelection, modeSelection;
    bool running;
    bool lastDecisionCorrect, lastDecisionApprove;
    Scene scene;
} Game;
typedef struct { u32 down, held; touchPosition touch; } Input;
void engineInit(Game *game);
void engineUpdate(Game *game, const Input *input);
void engineRender(const Game *game);
void inputPoll(Input *input);
#endif
