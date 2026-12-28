#include <stdio.h>
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspgum.h>
#include <pspctrl.h>
#include <pspaudio.h>
#include <math.h>
#include <string.h>

PSP_MODULE_INFO("Anime Legends Rebirth", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCREEN_WIDTH 480
#define SCREEN_HEIGHT 272
#define BUFFER_WIDTH 512

static unsigned int __attribute__((aligned(16))) displayList[262144];

typedef struct { unsigned int color; float x, y, z; } Vertex;

static const float cube[36][3] = {
    {-0.5f,-0.5f, 0.5f},{0.5f,-0.5f, 0.5f},{0.5f,0.5f,0.5f},
    {-0.5f,-0.5f, 0.5f},{0.5f,0.5f,0.5f},{-0.5f,0.5f,0.5f},
    {0.5f,-0.5f,-0.5f},{-0.5f,-0.5f,-0.5f},{-0.5f,0.5f,-0.5f},
    {0.5f,-0.5f,-0.5f},{-0.5f,0.5f,-0.5f},{0.5f,0.5f,-0.5f},
    {-0.5f,-0.5f,-0.5f},{-0.5f,-0.5f,0.5f},{-0.5f,0.5f,0.5f},
    {-0.5f,-0.5f,-0.5f},{-0.5f,0.5f,0.5f},{-0.5f,0.5f,-0.5f},
    {0.5f,-0.5f,0.5f},{0.5f,-0.5f,-0.5f},{0.5f,0.5f,-0.5f},
    {0.5f,-0.5f,0.5f},{0.5f,0.5f,-0.5f},{0.5f,0.5f,0.5f},
    {-0.5f,0.5f,0.5f},{0.5f,0.5f,0.5f},{0.5f,0.5f,-0.5f},
    {-0.5f,0.5f,0.5f},{0.5f,0.5f,-0.5f},{-0.5f,0.5f,-0.5f},
    {-0.5f,-0.5f,-0.5f},{0.5f,-0.5f,-0.5f},{0.5f,-0.5f,0.5f},
    {-0.5f,-0.5f,-0.5f},{0.5f,-0.5f,0.5f},{-0.5f,-0.5f,0.5f}
};

static float camShake = 0.0f;
static float animPhase = 0.0f;
static int language = 0;

/* ---------- Tiny 5x7 bitmap font ---------- */
static const unsigned char font5x7[96][5] = {
    /* 32 space */ {0,0,0,0,0},
    /* ! */ {0,0,0x5F,0,0},
    /* " */ {0,7,0,7,0},
    /* # */ {0x14,0x7F,0x14,0x7F,0x14},
    /* $ */ {0x24,0x2A,0x7F,0x2A,0x12},
    /* % */ {0x23,0x13,0x08,0x64,0x62},
    /* & */ {0x36,0x49,0x55,0x22,0x50},
    /* ' */ {0,5,3,0,0},
    /* ( */ {0,0x1C,0x22,0x41,0,0},
    /* ) */ {0,0x41,0x22,0x1C,0},
    /* * */ {0x14,0x08,0x3E,0x08,0x14},
    /* + */ {0x08,0x08,0x3E,0x08,0x08},
    /* , */ {0,0x50,0x30,0,0},
    /* - */ {0x08,0x08,0x08,0x08,0x08},
    /* . */ {0,0x60,0x60,0,0},
    /* / */ {0x20,0x10,0x08,0x04,0x02},
    /* 0 */ {0x3E,0x51,0x49,0x45,0x3E},
    /* 1 */ {0,0x42,0x7F,0x40,0},
    /* 2 */ {0x42,0x61,0x51,0x49,0x46},
    /* 3 */ {0x21,0x41,0x45,0x4B,0x31},
    /* 4 */ {0x18,0x14,0x12,0x7F,0x10},
    /* 5 */ {0x27,0x45,0x45,0x45,0x39},
    /* 6 */ {0x3C,0x4A,0x49,0x49,0x30},
    /* 7 */ {0x01,0x71,0x09,0x05,0x03},
    /* 8 */ {0x36,0x49,0x49,0x49,0x36},
    /* 9 */ {0x06,0x49,0x49,0x29,0x1E},
    /* : */ {0,0x36,0x36,0,0},
    /* ; */ {0,0x56,0x36,0,0},
    /* < */ {0x08,0x14,0x22,0x41,0},
    /* = */ {0x14,0x14,0x14,0x14,0x14},
    /* > */ {0,0x41,0x22,0x14,0x08},
    /* ? */ {0x02,0x01,0x51,0x09,0x06},
    /* @ */ {0x32,0x49,0x79,0x41,0x3E},
    /* A */ {0x7E,0x11,0x11,0x11,0x7E},
    /* B */ {0x7F,0x49,0x49,0x49,0x36},
    /* C */ {0x3E,0x41,0x41,0x41,0x22},
    /* D */ {0x7F,0x41,0x41,0x22,0x1C},
    /* E */ {0x7F,0x49,0x49,0x49,0x41},
    /* F */ {0x7F,0x09,0x09,0x09,0x01},
    /* G */ {0x3E,0x41,0x49,0x49,0x7A},
    /* H */ {0x7F,0x08,0x08,0x08,0x7F},
    /* I */ {0,0x41,0x7F,0x41,0},
    /* J */ {0x20,0x40,0x41,0x3F,0x01},
    /* K */ {0x7F,0x08,0x14,0x22,0x41},
    /* L */ {0x7F,0x40,0x40,0x40,0x40},
    /* M */ {0x7F,0x02,0x0C,0x02,0x7F},
    /* N */ {0x7F,0x04,0x08,0x10,0x7F},
    /* O */ {0x3E,0x41,0x41,0x41,0x3E},
    /* P */ {0x7F,0x09,0x09,0x09,0x06},
    /* Q */ {0x3E,0x41,0x51,0x21,0x5E},
    /* R */ {0x7F,0x09,0x19,0x29,0x46},
    /* S */ {0x46,0x49,0x49,0x49,0x31},
    /* T */ {0x01,0x01,0x7F,0x01,0x01},
    /* U */ {0x3F,0x40,0x40,0x40,0x3F},
    /* V */ {0x1F,0x20,0x40,0x20,0x1F},
    /* W */ {0x3F,0x40,0x38,0x40,0x3F},
    /* X */ {0x63,0x14,0x08,0x14,0x63},
    /* Y */ {0x07,0x08,0x70,0x08,0x07},
    /* Z */ {0x61,0x51,0x49,0x45,0x43}
};

static void drawText(const char *str, float x, float y, unsigned int color) {
    int c, i, j;
    float cx = x;
    for (int n = 0; str[n]; n++) {
        c = (unsigned char)str[n];
        if (c >= 'a' && c <= 'z') c -= 32;
        if (c < 32 || c > 90) { cx += 8; continue; }
        const unsigned char *g = font5x7[c - 32];
        for (i = 0; i < 5; i++) {
            unsigned char col = g[i];
            for (j = 0; j < 7; j++) {
                if (col & (1 << j)) {
                    Vertex *v = (Vertex *)sceGuGetMemory(sizeof(Vertex) * 6);
                    if (v) {
                        float px = cx + i * 2.0f, py = y + j * 2.0f;
                        v[0] = (Vertex){color, px, py, 0};
                        v[1] = (Vertex){color, px+2, py, 0};
                        v[2] = (Vertex){color, px+2, py+2, 0};
                        v[3] = (Vertex){color, px, py, 0};
                        v[4] = (Vertex){color, px+2, py+2, 0};
                        v[5] = (Vertex){color, px, py+2, 0};
                        sceGumDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 6, 0, v);
                    }
                }
            }
        }
        cx += 8;
    }
}

