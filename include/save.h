#ifndef PPDS_SAVE_H
#define PPDS_SAVE_H
typedef struct { unsigned int day; int money; unsigned int decisions; } SaveData;
void saveDefaults(SaveData*);
#endif
