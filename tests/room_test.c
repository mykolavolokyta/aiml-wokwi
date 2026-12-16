#include <assert.h>
#include <stdio.h>
#include "room.h"

int main(void) {
    Light s={0};
    assert(!update_light(&s,0,3000,false,AUTO));
    assert(update_light(&s,1,3000,true,AUTO));
    assert(update_light(&s,2,2000,false,AUTO));
    assert(!update_light(&s,3,1900,false,AUTO));
    assert(!update_light(&s,4,2200,false,AUTO));
    assert(update_light(&s,5,2300,false,AUTO));
    assert(update_light(&s,30000000,2300,false,AUTO));
    assert(!update_light(&s,30000001,2300,false,AUTO));
    assert(update_light(&s,30000002,100,false,FORCE_ON));
    assert(!update_light(&s,30000003,3500,true,FORCE_OFF));
    assert(update_light(&s,30000004,3500,false,AUTO));
    assert(parse("stats").action==STATS);
    assert(parse("help").action==HELP);
    assert(parse("rate 100").arg==100);
    assert(parse("rate 0").action==INVALID);
    assert(parse("rate 50x").action==INVALID);
    assert(parse("display env").action==ENV);
    assert(parse("read imu").action==IMU);
    assert(parse("light off").arg==FORCE_OFF);
    puts("PASS: occupancy, timeout, hysteresis, overrides and command parsing");
}
