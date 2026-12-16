#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
typedef enum { AUTO, FORCE_ON, FORCE_OFF } Mode;
typedef enum { HELP, STATS, IMU, ALL, ENV, MOTION, RATE, SET_MODE, INVALID } Action;
typedef struct { Action action; int arg; } Command;

static inline Command parse(const char *s) {
    const char *names[] = {"help", "stats", "read imu", "read all", "display env",
        "display imu", "rate 10", "rate 25", "rate 50", "rate 100",
        "light auto", "light on", "light off"};
    const Command cmd[] = {{HELP,0},{STATS,0},{IMU,0},{ALL,0},{ENV,0},{MOTION,0},
        {RATE,10},{RATE,25},{RATE,50},{RATE,100},
        {SET_MODE,AUTO},{SET_MODE,FORCE_ON},{SET_MODE,FORCE_OFF}};
    for (unsigned i=0; i<sizeof(cmd)/sizeof(cmd[0]); i++)
        if (!strcmp(s,names[i])) return cmd[i];
    return (Command){INVALID,0};
}

typedef struct { int64_t until; bool dark; } Light;
static inline bool update_light(Light *s, int64_t us, int adc, bool event, Mode mode) {
    if (event) s->until = us + 30000000LL;
    if (adc >= 2300) s->dark = true;
    if (adc >= 0 && adc <= 1900) s->dark = false;
    return mode == FORCE_ON || (mode == AUTO && s->dark && us < s->until);
}