static void drawBox(float x, float y, float z, float sx, float sy, float sz, unsigned int color) {
    Vertex *v = (Vertex *)sceGuGetMemory(sizeof(Vertex) * 36);
    int i;
    ScePspFVector3 pos = {x, y, z}, scale = {sx, sy, sz};
    if (!v) return;
    for (i = 0; i < 36; i++) {
        v[i].color = color;
        v[i].x = cube[i][0]; v[i].y = cube[i][1]; v[i].z = cube[i][2];
    }
    sceGumPushMatrix(); sceGumTranslate(&pos); sceGumScale(&scale);
    sceGumDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D, 36, 0, v);
    sceGumPopMatrix();
}

static void drawFighter(float x, float z, float facing, int player,
                        int attacking, int blocking, int hurt, int walk, float jumpY) {
    unsigned int jacket = player ? 0xFF1E46B4 : 0xFFC84B20;
    unsigned int pants  = 0xFF1B1B24;
    unsigned int hair   = player ? 0xFF17171F : 0xFF3A2C28;
    unsigned int skin   = hurt ? 0xFFFF9A9A : 0xFFE8BC9E;
    unsigned int accent = player ? 0xFF4C8DFF : 0xFFFFB347;
    unsigned int belt   = 0xFF666677;
    unsigned int shoe   = 0xFF0E0E14;

    float bob = sinf(animPhase * 2.0f + (player ? 0.0f : 1.5f)) * 0.02f;
    float swing = walk ? sinf(animPhase * 8.0f) * 0.35f : 0.0f;
    float reach = attacking ? 1.05f : (blocking ? 0.12f : 0.45f);
    float armX  = attacking ? 0.30f : 0.42f;
    float armY  = attacking ? 1.05f : 0.88f;
    float lean  = attacking ? 0.08f : 0.0f;

    ScePspFVector3 pos = {x, jumpY, z};
    ScePspFVector3 rot = {0.0f, facing, 0.0f};
    sceGumPushMatrix(); sceGumTranslate(&pos); sceGumRotateXYZ(&rot);

    /* Shadow */
    {
        Vertex *sv = (Vertex *)sceGuGetMemory(sizeof(Vertex) * 6);
        if (sv) {
            float s = 0.85f;
            sv[0] = (Vertex){0x88000000, -s, 0.01f, -s};
            sv[1] = (Vertex){0x88000000,  s, 0.01f, -s};
            sv[2] = (Vertex){0x88000000,  s, 0.01f,  s};
            sv[3] = (Vertex){0x88000000, -s, 0.01f, -s};
            sv[4] = (Vertex){0x88000000,  s, 0.01f,  s};
            sv[5] = (Vertex){0x88000000, -s, 0.01f,  s};
            sceGuDisable(GU_DEPTH_TEST);
            sceGumDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D, 6, 0, sv);
            sceGuEnable(GU_DEPTH_TEST);
        }
    }

    drawBox(-0.20f, 0.30f + bob, swing * 0.12f, 0.18f, 0.58f, 0.22f, pants);
    drawBox( 0.20f, 0.30f + bob, -swing * 0.12f, 0.18f, 0.58f, 0.22f, pants);
    drawBox(-0.20f, 0.06f, 0.06f + swing * 0.12f, 0.24f, 0.12f, 0.36f, shoe);
    drawBox( 0.20f, 0.06f, 0.06f - swing * 0.12f, 0.24f, 0.12f, 0.36f, shoe);

    drawBox(0.0f, 0.96f + bob, 0.0f, 0.66f, 0.86f, 0.36f, pants);
    drawBox(0.0f, 1.02f + bob + lean, 0.0f, 0.60f, 0.68f, 0.42f, jacket);
    drawBox(0.0f, 1.02f + bob + lean, -0.23f, 0.42f, 0.60f, 0.03f, accent);
    drawBox(0.0f, 1.02f + bob + lean,  0.23f, 0.42f, 0.60f, 0.03f, accent);

    drawBox(-0.40f, 1.28f + bob, 0.0f, 0.24f, 0.24f, 0.32f, jacket);
    drawBox( 0.40f, 1.28f + bob, 0.0f, 0.24f, 0.24f, 0.32f, jacket);

    drawBox(-armX, armY + bob, swing * 0.10f, 0.18f, 0.56f, 0.24f, jacket);
    drawBox( armX, armY + bob, reach * 0.5f - swing * 0.10f, 0.18f, 0.56f, 0.24f, jacket);
    drawBox(-armX, 0.58f + bob, 0.02f + swing * 0.10f, 0.20f, 0.18f, 0.26f, skin);
    drawBox( armX, 0.58f + bob, reach * 0.5f - swing * 0.10f + 0.02f, 0.20f, 0.18f, 0.26f, skin);

    drawBox(0.0f, 0.54f + bob, 0.0f, 0.68f, 0.10f, 0.40f, belt);
    drawBox(0.0f, 0.54f + bob, 0.22f, 0.12f, 0.12f, 0.04f, accent);

    /* Head + Hair (kept simple to prevent overlap artifacts) */
    drawBox(0.0f, 1.66f + bob, 0.0f, 0.46f, 0.46f, 0.42f, skin);
    drawBox(0.0f, 1.92f + bob, 0.0f, 0.54f, 0.20f, 0.46f, hair);
    drawBox(-0.23f, 1.80f + bob, 0.0f, 0.12f, 0.26f, 0.38f, hair);
    drawBox( 0.23f, 1.80f + bob, 0.0f, 0.12f, 0.26f, 0.38f, hair);

    /* Face */
    drawBox(-0.10f, 1.68f + bob, 0.22f, 0.08f, 0.04f, 0.025f, 0xFF181820);
    drawBox( 0.10f, 1.68f + bob, 0.22f, 0.08f, 0.04f, 0.025f, 0xFF181820);
    drawBox( 0.00f, 1.57f + bob, 0.22f, 0.10f, 0.025f, 0.025f, 0xFF6B3F3F);

    sceGumPopMatrix();
}

