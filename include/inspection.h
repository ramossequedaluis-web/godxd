#ifndef PPDS_INSPECTION_H
#define PPDS_INSPECTION_H
typedef struct { char name[32]; char number[16]; unsigned short expiry; int valid; } Document;
typedef enum { CHECK_NONE, CHECK_MATCH, CHECK_MISMATCH, CHECK_EXPIRED } CheckResult;
CheckResult inspectDocuments(const Document*,const Document*,unsigned short);
#endif
