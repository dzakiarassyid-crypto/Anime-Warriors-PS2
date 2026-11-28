/*
 * ANIME WARRIORS - PS2 EDITION
 * First playable prototype: 1P vs CPU, side-view arena combat.
 * Original homebrew project. Requires PS2DEV toolchain + PS2SDK + gsKit.
 *
 * Controls:
 *   D-pad Left/Right : Move
 *   CROSS            : Quick attack
 *   SQUARE           : Heavy attack
 *   CIRCLE           : Energy attack (uses energy)
 *   START            : Reset match
 *
 * This is a 2D combat prototype using PS2 Graphics Synthesizer primitives.
 * It is NOT yet the promised full 3D game or a compiled ELF.
 */
#include <tamtypes.h>
#include <kernel.h>
#include <libpad.h>
#include <gsKit.h>
#include <dmaKit.h>
#include <math.h>

#define SCREEN_W 640.0f
#define SCREEN_H 448.0f
#define FLOOR_Y 365.0f
#define PLAYER_W 42.0f
#define PLAYER_H 92.0f

static GSGLOBAL *gsGlobal;
static char padBuf[256] __attribute__((aligned(64)));
static struct padButtonStatus pad;

typedef struct {
    float x, y;
    int hp, energy;
    int facing;
    int attackTimer;
    int hitFlash;
    int wins;
} Fighter;

static Fighter hero = {145.0f, FLOOR_Y, 100, 100, 1, 0, 0, 0};
static Fighter rival = {485.0f, FLOOR_Y, 100, 65, -1, 0, 0, 0};
static int frameNo = 0;
static int prevBtns = 0;

static u64 rgba(int r, int g, int b, int a) {
    return GS_SETREG_RGBAQ(r, g, b, a, 0);
}

static void rect(float x1, float y1, float x2, float y2, u64 color) {
    gsKit_prim_sprite(gsGlobal, x1, y1, x2, y2, 1, color);
}

static int pressed(unsigned short mask) {
    int down = !(pad.btns & mask);
    int wasDown = !(prevBtns & mask);
    return down && !wasDown;
}

static void reset_match(void) {
    hero.x = 145.0f; hero.hp = 100; hero.energy = 100;
    hero.facing = 1; hero.attackTimer = 0; hero.hitFlash = 0;
    rival.x = 485.0f; rival.hp = 100; rival.energy = 65;
    rival.facing = -1; rival.attackTimer = 0; rival.hitFlash = 0;
}

static void draw_fighter(Fighter *f, int isHero) {
    u64 body = isHero ? rgba(28, 75, 145, 0x80) : rgba(145, 42, 52, 0x80);
    u64 dark = rgba(18, 20, 32, 0x80);
    u64 skin = rgba(220, 170, 130, 0x80);
    float x = f->x;
    float y = f->y;

    if (f->hitFlash > 0) body = rgba(245, 235, 210, 0x80);

    /* Shadow, legs, torso, head and hair: deliberately low-poly/blockout art. */
    rect(x-23, y-5, x+23, y+2, rgba(20, 22, 30, 0x50));
    rect(x-17, y-38, x-3, y-4, dark);
    rect(x+3, y-38, x+17, y-4, dark);
    rect(x-21, y-78, x+21, y-35, body);
    rect(x-14, y-105, x+14, y-77, skin);
    rect(x-16, y-109, x+15, y-101, dark);
    rect(x-21, y-75, x-12, y-47, body);
    rect(x+12, y-75, x+21, y-47, body);

    /* Facing marker / attack arm. */
    if (f->attackTimer > 0) {
        rect(x + (f->facing > 0 ? 16 : -50), y-72,
             x + (f->facing > 0 ? 52 : -16), y-58,
             rgba(80, 190, 245, 0x80));
    } else {
        rect(x + (f->facing > 0 ? 15 : -23), y-69,
             x + (f->facing > 0 ? 24 : -15), y-48, skin);
    }

    /* Energy aura when energy is high. */
    if (isHero && f->energy >= 70) {
        rect(x-27, y-113, x-23, y-30, rgba(35, 115, 245, 0x40));
        rect(x+23, y-113, x+27, y-30, rgba(35, 115, 245, 0x40));
    }
}

static void draw_bar(float x, float y, int value, u64 fill) {
    rect(x, y, x+204, y+15, rgba(25, 25, 35, 0x80));
    if (value < 0) value = 0;
    if (value > 100) value = 100;
    rect(x+3, y+3, x+3+(198.0f*value/100.0f), y+12, fill);
}

