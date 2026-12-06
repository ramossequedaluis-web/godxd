#ifndef PPDS_ENGINE_H
#define PPDS_ENGINE_H
#include <nds.h>
#include <stdbool.h>
#define APPLICANTS_PER_DAY 5
#define DAILY_WAGE_PER_CORRECT 5
#define DAILY_LIVING_COST 20
#define ERROR_FINE 5
typedef enum { SCENE_TITLE=0, SCENE_MODE_MENU, SCENE_NEWSPAPER, SCENE_LOTTERY, SCENE_DESK, SCENE_RESULT, SCENE_DAY_END, SCENE_OPTIONS, SCENE_CREDITS } Scene;
typedef struct {
    unsigned int frame, day, approved, denied;
    unsigned int applicantIndex, processedToday, menuSelection, modeSelection;
    int balance, dailyPay, mistakesToday, correctToday;
    bool daySettled;
    bool running;
    bool lastDecisionCorrect, lastDecisionApprove;
    int lastDecisionReason;
    Scene scene;
} Game;
typedef struct { u32 down, held; touchPosition touch; } Input;
void engineInit(Game *game);
void engineUpdate(Game *game, const Input *input);
void engineRender(const Game *game);
void inputPoll(Input *input);
#endif
