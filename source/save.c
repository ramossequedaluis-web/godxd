#include <string.h>
#include "save.h"
void saveDefaults(SaveData*s){if(s){memset(s,0,sizeof(*s));s->day=1;}}
