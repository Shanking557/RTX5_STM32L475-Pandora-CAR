#ifndef LINE_CONTROL_H
#define LINE_CONTROL_H

/* Default average encoder counts for 16 cm. KEY2 overrides until reset. */
#define TRACK_16CM_COUNTS 1175
#define STRAIGHT_COUNTS 130  /* encoder counts per 100 ms */
#if STRAIGHT_COUNTS < 88 || STRAIGHT_COUNTS > 130
#error STRAIGHT_COUNTS must be between 88 and 130
#endif
#if TRACK_16CM_COUNTS < 160 || TRACK_16CM_COUNTS > 2000
#error TRACK_16CM_COUNTS must be between 160 and 2000
#endif

/* Line position and nominal differential speed. S8 (left) through S1 (right) have weights -7,-5,...,+7.
 * Speed units are encoder counts per 100 ms, not PWM or measured speed. */
enum { BASE_COUNTS = 88, COUNTS_PER_WEIGHT = 6 };
typedef struct {
    int error10, left, right;
    const char *turn;
} TrackPreview;

static TrackPreview preview(uint8_t bits, int online, int calibrating)
{
    TrackPreview p = {0, 0, 0, "NO RX"};
    if (!online) return p;
    if (calibrating) { p.turn = "CAL"; return p; }
    if (!bits) { p.turn = "LOST"; return p; }
    if (bits == 0xff) { p.turn = "ALL BLK"; return p; }

    int sum = 0, count = 0;
    for (int i = 0; i < 8; ++i) {
        if (bits & (1U << i)) {
            sum += 7 - 2*i;
            ++count;
        }
    }
    /* Round symmetrically to avoid bias toward either wheel. */
    int sign = (sum > 0) - (sum < 0);
    p.error10 = sign * ((abs(sum)*10 + count/2) / count);
    int delta = sign * ((abs(sum)*COUNTS_PER_WEIGHT + count/2) / count);
    p.left = BASE_COUNTS + delta;
    p.right = BASE_COUNTS - delta;
    p.turn = sum < 0 ? "LEFT" : sum > 0 ? "RIGHT" : "CENTER";
    return p;
}

/* Included by test_task.c. One owner for keys, PI state and motor commands.
 * Times in ms, wheel goals in encoder counts per 100 ms. */
enum { RX_MS=100, LOST_MS=80, EDGE_MEMORY_MS=100,  PI_MS=50, RAMP_MS=250 };

enum {
    AXLE_MM=160, STRIPE_MM=20, ALIGN_SPEED=72,
    SPIN_SPEED=76, SLOW_SPIN=48, SPIN_STEP=6, TURN_DEG=90,
    MAX_DPS=115, MIN_DPS=55, TURN_LIMIT_MS=2000, EXIT_MIN_DEG=72
};

/* Snapshot both 16-bit timers without consuming the PI interval. Only used
 * over a single short segment (<32768 counts on each wheel). */
typedef struct { uint16_t l,r; } WheelMark;

static WheelMark mark_wheels(void)
{
    WheelMark m = { ENCODER_LEFT_TIMER->CNT, ENCODER_RIGHT_TIMER->CNT };
    return m;
}

static int travel(WheelMark start, int *left, int *right)
{
    WheelMark m = mark_wheels();
    int l = ENCODER_LEFT_SIGN*(int16_t)(m.l-start.l);
    int r = ENCODER_RIGHT_SIGN*(int16_t)(m.r-start.r);
    if (left) *left=l;
    if (right) *right=r;
    return (l+r)/2;
}

typedef struct {
    TrackRx rx;
    const char *imu_state;
    int imu_ok, yaw_cd, dps;
    const char *status;
    uint32_t run_ms;
    uint8_t last_bits;
    int seek, seek_degrees, seen_deg;
    uint8_t seen_bits;
    int running, online, cal, waiting, left, right, actual_l, actual_r;
    int axle, measured, measuring, tape_l, tape_r;
    int advance, cut, diagnostic, stop_rate, stop_l, stop_r, stop_gl, stop_gr;
    uint8_t cut_bits;
    const char *stop_phase;
} Panel;

