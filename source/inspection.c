#include <string.h>
#include "inspection.h"
CheckResult inspectDocuments(const Document*a,const Document*b,unsigned short day){if(!a||!b)return CHECK_NONE;if(!a->valid||!b->valid)return CHECK_MISMATCH;if(a->expiry<day||b->expiry<day)return CHECK_EXPIRED;if(strcmp(a->name,b->name)||strcmp(a->number,b->number))return CHECK_MISMATCH;return CHECK_MATCH;}