static void draw_scene(void) {
    u64 white = rgba(235, 240, 255, 0x80);
    gsKit_clear(gsGlobal, rgba(12, 18, 38, 0x80));

    /* Distant sky bands and arena floor. */
    rect(0, 0, SCREEN_W, 210, rgba(23, 34, 68, 0x80));
    rect(0, 210, SCREEN_W, 330, rgba(37, 48, 75, 0x80));
    rect(0, 330, SCREEN_W, SCREEN_H, rgba(47, 42, 55, 0x80));
    rect(0, FLOOR_Y, SCREEN_W, FLOOR_Y+5, rgba(170, 145, 115, 0x80));

    /* Arena pillars. */
    rect(28, 150, 65, 365, rgba(55, 65, 91, 0x80));
    rect(575, 150, 612, 365, rgba(55, 65, 91, 0x80));
    rect(20, 140, 73, 153, rgba(100, 120, 155, 0x80));
    rect(567, 140, 620, 153, rgba(100, 120, 155, 0x80));

    /* Health and energy bars. */
    draw_bar(28, 24, hero.hp, rgba(45, 205, 115, 0x80));
    draw_bar(408, 24, rival.hp, rgba(225, 65, 70, 0x80));
    draw_bar(28, 44, hero.energy, rgba(55, 155, 245, 0x80));
    draw_bar(408, 44, rival.energy, rgba(55, 155, 245, 0x80));

    draw_fighter(&hero, 1);
    draw_fighter(&rival, 0);

    /* Round result strip. */
    if (hero.hp <= 0 || rival.hp <= 0) {
        rect(165, 175, 475, 245, rgba(5, 8, 18, 0x80));
        if (rival.hp <= 0)
            rect(205, 202, 435, 216, white); /* YOU WIN indicator */
        else
            rect(205, 202, 435, 216, rgba(220, 75, 75, 0x80)); /* YOU LOSE */
    }
}

static void attack(Fighter *attacker, Fighter *target, int damage, int range, int energyCost) {
    float distance = fabsf(attacker->x - target->x);
    if (attacker->attackTimer > 0 || attacker->hp <= 0 || target->hp <= 0) return;
    if (energyCost > 0 && attacker->energy < energyCost) return;

    if (energyCost > 0) attacker->energy -= energyCost;
    attacker->attackTimer = energyCost ? 24 : 15;

    if (distance <= (float)range) {
        target->hp -= damage;
        if (target->hp < 0) target->hp = 0;
        target->hitFlash = 7;
        target->x += (attacker->facing > 0 ? 17.0f : -17.0f);
        if (target->x < 55) target->x = 55;
        if (target->x > 585) target->x = 585;
    }
}

static void update_game(void) {
    int connected = padGetState(0, 0);
    if (connected == PAD_STATE_STABLE && padRead(0, 0, &pad)) {
        int now = pad.btns;

        if (hero.hp > 0 && rival.hp > 0) {
            if (!(now & PAD_LEFT)) hero.x -= 3.2f;
            if (!(now & PAD_RIGHT)) hero.x += 3.2f;
            if (hero.x < 55) hero.x = 55;
            if (hero.x > 585) hero.x = 585;

            hero.facing = (rival.x >= hero.x) ? 1 : -1;
            rival.facing = (hero.x >= rival.x) ? 1 : -1;

            if (pressed(PAD_CROSS)) attack(&hero, &rival, 8, 78, 0);
            if (pressed(PAD_SQUARE)) attack(&hero, &rival, 15, 92, 0);
            if (pressed(PAD_CIRCLE)) attack(&hero, &rival, 25, 270, 35);

            if (rival.hp > 0) {
                float d = fabsf(hero.x - rival.x);
                if (d > 78.0f) rival.x += (hero.x > rival.x ? 1.25f : -1.25f);
                else if ((frameNo % 75) == 0) attack(&rival, &hero, 7, 82, 0);
                if (rival.energy < 100 && (frameNo % 12) == 0) rival.energy++;
            }
            if (hero.energy < 100 && (frameNo % 9) == 0) hero.energy++;
        }

        if (pressed(PAD_START)) reset_match();
        prevBtns = now;
    }

    if (hero.attackTimer > 0) hero.attackTimer--;
    if (rival.attackTimer > 0) rival.attackTimer--;
    if (hero.hitFlash > 0) hero.hitFlash--;
    if (rival.hitFlash > 0) rival.hitFlash--;
    frameNo++;
}

int main(int argc, char *argv[]) {
    gsGlobal = gsKit_init_global();
    gsGlobal->PSM = GS_PSM_CT16;
    gsGlobal->PSMZ = GS_PSMZ_16;
    gsGlobal->ZBuffering = GS_SETTING_OFF;

    dmaKit_init(D_CTRL_RELE_OFF, D_CTRL_MFD_OFF, D_CTRL_STS_UNSPEC,
                D_CTRL_STD_OFF, D_CTRL_RCYC_8, 1 << DMA_CHANNEL_GIF);
    dmaKit_chan_init(DMA_CHANNEL_GIF);

    gsKit_init_screen(gsGlobal);
    gsKit_mode_switch(gsGlobal, GS_ONESHOT);

    padInit(0);
    padPortOpen(0, 0, padBuf);
    reset_match();

    while (1) {
        update_game();
        draw_scene();
        gsKit_queue_exec(gsGlobal);
        gsKit_sync_flip(gsGlobal);
    }
    return 0;
}