typedef struct {
    Panel ui;
    WheelPair wheels;
    enum { FOLLOW, ALIGN, BRAKE, SPIN, SETTLE, TRIM } phase;
    uint32_t phase_at, ramp_at, edge_at, spin_at, key2_at, tape_at;
    WheelMark edge, tape, gap_origin;
    int straight_frames, bridging;
    int wide, span, edge_done, away, key2_down, left_line, tried_trim;
    int stable, turn_side_hits, trim_start, contiguous;
    int seek_yaw, spin_speed, slowing, stopped_sample;
    int side, confirmed, centered;
    uint32_t received, cal_seen, request, start, sample, good, press, white, released;
    int armed, pressing, holding, cal_lock, previous10, cal_guard;
} Controller;

static void save_motion(Panel *u)
{
    u->stop_rate=u->dps;
    u->stop_l=u->actual_l;
    u->stop_r=u->actual_r;
    u->stop_gl=u->left;
    u->stop_gr=u->right;
}

static void halt_drive(Controller *c, const char *reason)
{
    motor_Stop();
    Panel *u=&c->ui;
    if (u->running && c->phase!=FOLLOW) {
        u->diagnostic=1;
        u->stop_phase=u->status;
        if (c->phase!=SETTLE) {
            save_motion(u);
            u->cut_bits=u->rx.bits;
            u->cut=u->seek_degrees;
        }
    }
    c->phase = FOLLOW;
    u->running = 0;
    u->seek = 0;
    u->status = reason;
    u->left = u->right = 0;
    u->actual_l = u->actual_r = 0;
    c->armed = c->pressing = c->holding = 0;
    c->cal_lock = 1;
}

/* Stopped only. KEY2 release starts/finishes a manually rolled 160 mm.
 * KEY1 cancels without leaving a pending start. Keep prior scale on error. */
static int measure_axle(Controller *c, uint32_t now, int key0, int key1, int key2)
{
    Panel *u=&c->ui;
    if (!key2 && !c->key2_down && !u->measuring) return 0;
    c->armed=c->pressing=c->holding=0;
    c->cal_lock=1;
    motor_Stop();
    if (u->measuring) travel(c->tape,&u->tape_l,&u->tape_r);
    if (key0 || key1 || u->cal || u->waiting || (u->measuring && now-c->tape_at>60000)) {
        if (u->measuring) u->status="CANCEL";
        u->measuring=0;
        c->key2_down=key2 ? -1 : 0;
    } else if (key2) {
        if (!c->key2_down) { c->key2_at=now; c->key2_down=1; }
    } else {
        int tap=c->key2_down==1 && now-c->key2_at>=35 && now-c->key2_at<1500;
        c->key2_down=0;
        if (tap && !u->measuring) {
            c->tape=mark_wheels();
            c->tape_at=now;
            u->diagnostic=u->tape_l=u->tape_r=0;
            u->measuring=1;
            u->status="PUSH 16cm";
        } else if (tap) {
            int n=(u->tape_l+u->tape_r)/2;
            u->measuring=0;
            if (n>=160 && n<=2000 && abs(u->tape_l-u->tape_r)*10<=n) {
                u->axle=n;
                u->measured=1;
                u->status="DIST OK";
            } else u->status="DIST INVALID";
        }
    }
    return 1;
}

static void begin_turn(Controller *c, int side, uint32_t now)
{
    Panel *u = &c->ui;
    u->seek = side;
    u->seek_degrees = u->seen_deg = u->seen_bits = u->cut = u->cut_bits = 0;
    c->phase = ALIGN;
    c->phase_at = now;
    c->edge_done = c->away = c->left_line = c->tried_trim = 0;
    c->centered = c->side = c->confirmed = c->wide = 0;
    u->status = side < 0 ? "ALIGN LEFT" : "ALIGN RIGHT";
}

static int edge_side(uint8_t bits)
{
    return ((bits & 0x03)!=0) - ((bits & 0xc0)!=0);
}

