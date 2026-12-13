#ifndef HOUSE_MEI_H
#define HOUSE_MEI_H
#include <stddef.h>
#define HM_LIMIT 64
#define HM_UUID 37
typedef enum { HM_MEMBERSHIP, HM_ROLES, HM_MEMBER_ROLES, HM_INVITE, HM_ASSIGN, HM_REMOVE } hm_op;
typedef enum { HM_RECEIVED, HM_AUTHORIZED, HM_SUBMITTED, HM_PENDING, HM_VERIFIED, HM_FAILED, HM_TIMEOUT, HM_UNVERIFIED } hm_state;
typedef struct {
 char id[65], object[HM_UUID], owner[HM_UUID], actor[HM_UUID], target[HM_UUID], role[HM_UUID];
 hm_op operation;
} hm_request;
typedef struct { hm_state state; char detail[5000]; } hm_reply;
#endif
