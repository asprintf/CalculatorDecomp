#ifndef EVENTS_H
#define EVENTS_H

/* Nucleus PLUS v1.15 event groups and application timers. */

#include "nucleus/nucleus.h"

struct NuEventGroup {
    struct NuNode created;       /* +0x00 */
    unsigned int id;             /* +0x0C ("EVNT") */
    char name[8];                /* +0x10 */
    unsigned int events;         /* +0x18 */
    unsigned int tasks_waiting;  /* +0x1C */
    struct NuNode *susp_list;    /* +0x20 */
};

/* How to wait for events: for any or for all of them, and whether to clear them. */
#define EV_OR           0
#define EV_OR_CONSUME   1
#define EV_AND          2
#define EV_AND_CONSUME  3

#define TIMER_DISABLE   4
#define TIMER_ENABLE    5

int EVC_Create_Event_Group(struct NuEventGroup *group, const char *name);
int EVC_Delete_Event_Group(struct NuEventGroup *group);
int EVC_Set_Events(struct NuEventGroup *group, unsigned int events, unsigned char operation);
int EVC_Retrieve_Events(struct NuEventGroup *group, unsigned int requested, unsigned char operation,
                        unsigned int *retrieved, unsigned int suspend);
void EVC_Cleanup(void *info);

int TMS_Create_Timer(struct NuAppTimer *timer, const char *name, void (*routine)(unsigned int), unsigned int id,
                     unsigned int initial_time, unsigned int resched_time, unsigned char enable);
int TMS_Delete_Timer(struct NuAppTimer *timer);
int TMS_Reset_Timer(struct NuAppTimer *timer, void (*routine)(unsigned int), unsigned int initial_time,
                    unsigned int resched_time, unsigned char enable);
int TMS_Control_Timer(struct NuAppTimer *timer, unsigned char enable);

#endif /* EVENTS_H */