static void observe_line(Controller *c, uint8_t bits, uint32_t now)
{
    Panel *u = &c->ui;
    if (now-c->edge_at > EDGE_MEMORY_MS || !c->contiguous) c->confirmed = 0;
    if (!bits) {
        if (c->confirmed) begin_turn(c,c->confirmed,now);
        c->side = c->confirmed = c->wide = 0;
        return;
    }
    u->last_bits = bits;
    int side=edge_side(bits);
    if ((bits & 0xc0) && (bits & 3)) c->confirmed=0;
    int wide = (side < 0 && (bits & 0x70)==0x70) ||
               (side > 0 && (bits & 0x0e)==0x0e);
    if (side) {
        if (side!=c->side || now-c->edge_at>30 || !c->contiguous) {
            c->confirmed=0;
            c->edge=mark_wheels();
            c->span=0;
        } else {
            c->span=travel(c->edge,NULL,NULL);
            c->confirmed=side;
            if (wide && c->wide) {
                begin_turn(c,side,now);
                return;
            }
        }
        c->edge_at=now;
    }
    c->wide = wide;
    c->side = side;
}

static int centered(uint8_t bits)
{
    return (bits & 0x18) && !(bits & 0xc3);
}

/* Only accept a contiguous stripe through S4/S5, not a side branch. */
static int exit_line(uint8_t bits)
{
    return bits==0x08 || bits==0x10 || bits==0x18 ||
           bits==0x0c || bits==0x30 || bits==0x1c || bits==0x38;
}

static void align_step(Controller *c, uint32_t now, int fresh)
{
    Panel *u=&c->ui;
    int pos=travel(c->edge,NULL,NULL);
    int width=(u->axle*STRIPE_MM+AXLE_MM/2)/AXLE_MM;
    if (fresh) {
        if (!c->edge_done) {
            if (edge_side(u->rx.bits)==u->seek) {
                c->span=pos;
                c->away=0;
            } else if (++c->away>=2) c->edge_done=1;
        }
        c->centered=centered(u->rx.bits) ? c->centered+1 : 0;
        if (c->centered>=8) {
            c->phase=FOLLOW;
            u->seek=0;
            u->status="RUN";
            c->previous10=preview(u->rx.bits,1,0).error10;
            c->good=now;
            return;
        }
    }
    /* Use the same stripe midpoint for both early-wide and late-loss triggers.
     * Very long side hits can be curves, not a reliable perpendicular stripe. */
    u->advance=pos-c->span/2;
    if (c->span>2*width+20) { halt_drive(c,"EDGE LONG"); return; }
    if (u->advance>=u->axle) {
        if (!c->edge_done) { halt_drive(c,"EDGE UNCLEAR"); return; }
        motor_Stop();
        c->stopped_sample=0;
        c->phase=BRAKE;
        c->phase_at=now;
        u->status="BRAKE";
    } else if (now-c->phase_at >= 400U+(uint32_t)u->axle*2U) {
        halt_drive(c,"ALIGN TIME");
    }
}

/* Board Z is positive for left turns, seek is positive for right turns. */
static int turn_rate(const Panel *u)
{
    return -u->seek*u->dps;
}

static int spin_goal(Controller *c)
{
    /* Angle loop requests yaw rate. Rate error trims wheel speed feedforward.
     * Keep the wheel PI loop independent of the line sensor frame cadence. */
    int desired = (TURN_DEG-c->ui.seek_degrees)*2;
    if (desired > MAX_DPS) desired = MAX_DPS;
    if (desired < MIN_DPS || c->slowing) desired = MIN_DPS;
    int target = SLOW_SPIN + (desired-MIN_DPS)*(SPIN_SPEED-SLOW_SPIN)/(MAX_DPS-MIN_DPS);
    target += (desired-turn_rate(&c->ui))/5;
    if (target > SPIN_SPEED) target = SPIN_SPEED;
    /* Keep rate feedback active even when a side sensor requests slowing. */
    if (target < 42) target = 42;
    if (!c->spin_speed) return c->spin_speed = SLOW_SPIN;
    int change = target-c->spin_speed;
    if (change > SPIN_STEP) change = SPIN_STEP;
    if (change < -SPIN_STEP) change = -SPIN_STEP;
    c->spin_speed += change;
    return c->spin_speed;
}

static int on_turn_side(int side, uint8_t bits)
{
    return side<0 ? (bits==0x20 || bits==0x60) : (bits==0x04 || bits==0x06);
}