/* Clean, non-overlapping outdoor stage (no Z-fighting) */
static void drawArena(void) {
    int i;
    /* Sky glow horizon */
    drawBox(0.0f, -0.60f, 0.0f, 200.0f, 0.50f, 200.0f, 0xFF3A7D3A); /* deep green ground */
    drawBox(0.0f, -0.05f, 0.0f, 34.0f, 0.08f, 34.0f, 0xFF64B064);   /* arena mat */
    /* White lines */
    for (i = -2; i <= 2; i++) {
        drawBox((float)i * 10.0f, 0.00f, -17.5f, 9.0f, 0.02f, 0.5f, 0xFFE8E8E8);
        drawBox((float)i * 10.0f, 0.00f,  17.5f, 9.0f, 0.02f, 0.5f, 0xFFE8E8E8);
        drawBox(-17.5f, 0.00f, (float)i * 10.0f, 0.5f, 0.02f, 9.0f, 0xFFE8E8E8);
        drawBox( 17.5f, 0.00f, (float)i * 10.0f, 0.5f, 0.02f, 9.0f, 0xFFE8E8E8);
    }
    /* Pillars */
    for (i = -1; i <= 1; i += 2) {
        drawBox((float)i * 16.5f, 2.0f, -17.0f, 0.8f, 4.0f, 0.8f, 0xFFDADAE8);
        drawBox((float)i * 16.5f, 2.0f,  17.0f, 0.8f, 4.0f, 0.8f, 0xFFDADAE8);
        drawBox((float)i * 9.5f,  2.0f, -17.0f, 0.8f, 4.0f, 0.8f, 0xFFDADAE8);
    }
    /* Back wall pillars + mountains (far) */
    drawBox(-24.0f, 3.0f, -40.0f, 20.0f, 11.0f, 8.0f, 0xFF4C668A);
    drawBox( 24.0f, 3.0f, -40.0f, 20.0f, 11.0f, 8.0f, 0xFF4C668A);
    drawBox(  0.0f, 2.0f, -45.0f, 26.0f, 8.0f, 8.0f, 0xFF415A7A);
}

