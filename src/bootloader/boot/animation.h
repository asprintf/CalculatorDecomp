#ifndef ANIMATION_H
#define ANIMATION_H

/* Animated pictures, drawn by a thread of their own. */

struct Animation {
    const char *file;             /* +0x00 */
    unsigned int first_frame;     /* +0x04 */
    unsigned int frame;           /* +0x08: shown last */
    unsigned int thread;          /* +0x0C */
    unsigned int events[10];      /* +0x10: event group: 1 = stop, 2 = stopped */
};

extern struct Animation g_boot_animation;
extern struct Animation g_power_animation;

unsigned int anim_get_frame(const struct Animation *anim);
void anim_stop(struct Animation *anim);
int anim_start(struct Animation *anim);
void *anim_task(void *arg);

#endif /* ANIMATION_H */