static void settle(Controller *c, uint32_t now)
{
    Panel *u=&c->ui;
    motor_Stop();
    save_motion(u);
    u->cut=u->seek_degrees;
    u->cut_bits=u->rx.bits;
    c->stable=c->centered=c->turn_side_hits=c->stopped_sample=0;
    c->phase=SETTLE;
    c->phase_at=now;
    u->status="SETTLE";
}

static void turn_step(Controller *c, uint32_t now, int fresh)
{
    Panel *u=&c->ui;
    uint8_t bits=u->rx.bits;
    uint32_t dt=now-c->phase_at;
    if (fresh && !(bits & 0x18)) c->left_line=1;
    if (c->phase==ALIGN) { align_step(c,now,fresh); return; }
    if (c->phase==BRAKE) {
        u->advance=travel(c->edge,NULL,NULL)-c->span/2;
    } else {
        int angle=u->yaw_cd-c->seek_yaw;
        if (angle>18000) angle-=36000;
        if (angle< -18000) angle+=36000;
        angle *= -u->seek;
        u->seek_degrees=angle>0 ? angle/100 : 0;
        if (angle< -500) { halt_drive(c,"WRONG TURN"); return; }
        if (angle>10000) { halt_drive(c,"OVER TURN"); return; }
        if (fresh && u->seek_degrees>=35 && bits) {
            u->seen_deg=u->seek_degrees;
            u->seen_bits=bits;
        }
    }

    if (c->phase==BRAKE || c->phase==SETTLE) {
        if (dt>=350) { halt_drive(c,"BRAKE TIME"); return; }
        if (!c->stopped_sample || abs(u->dps)>12 ||
            abs(u->actual_l)>6 || abs(u->actual_r)>6) {
            c->stable=c->centered=c->turn_side_hits=0;
            return;
        }
        if (c->phase==BRAKE) {
            c->spin_speed=c->slowing=c->centered=0;
            c->phase=SPIN;
            c->spin_at=c->phase_at=now;
            c->seek_yaw=u->yaw_cd;
            u->status=u->seek<0 ? "TURN LEFT" : "TURN RIGHT";
            return;
        }
        /* Count new observations only after both wheels have stopped. */
        if (!c->stable) { c->stable=1; return; }
        /* Only after stopping near 90 degrees, tolerate one missing
         * middle sensor (S6/S4 or S5/S3). Never use this to cut a spin. */
        int split=u->seek_degrees>=82 && u->seek_degrees<=96 &&
                  (bits==0x28 || bits==0x14);
        if (fresh) {
            int toward=on_turn_side(u->seek,bits);
            c->centered=(exit_line(bits) || split) ? c->centered+1 : 0;
            c->turn_side_hits=toward ? c->turn_side_hits+1 : 0;
        }
        if (c->centered>=(split ? 3 : 2) && c->left_line && u->seek_degrees>=EXIT_MIN_DEG) {
            c->phase=FOLLOW;
            u->seek=0;
            u->status="RUN";
            c->previous10=preview(bits,1,0).error10;
            c->good=c->ramp_at=now;
        } else if (!c->tried_trim && c->turn_side_hits>=2 && c->left_line &&
                   u->seek_degrees<88 && now-c->spin_at<TURN_LIMIT_MS-150) {
            c->tried_trim=1;
            c->trim_start=u->seek_degrees;
            c->phase=TRIM;
            c->phase_at=now;
            u->status="TRIM";
        } else if (dt>=220) halt_drive(c,"EXIT LOST");
        return;
    }
    if (now-c->spin_at>=TURN_LIMIT_MS) { halt_drive(c,"SEEK TIMEOUT"); return; }
    if (c->phase==TRIM) {
        /* One short continuation, never reverse or search blindly. */
        int toward=on_turn_side(u->seek,bits);
        if (!toward || dt>=150 || u->seek_degrees>=90 ||
            u->seek_degrees>=c->trim_start+6 || now-c->received>=30)
            settle(c,now);
        return;
    }
    if (dt>=450 && u->seek_degrees<5) { halt_drive(c,"YAW CHECK"); return; }
    if (fresh) {
        if (u->seek_degrees>=45 && (bits&0x3c)) c->slowing=1;
        int matched=c->left_line && u->seek_degrees>=EXIT_MIN_DEG && exit_line(bits);
        c->centered=matched ? c->centered+1 : 0;
    }
    int lead=(turn_rate(u)+10)/20;
    if (lead<2) lead=2;
    if (lead>12) lead=12;
    if (u->seek_degrees>=TURN_DEG-lead || c->centered>=2) settle(c,now);
}