/* ---------- Sound ---------- */
static int soundCh[3] = {-1,-1,-1};
static short pcmBuf[3][2048] __attribute__((aligned(64)));
static void initSound(void) {
    soundCh[0] = sceAudioChReserve(-1, 256, PSP_AUDIO_FORMAT_STEREO);
    soundCh[1] = sceAudioChReserve(-1, 256, PSP_AUDIO_FORMAT_STEREO);
    soundCh[2] = sceAudioChReserve(-1, 512, PSP_AUDIO_FORMAT_STEREO);
    for (int i = 0; i < 3; i++) memset(pcmBuf[i], 0, sizeof(pcmBuf[i]));
}
static void playSound(int ch, float freq, int len) {
    for (int i = 0; i < len; i++) {
        float t = (float)i / 44100.0f;
        float env = expf(-t * 40.0f);
        short v = (short)(sinf(2.0f * 3.14159f * freq * t) * env * 12000.0f);
        pcmBuf[ch][i*2] = v; pcmBuf[ch][i*2+1] = v;
    }
    if (soundCh[ch] >= 0)
        sceAudioOutputPannedBlocking(soundCh[ch], PSP_AUDIO_VOLUME_MAX, PSP_AUDIO_VOLUME_MAX, pcmBuf[ch]);
}

/* ---------- HUD ---------- */
static void drawHud(int hp1, int hp2, int round, int wins1, int wins2, int timeLeft) {
    Vertex *v;
    sceGuDisable(GU_DEPTH_TEST);
    sceGumMatrixMode(GU_PROJECTION); sceGumLoadIdentity();
    sceGumOrtho(0, SCREEN_WIDTH, 0, SCREEN_HEIGHT, -1, 1);
    sceGumMatrixMode(GU_VIEW); sceGumLoadIdentity();
    sceGumMatrixMode(GU_MODEL); sceGumLoadIdentity();

    /* Health bars */
    v = (Vertex *)sceGuGetMemory(sizeof(Vertex) * 12);
    if (v) {
        v[0] = (Vertex){0xFF333333, 10, 248, 0}; v[1] = (Vertex){0xFF333333, 210, 248, 0}; v[2] = (Vertex){0xFF333333, 210, 262, 0};
        v[3] = (Vertex){0xFF333333, 10, 248, 0}; v[4] = (Vertex){0xFF333333, 210, 262, 0}; v[5] = (Vertex){0xFF333333, 10, 262, 0};
        float w1 = 200.0f * hp1 / 100.0f;
        v[6] = (Vertex){0xFF2050FF, 10, 248, 0}; v[7] = (Vertex){0xFF2050FF, 10+w1, 248, 0}; v[8] = (Vertex){0xFF2050FF, 10+w1, 262, 0};
        v[9] = (Vertex){0xFF2050FF, 10, 248, 0}; v[10] = (Vertex){0xFF2050FF, 10+w1, 262, 0}; v[11] = (Vertex){0xFF2050FF, 10, 262, 0};
        sceGumDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 12, 0, v);
    }
    v = (Vertex *)sceGuGetMemory(sizeof(Vertex) * 12);
    if (v) {
        v[0] = (Vertex){0xFF333333, 270, 248, 0}; v[1] = (Vertex){0xFF333333, 470, 248, 0}; v[2] = (Vertex){0xFF333333, 470, 262, 0};
        v[3] = (Vertex){0xFF333333, 270, 248, 0}; v[4] = (Vertex){0xFF333333, 470, 262, 0}; v[5] = (Vertex){0xFF333333, 270, 262, 0};
        float w2 = 200.0f * hp2 / 100.0f;
        v[6] = (Vertex){0xFFFF4030, 270, 248, 0}; v[7] = (Vertex){0xFFFF4030, 270+w2, 248, 0}; v[8] = (Vertex){0xFFFF4030, 270+w2, 262, 0};
        v[9] = (Vertex){0xFFFF4030, 270, 248, 0}; v[10] = (Vertex){0xFFFF4030, 270+w2, 262, 0}; v[11] = (Vertex){0xFFFF4030, 270, 262, 0};
        sceGumDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 12, 0, v);
    }
    /* Timer bar */
    v = (Vertex *)sceGuGetMemory(sizeof(Vertex) * 6);
    if (v) {
        float w = 120.0f * timeLeft / 60.0f;
        v[0] = (Vertex){0xFFFFFF00, 180, 10, 0}; v[1] = (Vertex){0xFFFFFF00, 180+w, 10, 0}; v[2] = (Vertex){0xFFFFFF00, 180+w, 18, 0};
        v[3] = (Vertex){0xFFFFFF00, 180, 10, 0}; v[4] = (Vertex){0xFFFFFF00, 180+w, 18, 0}; v[5] = (Vertex){0xFFFFFF00, 180, 18, 0};
        sceGumDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 6, 0, v);
    }
    /* Pips for wins */
    for (int i = 0; i < wins1; i++) {
        v = (Vertex *)sceGuGetMemory(sizeof(Vertex) * 6);
        if (v) {
            float x = 15.0f + i * 14.0f;
            v[0] = (Vertex){0xFF00D0FF, x, 230, 0}; v[1] = (Vertex){0xFF00D0FF, x+10, 230, 0}; v[2] = (Vertex){0xFF00D0FF, x+10, 240, 0};
            v[3] = (Vertex){0xFF00D0FF, x, 230, 0}; v[4] = (Vertex){0xFF00D0FF, x+10, 240, 0}; v[5] = (Vertex){0xFF00D0FF, x, 240, 0};
            sceGumDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 6, 0, v);
        }
    }
    for (int i = 0; i < wins2; i++) {
        v = (Vertex *)sceGuGetMemory(sizeof(Vertex) * 6);
        if (v) {
            float x = 445.0f - i * 14.0f;
            v[0] = (Vertex){0xFFFF6040, x, 230, 0}; v[1] = (Vertex){0xFFFF6040, x+10, 230, 0}; v[2] = (Vertex){0xFFFF6040, x+10, 240, 0};
            v[3] = (Vertex){0xFFFF6040, x, 230, 0}; v[4] = (Vertex){0xFFFF6040, x+10, 240, 0}; v[5] = (Vertex){0xFFFF6040, x, 240, 0};
            sceGumDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 6, 0, v);
        }
    }

    /* Text */
    char buf[32];
    sprintf(buf, "ROUND %d", round);
    drawText(buf, 200, 236, 0xFFFFFFFF);
    sprintf(buf, "%02d", timeLeft);
    drawText(buf, 228, 20, 0xFFFFFF00);
    drawText("P1", 12, 230, 0xFF40A0FF);
    drawText("P2", 444, 230, 0xFFFF6040);

    sceGuEnable(GU_DEPTH_TEST);
}

static void drawOverlay(unsigned int col) {
    Vertex *v;
    sceGuDisable(GU_DEPTH_TEST);
    sceGumMatrixMode(GU_PROJECTION); sceGumLoadIdentity();
    sceGumOrtho(0, SCREEN_WIDTH, 0, SCREEN_HEIGHT, -1, 1);
    sceGumMatrixMode(GU_VIEW); sceGumLoadIdentity();
    sceGumMatrixMode(GU_MODEL); sceGumLoadIdentity();
    v = (Vertex *)sceGuGetMemory(sizeof(Vertex) * 6);
    if (v) {
        v[0] = (Vertex){col, 0, 0, 0}; v[1] = (Vertex){col, SCREEN_WIDTH, 0, 0}; v[2] = (Vertex){col, SCREEN_WIDTH, SCREEN_HEIGHT, 0};
        v[3] = (Vertex){col, 0, 0, 0}; v[4] = (Vertex){col, SCREEN_WIDTH, SCREEN_HEIGHT, 0}; v[5] = (Vertex){col, 0, SCREEN_HEIGHT, 0};
        sceGumDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 6, 0, v);
    }
    sceGuEnable(GU_DEPTH_TEST);
}