/* A short release starts, but the first pressed sample stops immediately. */
static void control_step(Controller *c, TrackRx r, uint32_t now, int key0, int key1, int key2)
{
    Panel *u = &c->ui;
    int fresh = r.frames != u->rx.frames;
    if (!u->axle) u->axle=TRACK_16CM_COUNTS;
    if (fresh) {
        c->contiguous=(r.frames-u->rx.frames==1 && now-c->received<=30);
        if (!c->contiguous) c->centered=c->turn_side_hits=0;
        c->received=now;
    }
    if (r.cal_frames != u->rx.cal_frames) {
        c->cal_seen = now;
        u->waiting = 0;
        c->cal_guard = r.cal_state == 1 || r.cal_state == 2;
        c->request = now;
    }
    u->rx = r;
    u->online = r.frames && now-c->received < RX_MS;
    u->cal = r.cal_frames && now-c->cal_seen < 500;
    /* Do not let a lost status packet re-enable driving mid-calibration. */
    if (now-c->request >= 11000) { u->waiting = 0; c->cal_guard = 0; }
    else if (c->cal_guard && !u->cal && now-c->request >= 500) u->waiting = 2;

    if (!u->imu_ok) {
        if (u->running) halt_drive(c,"GYRO STOP");
        c->armed = c->pressing = c->holding = 0;
        c->cal_lock = 1;
        u->measuring=c->key2_down=0;
        return;
    }
    if (!u->running) {
        if (measure_axle(c,now,key0,key1,key2)) return;
        if (!key0) c->holding = c->cal_lock = 0;
        if (!u->online || u->cal || u->waiting || key1) c->cal_lock = 1;
        if (key0 && !c->cal_lock) {
            if (!c->holding) { c->white = now; c->holding = 1; }
            if (now-c->white >= 2000) {
                c->cal_lock = 1;
                c->request = now;
                c->cal_guard = 1;
                u->waiting = track_calibrate() ? 1 : 2;
                u->status = "IDLE";
            }
        }
        if (!u->online || key0 || u->cal || u->waiting) {
            c->armed = c->pressing = 0;
            if (!u->online && now-c->request >= 500 && !u->waiting) {
                track_request_mode(0);
                c->request = now;
            }
            return;
        }
        if (!c->armed) {
            if (!key1) { c->armed = 1; c->released = now; }
            return;
        }
        if (c->armed == 1) {
            if (key1) c->armed = 0;
            else if (now-c->released >= 50) c->armed = 2;
            return;
        }
        if (key1) {
            if (!c->pressing) { c->press = now; c->pressing = 1; }
            return;
        }
        if (!c->pressing) return;
        c->armed = c->pressing = 0;
        if (now-c->press < 35 || now-c->press > 800) return;
        TrackPreview p = preview(r.bits,1,0);
        if (!(r.bits & 0x18) || (r.bits & 0xC3) || abs(p.error10)>20) {
            u->status = "ALIGN LINE";
            return;
        }
        c->previous10 = p.error10;
        c->side = c->confirmed = c->centered = u->seek = 0;
        u->last_bits = r.bits;
        u->diagnostic=u->advance=u->cut=u->cut_bits=0;
        c->straight_frames=c->bridging=0;
        u->run_ms = 0;
        c->phase = FOLLOW;
        c->wide = u->seek_degrees = u->seen_deg = u->seen_bits = 0;
        c->ramp_at = c->start = c->sample = c->good = now;
        wheels_start(&c->wheels, BASE_COUNTS/2);
        u->left = u->right = BASE_COUNTS/2;
        u->status = "RUN";
        u->running = 1;
        motor_SetSpeed(c->wheels.left.pwm,c->wheels.right.pwm);
        return;
    }

    uint32_t elapsed = now-c->start;
    u->run_ms = elapsed;
    if (key1) { halt_drive(c,"KEY STOP"); return; }
    if (!u->online) { halt_drive(c,"RX TIMEOUT"); return; }
    if (u->cal) { halt_drive(c,"CAL STOP"); return; }
    if (r.bits == 0xff) { halt_drive(c,"ALL BLACK"); return; }
    if (c->phase == FOLLOW && fresh) {
        observe_line(c,r.bits,now);
        if (r.bits) {
            int near=r.bits==0x10 || r.bits==0x08 || r.bits==0x18;
            if (!near || !c->contiguous) c->straight_frames=0;
            if (near && c->straight_frames<5) ++c->straight_frames;
            c->bridging=0;
        } else if (c->phase==FOLLOW && c->straight_frames>=5 &&
                   c->contiguous && abs(u->dps)<=15) {
            c->bridging=1;
            c->gap_origin=mark_wheels();
            c->straight_frames=0;
        } else if (!c->contiguous) c->bridging=0;
    }
    if (c->phase!=FOLLOW) c->straight_frames=c->bridging=0;
    if (c->phase != FOLLOW) {
        turn_step(c,now,fresh);
        if (!u->running) return;
    } else if (r.bits) c->good = now;
    else {
        /* Only bridge short dropouts on a stable straight, at most ~18 mm. */
        if (now-c->received>=30 || abs(u->dps)>15) c->bridging=0;
        if (now-c->good >= (c->bridging ? 150U : LOST_MS) ||
            (c->bridging && travel(c->gap_origin,NULL,NULL)>=u->axle*18/AXLE_MM)) {
            halt_drive(c,"LOST");
            return;
        }
    }

    unsigned dt = now-c->sample;
    if (dt < PI_MS) return;
    if (dt > 65) { halt_drive(c,"TIMING"); return; }
    c->sample = now;
    if (c->phase == ALIGN) {
        int remain=u->axle-u->advance;
        u->left=u->right=remain<80 ? 45+remain*(ALIGN_SPEED-45)/80 : ALIGN_SPEED;
    } else if (c->phase == BRAKE || c->phase == SETTLE) {
        u->left = u->right = 0;
    } else if (c->phase == TRIM) {
        u->left=u->seek*42;
        u->right=-u->left;
    } else if (c->phase == SPIN) {
        u->left = u->seek * spin_goal(c);
        u->right = -u->left;
    } else if (c->bridging) {
        u->left=u->right=55;
        c->previous10=0;
    } else {
        elapsed = now-c->ramp_at;
        /* Keep the last direction through brief gaps. D limited to 8 counts. */
        int e = r.bits ? preview(r.bits,1,0).error10 : c->previous10;
        int d = (e-c->previous10)*5/(int)dt;
        if (d > 8) d = 8;
        if (d < -8) d = -8;
        c->previous10 = e;
        int base = elapsed >= RAMP_MS ? BASE_COUNTS :
                   BASE_COUNTS/2 + (BASE_COUNTS/2)*(int)elapsed/RAMP_MS;
        /* Add speed only on a fresh, centered line after the launch ramp. */
        if (elapsed > RAMP_MS && now-c->received < 30 &&
            abs(e)<=10 && exit_line(r.bits)) {
            int next=(u->left+u->right)/2+5;
            if (next>base) base=next<STRAIGHT_COUNTS ? next : STRAIGHT_COUNTS;
        }
        int delta = (e*COUNTS_PER_WEIGHT + (e<0 ? -5 : 5))/10 + d;
        int limit = base-35;
        if (delta > limit) delta = limit;
        if (delta < -limit) delta = -limit;
        u->left = base+delta;
        u->right = base-delta;
    }
    /* Require a complete encoder interval at zero command before reversing. */
    if (c->phase == BRAKE || c->phase == SETTLE)
        c->stopped_sample = !c->wheels.left.goal && !c->wheels.right.goal;
    const char *fault = wheels_sample(&c->wheels,u->left,u->right,dt);
    u->actual_l = c->wheels.left.speed;
    u->actual_r = c->wheels.right.speed;
    if (fault) {
        /* On fault wheels_sample leaves the applied goals unchanged. */
        u->left=c->wheels.left.goal;
        u->right=c->wheels.right.goal;
        halt_drive(c,fault);
        return;
    }
    motor_SetSpeed(c->wheels.left.pwm,c->wheels.right.pwm);
}

#endif