static void drawMenu(int selected, int roundsToWin) {
    Vertex *v;
    sceGuDisable(GU_DEPTH_TEST);
    sceGumMatrixMode(GU_PROJECTION); sceGumLoadIdentity();
    sceGumOrtho(0, SCREEN_WIDTH, 0, SCREEN_HEIGHT, -1, 1);
    sceGumMatrixMode(GU_VIEW); sceGumLoadIdentity();
    sceGumMatrixMode(GU_MODEL); sceGumLoadIdentity();
    for (int i = 0; i < 4; i++) {
        v = (Vertex *)sceGuGetMemory(sizeof(Vertex) * 6);
        if (v) {
            unsigned int col = (i == selected) ? 0xFF2050FF : 0xFF404050;
            float y0 = 200.0f - i * 36.0f, y1 = y0 + 26.0f;
            v[0] = (Vertex){col, 140, y0, 0}; v[1] = (Vertex){col, 340, y0, 0}; v[2] = (Vertex){col, 340, y1, 0};
            v[3] = (Vertex){col, 140, y0, 0}; v[4] = (Vertex){col, 340, y1, 0}; v[5] = (Vertex){col, 140, y1, 0};
            sceGumDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 6, 0, v);
        }
    }
    drawText("ANIME LEGENDS REBIRTH", 140, 240, 0xFFFFFFFF);
    drawText("START FIGHT", 160, 208, 0xFFFFFFFF);
    drawText("LANGUAGE", 160, 172, 0xFFFFFFFF);
    char buf[24];
    sprintf(buf, "ROUNDS BEST %d", roundsToWin * 2 + 1);
    drawText(buf, 160, 136, 0xFFFFFFFF);
    drawText("EXIT", 160, 100, 0xFFFFFFFF);
    drawText("ARROWS=MOVE  X=SELECT", 130, 30, 0xFFCCCCCC);
    sceGuEnable(GU_DEPTH_TEST);
}

/* Player-to-player physical separation */
static void resolveCollision(float *px, float *pz, float *ex, float *ez, float minDist) {
    float dx = *ex - *px, dz = *ez - *pz;
    float d = sqrtf(dx*dx + dz*dz);
    if (d < minDist && d > 0.0001f) {
        float overlap = (minDist - d) * 0.5f;
        float nx = dx / d, nz = dz / d;
        *px -= nx * overlap;
        *pz -= nz * overlap;
        *ex += nx * overlap;
        *ez += nz * overlap;
    }
}

int main(void) {
    SceCtrlData pad, lastPad;
    int state = 0, menuSel = 0;
    float playerX = -3.0f, playerZ = 3.0f, playerJumpY = 0.0f, playerVelY = 0.0f;
    float enemyX = 3.0f, enemyZ = -3.0f;
    float playerFacing = 3.14159f, enemyFacing = 0.0f;
    int playerHp = 100, enemyHp = 100;
    int attacking = 0, enemyAttacking = 0, blocking = 0;
    int attackCooldown = 0, enemyCooldown = 0, hitstop = 0;
    int hurtTimer = 0, enemyHurtTimer = 0;
    float camX = 0.0f, camZ = 10.5f;
    int playerWalk = 0, enemyWalk = 0;

    int wins1 = 0, wins2 = 0;
    int roundsToWin = 2;
    int roundTime = 60;
    int timeCounter = 0;
    int roundOver = 0, roundOverTimer = 0, roundWinner = 0;
    int matchOver = 0;
    int roundNum = 1;

    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    sceGuInit();
    sceGuStart(GU_DIRECT, displayList);
    sceGuDrawBuffer(GU_PSM_8888, (void *)0, BUFFER_WIDTH);
    sceGuDispBuffer(SCREEN_WIDTH, SCREEN_HEIGHT, (void *)0x88000, BUFFER_WIDTH);
    sceGuDepthBuffer((void *)0x110000, BUFFER_WIDTH);
    sceGuOffset(2048 - SCREEN_WIDTH/2, 2048 - SCREEN_HEIGHT/2);
    sceGuViewport(2048, 2048, SCREEN_WIDTH, SCREEN_HEIGHT);
    sceGuDepthRange(65535, 0);
    sceGuScissor(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuEnable(GU_DEPTH_TEST);
    sceGuDepthFunc(GU_GEQUAL);
    sceGuDisable(GU_CULL_FACE);
    sceGuDisable(GU_TEXTURE_2D);
    sceGuClearColor(0xFF6FB8F0);
    sceGuClearDepth(0);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);
    sceGuFinish(); sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);

    initSound();
    lastPad = pad;

    while (1) {
        sceCtrlReadBufferPositive(&pad, 1);
        animPhase += 0.08f;

        if (state == 0) {
            if ((pad.Buttons & PSP_CTRL_UP) && !(lastPad.Buttons & PSP_CTRL_UP)) menuSel = (menuSel + 3) % 4;
            if ((pad.Buttons & PSP_CTRL_DOWN) && !(lastPad.Buttons & PSP_CTRL_DOWN)) menuSel = (menuSel + 1) % 4;
            if ((pad.Buttons & PSP_CTRL_CROSS) && !(lastPad.Buttons & PSP_CTRL_CROSS)) {
                if (menuSel == 0) {
                    state = 1;
                    playerX=-3.0f; playerZ=3.0f; enemyX=3.0f; enemyZ=-3.0f;
                    playerHp=100; enemyHp=100;
                    wins1=0; wins2=0; roundNum=1; matchOver=0; roundOver=0;
                    timeCounter = roundTime * 60;
                } else if (menuSel == 1) {
                    language = 1 - language;
                } else if (menuSel == 2) {
                    roundsToWin = (roundsToWin == 1) ? 2 : (roundsToWin == 2 ? 3 : 1);
                } else if (menuSel == 3) break;
            }
        } else if (state == 1) {
            if (roundOver) {
                roundOverTimer--;
                if (roundOverTimer <= 0) {
                    if (matchOver) {
                        state = 0;
                    } else {
                        playerX=-3.0f; playerZ=3.0f; enemyX=3.0f; enemyZ=-3.0f;
                        playerHp=100; enemyHp=100;
                        roundOver = 0;
                        roundNum++;
                        timeCounter = roundTime * 60;
                    }
                }
            } else {
                float dx = enemyX - playerX, dz = enemyZ - playerZ;
                float dist = sqrtf(dx*dx + dz*dz);
                if (dist > 0.001f) { playerFacing = atan2f(dx, dz) + 3.14159f; enemyFacing = atan2f(-dx, -dz) + 3.14159f; }

                if (hitstop > 0) { hitstop--; }
                else {
                    blocking = (pad.Buttons & PSP_CTRL_SQUARE) ? 1 : 0;

                    float mvx = ((float)pad.Lx - 128.0f) / 128.0f;
                    float mvz = -((float)pad.Ly - 128.0f) / 128.0f;
                    playerWalk = 0;
                    if (!attacking) {
                        float sideX = -dz / dist, sideZ = dx / dist;
                        playerX += (mvx * sideX + mvz * (dx/dist)) * 0.075f;
                        playerZ += (mvx * sideZ + mvz * (dz/dist)) * 0.075f;
                        if (fabsf(mvx) > 0.1f || fabsf(mvz) > 0.1f) playerWalk = 1;
                    }
                    if ((pad.Buttons & PSP_CTRL_RTRIGGER) && !(lastPad.Buttons & PSP_CTRL_RTRIGGER) && playerJumpY == 0.0f) {
                        playerVelY = 0.20f;
                    }
                    playerVelY -= 0.012f;
                    playerJumpY += playerVelY;
                    if (playerJumpY < 0.0f) { playerJumpY = 0.0f; playerVelY = 0.0f; }

                    if (attackCooldown == 0) {
                        if ((pad.Buttons & PSP_CTRL_CROSS) && !(lastPad.Buttons & PSP_CTRL_CROSS)) { attacking = 1; attackCooldown = 18; }
                        else if ((pad.Buttons & PSP_CTRL_TRIANGLE) && !(lastPad.Buttons & PSP_CTRL_TRIANGLE)) { attacking = 2; attackCooldown = 26; }
                    }
                    if (attackCooldown > 0) attackCooldown--;
                    if (attacking && attackCooldown == (attacking == 1 ? 10 : 18)) {
                        float range = (attacking == 1) ? 1.4f : 1.8f;
                        if (dist < range && enemyHp > 0) {
                            enemyHp -= (attacking == 1) ? 10 : 16;
                            if (enemyHp < 0) enemyHp = 0;
                            hitstop = 5; camShake = 0.20f; enemyHurtTimer = 8;
                            playSound(0, 120.0f, 128);
                        }
                    }
                    if (attacking && attackCooldown == 0) attacking = 0;
                    if (enemyHurtTimer > 0) enemyHurtTimer--;

                    enemyWalk = 0;
                    if (enemyHp > 0 && !enemyAttacking) {
                        if (dist > 1.9f) {
                            enemyX += dx / dist * 0.032f;
                            enemyZ += dz / dist * 0.032f;
                            enemyWalk = 1;
                        } else if (enemyCooldown == 0) {
                            enemyAttacking = 1; enemyCooldown = 45;
                        }
                    }
                    if (enemyCooldown > 0) enemyCooldown--;
                    if (enemyAttacking && enemyCooldown == 30) {
                        if (dist < 1.6f) {
                            int dmg = blocking ? 2 : 9;
                            playerHp -= dmg; if (playerHp < 0) playerHp = 0;
                            hitstop = 5; camShake = 0.18f; hurtTimer = 8;
                            playSound(1, 90.0f, 128);
                        }
                    }
                    if (enemyAttacking && enemyCooldown == 0) enemyAttacking = 0;
                    if (hurtTimer > 0) hurtTimer--;

                    /* Prevent overlap */
                    resolveCollision(&playerX, &playerZ, &enemyX, &enemyZ, 1.15f);

                    /* Clamp inside arena */
                    if (playerX < -15.0f) playerX = -15.0f;
                    if (playerX >  15.0f) playerX =  15.0f;
                    if (playerZ < -15.0f) playerZ = -15.0f;
                    if (playerZ >  15.0f) playerZ =  15.0f;
                    if (enemyX < -15.0f) enemyX = -15.0f;
                    if (enemyX >  15.0f) enemyX =  15.0f;
                    if (enemyZ < -15.0f) enemyZ = -15.0f;
                    if (enemyZ >  15.0f) enemyZ =  15.0f;

                    /* Timer */
                    timeCounter--;
                    if (timeCounter <= 0) {
                        timeCounter = 0;
                        roundOver = 1; roundOverTimer = 120;
                        roundWinner = (playerHp >= enemyHp) ? 1 : 2;
                        if (roundWinner == 1) wins1++; else wins2++;
                        if (wins1 >= roundsToWin || wins2 >= roundsToWin) matchOver = 1;
                    }

                    if (playerHp <= 0 || enemyHp <= 0) {
                        roundOver = 1; roundOverTimer = 120;
                        roundWinner = (enemyHp <= 0) ? 1 : 2;
                        if (roundWinner == 1) wins1++; else wins2++;
                        if (wins1 >= roundsToWin || wins2 >= roundsToWin) matchOver = 1;
                        playSound(2, 60.0f, 512);
                    }
                }
            }
        }

        if ((pad.Buttons & PSP_CTRL_START) && !(lastPad.Buttons & PSP_CTRL_START)) {
            if (state == 1) state = 0;
        }

        lastPad = pad;

        /* Render */
        sceGuStart(GU_DIRECT, displayList);
        sceGuClearColor(0xFF6FB8F0);
        sceGuClearDepth(0);
        sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);

        if (state == 0) {
            drawMenu(menuSel, roundsToWin);
        } else {
            /* Camera low behind player, follows midpoint gently */
            float midX = (playerX + enemyX) * 0.5f;
            float midZ = (playerZ + enemyZ) * 0.5f;
            camX += (midX - camX) * 0.03f;
            camZ += (midZ + 10.5f - camZ) * 0.03f;
            float shakeX = (camShake > 0.001f) ? (sinf(animPhase * 97.0f) * camShake) : 0.0f;
            float shakeY = (camShake > 0.001f) ? (cosf(animPhase * 71.0f) * camShake) : 0.0f;
            if (camShake > 0.0f) camShake *= 0.85f;

            sceGumMatrixMode(GU_PROJECTION); sceGumLoadIdentity();
            sceGumPerspective(42.0f, 16.0f / 9.0f, 0.5f, 250.0f);
            sceGumMatrixMode(GU_VIEW); sceGumLoadIdentity();
            {
                ScePspFVector3 eye = {camX + shakeX, 3.2f + shakeY, camZ};
                ScePspFVector3 center = {midX, 1.15f, midZ};
                ScePspFVector3 up = {0.0f, 1.0f, 0.0f};
                sceGumLookAt(&eye, &center, &up);
            }
            sceGumMatrixMode(GU_MODEL); sceGumLoadIdentity();

            drawArena();
            if (playerHp > 0 || !roundOver) drawFighter(playerX, playerZ, playerFacing, 1, attacking, blocking, hurtTimer > 0, playerWalk, playerJumpY);
            if (enemyHp > 0 || !roundOver)  drawFighter(enemyX, enemyZ, enemyFacing, 0, enemyAttacking, 0, enemyHurtTimer > 0, enemyWalk, 0.0f);

            drawHud(playerHp, enemyHp, roundNum, wins1, wins2, timeCounter / 60);

            if (roundOver) {
                if (matchOver) {
                    drawOverlay((wins1 > wins2) ? 0xAA004400 : 0xAA440000);
                    drawText((wins1 > wins2) ? "YOU WIN" : "YOU LOSE", 190, 130, 0xFFFFFFFF);
                } else {
                    drawOverlay(0xAA222266);
                    drawText("K.O.", 220, 130, 0xFFFFFFFF);
                }
            }
        }

        sceGuFinish(); sceGuSync(0, 0);
        sceDisplayWaitVblankStart();
        sceGuSwapBuffers();
    }

    sceGuTerm();
    sceKernelExitGame();
    return 0;
}
