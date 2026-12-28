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

typedef struct {
    unsigned int color;
    float x, y, z;
} Vertex;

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
static int language = 0; /* 0 = English, 1 = Arabic */
static int difficulty = 1; /* 0 Easy, 1 Normal, 2 Hard */

static void drawBox(float x, float y, float z,
                    float sx, float sy, float sz, unsigned int color)
{
    Vertex *vertices = (Vertex *)sceGuGetMemory(sizeof(Vertex) * 36);
    int i;
    ScePspFVector3 position = {x, y, z};
    ScePspFVector3 scale = {sx, sy, sz};
    if (!vertices) return;
    for (i = 0; i < 36; i++) {
        vertices[i].color = color;
        vertices[i].x = cube[i][0];
        vertices[i].y = cube[i][1];
        vertices[i].z = cube[i][2];
    }
    sceGumPushMatrix();
    sceGumTranslate(&position);
    sceGumScale(&scale);
    sceGumDrawArray(GU_TRIANGLES,
        GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
        36, 0, vertices);
    sceGumPopMatrix();
}

/* Improved fighter: facingAngle=0 faces +Z (towards camera), PI faces -Z (away) */
static void drawFighter(float x, float z, float facingAngle,
                        int player, int attacking, int blocking, int hurt)
{
    unsigned int jacket = player ? 0xFF1E46B4 : 0xFFB43C1E;
    unsigned int pants  = 0xFF1B1B24;
    unsigned int hair   = player ? 0xFF17171F : 0xFF3A2C28;
    unsigned int skin   = hurt ? 0xFFFF9A9A : 0xFFE8BC9E;
    unsigned int accent = player ? 0xFF4C8DFF : 0xFFFFB347;
    unsigned int belt   = 0xFF666677;
    unsigned int shoe   = 0xFF0E0E14;

    float bob = sinf(animPhase + (player ? 0.0f : 1.5f)) * 0.025f;
    float reach = attacking ? 1.05f : (blocking ? 0.12f : 0.45f);
    float armX  = attacking ? 0.30f : 0.42f;
    float armY  = attacking ? 1.00f : 0.86f;
    float lean  = attacking ? 0.08f : 0.0f;

    ScePspFVector3 pos = {x, 0.0f, z};
    ScePspFVector3 rot = {0.0f, facingAngle, 0.0f};

    sceGumPushMatrix();
    sceGumTranslate(&pos);
    sceGumRotateXYZ(&rot);

    /* Soft shadow */
    {
        Vertex *sv = (Vertex *)sceGuGetMemory(sizeof(Vertex) * 6);
        if (sv) {
            float s = 0.80f;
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

    /* Legs & boots */
    drawBox(-0.20f, 0.28f, 0.0f, 0.22f, 0.56f, 0.28f, pants);
    drawBox( 0.20f, 0.28f, 0.0f, 0.22f, 0.56f, 0.28f, pants);
    drawBox(-0.20f, 0.05f, 0.06f, 0.28f, 0.14f, 0.40f, shoe);
    drawBox( 0.20f, 0.05f, 0.06f, 0.28f, 0.14f, 0.40f, shoe);

    /* Torso + jacket */
    drawBox(0.0f, 0.96f + bob, 0.0f, 0.70f, 0.88f, 0.38f, pants);
    drawBox(0.0f, 1.02f + bob + lean, 0.0f, 0.64f, 0.72f, 0.44f, jacket);
    drawBox(0.0f, 1.02f + bob + lean, -0.24f, 0.45f, 0.65f, 0.03f, accent);
    drawBox(0.0f, 1.02f + bob + lean,  0.24f, 0.45f, 0.65f, 0.03f, accent);

    /* Shoulders */
    drawBox(-0.42f, 1.28f + bob, 0.0f, 0.26f, 0.26f, 0.34f, jacket);
    drawBox( 0.42f, 1.28f + bob, 0.0f, 0.26f, 0.26f, 0.34f, jacket);

    /* Arms */
    drawBox(-armX, armY + bob, 0.0f, 0.20f, 0.58f, 0.26f, jacket);
    drawBox( armX, armY + bob, reach * 0.5f, 0.20f, 0.58f, 0.26f, jacket);
    drawBox(-armX, 0.58f + bob, 0.02f, 0.22f, 0.20f, 0.28f, skin);
    drawBox( armX, 0.58f + bob, reach * 0.5f + 0.02f, 0.22f, 0.20f, 0.28f, skin);

    /* Belt */
    drawBox(0.0f, 0.54f + bob, 0.0f, 0.72f, 0.10f, 0.42f, belt);
    drawBox(0.0f, 0.54f + bob, 0.23f, 0.14f, 0.14f, 0.04f, accent);

    /* Head */
    drawBox(0.0f, 1.66f + bob, 0.0f, 0.48f, 0.48f, 0.42f, skin);

    /* Hair (anime style) */
    drawBox(0.0f, 1.92f + bob, 0.0f, 0.58f, 0.22f, 0.50f, hair);
    drawBox(-0.25f, 1.80f + bob, 0.0f, 0.14f, 0.30f, 0.42f, hair);
    drawBox( 0.25f, 1.80f + bob, 0.0f, 0.14f, 0.30f, 0.42f, hair);
    drawBox(-0.18f, 2.06f + bob, 0.0f, 0.20f, 0.22f, 0.24f, hair);
    drawBox( 0.02f, 2.10f + bob, 0.0f, 0.20f, 0.24f, 0.24f, hair);
    drawBox( 0.20f, 2.04f + bob, 0.0f, 0.18f, 0.20f, 0.24f, hair);
    if (player) {
        drawBox(0.12f, 2.10f + bob, -0.14f, 0.12f, 0.06f, 0.06f, accent);
        drawBox(-0.25f, 1.94f + bob, -0.20f, 0.07f, 0.12f, 0.05f, accent);
    }

    /* Face features on +Z so they point where facingAngle points */
    drawBox(-0.11f, 1.68f + bob, 0.23f, 0.085f, 0.045f, 0.025f, 0xFF181820);
    drawBox( 0.11f, 1.68f + bob, 0.23f, 0.085f, 0.045f, 0.025f, 0xFF181820);
    drawBox( 0.00f, 1.56f + bob, 0.23f, 0.12f, 0.025f, 0.025f, 0xFF6B3F3F);

    sceGumPopMatrix();
}

/* Outdoor open arena */
static void drawArena(void)
{
    int i;
    /* Ground far and wide */
    drawBox(0.0f, -0.20f, 0.0f, 80.0f, 0.30f, 80.0f, 0xFF2A4A2A);
    /* Central fight ring lighter */
    drawBox(0.0f, -0.04f, 0.0f, 26.0f, 0.06f, 26.0f, 0xFF3D5E3D);
    /* Border tiles */
    for (i = -2; i <= 2; i++) {
        drawBox((float)i * 8.0f, -0.03f, -13.5f, 7.0f, 0.04f, 0.8f, 0xFF6D8C6D);
        drawBox((float)i * 8.0f, -0.03f,  13.5f, 7.0f, 0.04f, 0.8f, 0xFF6D8C6D);
        drawBox(-13.5f, -0.03f, (float)i * 8.0f, 0.8f, 0.04f, 7.0f, 0xFF6D8C6D);
        drawBox( 13.5f, -0.03f, (float)i * 8.0f, 0.8f, 0.04f, 7.0f, 0xFF6D8C6D);
    }
    /* Distant mountains (simple boxes) */
    drawBox(-20.0f, 1.5f, -30.0f, 14.0f, 7.0f, 6.0f, 0xFF34415A);
    drawBox( 20.0f, 1.5f, -30.0f, 14.0f, 7.0f, 6.0f, 0xFF34415A);
    drawBox(  0.0f, 1.0f, -35.0f, 18.0f, 5.0f, 5.0f, 0xFF2B364A);
    /* Pillars around ring */
    for (i = -1; i <= 1; i += 2) {
        drawBox((float)i * 14.0f, 1.6f, -14.0f, 0.6f, 3.6f, 0.6f, 0xFF8A8A99);
        drawBox((float)i * 14.0f, 1.6f,  14.0f, 0.6f, 3.6f, 0.6f, 0xFF8A8A99);
        drawBox((float)i * 8.0f,  1.6f, -14.0f, 0.6f, 3.6f, 0.6f, 0xFF8A8A99);
    }
}

/* Sound */
static int soundChannels[3] = {-1, -1, -1};
static short pcmBuffer[3][2048] __attribute__((aligned(64)));

static void initSound(void)
{
    int i;
    soundChannels[0] = sceAudioChReserve(-1, 256, PSP_AUDIO_FORMAT_STEREO);
    soundChannels[1] = sceAudioChReserve(-1, 256, PSP_AUDIO_FORMAT_STEREO);
    soundChannels[2] = sceAudioChReserve(-1, 512, PSP_AUDIO_FORMAT_STEREO);
    for (i = 0; i < 3; i++) memset(pcmBuffer[i], 0, sizeof(pcmBuffer[i]));
}

static void generateHit(int ch, float freq, int len)
{
    int i;
    for (i = 0; i < len; i++) {
        float t = (float)i / 44100.0f;
        float env = expf(-t * 40.0f);
        float s = sinf(2.0f * 3.14159f * freq * t) * env;
        short v = (short)(s * 12000.0f);
        pcmBuffer[ch][i*2] = v;
        pcmBuffer[ch][i*2+1] = v;
    }
}

static void playSound(int ch, float freq, int len)
{
    generateHit(ch, freq, len);
    if (soundChannels[ch] >= 0)
        sceAudioOutputPannedBlocking(soundChannels[ch], PSP_AUDIO_VOLUME_MAX, PSP_AUDIO_VOLUME_MAX, pcmBuffer[ch]);
}

/* Simple 2D bar HUD */
static void drawHud(int hp1, int hp2, int gameOver, int playerWon)
{
    Vertex *v;
    sceGuDisable(GU_DEPTH_TEST);
    sceGumMatrixMode(GU_PROJECTION);
    sceGumLoadIdentity();
    sceGumOrtho(0, SCREEN_WIDTH, 0, SCREEN_HEIGHT, -1, 1);
    sceGumMatrixMode(GU_VIEW);
    sceGumLoadIdentity();
    sceGumMatrixMode(GU_MODEL);
    sceGumLoadIdentity();

    v = (Vertex *)sceGuGetMemory(sizeof(Vertex) * 12);
    if (v) {
        v[0] = (Vertex){0xFF333333, 10, 250, 0}; v[1] = (Vertex){0xFF333333, 210, 250, 0}; v[2] = (Vertex){0xFF333333, 210, 262, 0};
        v[3] = (Vertex){0xFF333333, 10, 250, 0}; v[4] = (Vertex){0xFF333333, 210, 262, 0}; v[5] = (Vertex){0xFF333333, 10, 262, 0};
        float w1 = 200.0f * hp1 / 100.0f;
        v[6] = (Vertex){0xFF2050FF, 10, 250, 0}; v[7] = (Vertex){0xFF2050FF, 10+w1, 250, 0}; v[8] = (Vertex){0xFF2050FF, 10+w1, 262, 0};
        v[9] = (Vertex){0xFF2050FF, 10, 250, 0}; v[10] = (Vertex){0xFF2050FF, 10+w1, 262, 0}; v[11] = (Vertex){0xFF2050FF, 10, 262, 0};
        sceGumDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 12, 0, v);
    }
    v = (Vertex *)sceGuGetMemory(sizeof(Vertex) * 12);
    if (v) {
        v[0] = (Vertex){0xFF333333, 270, 250, 0}; v[1] = (Vertex){0xFF333333, 470, 250, 0}; v[2] = (Vertex){0xFF333333, 470, 262, 0};
        v[3] = (Vertex){0xFF333333, 270, 250, 0}; v[4] = (Vertex){0xFF333333, 470, 262, 0}; v[5] = (Vertex){0xFF333333, 270, 262, 0};
        float w2 = 200.0f * hp2 / 100.0f;
        v[6] = (Vertex){0xFFFF4030, 270, 250, 0}; v[7] = (Vertex){0xFFFF4030, 270+w2, 250, 0}; v[8] = (Vertex){0xFFFF4030, 270+w2, 262, 0};
        v[9] = (Vertex){0xFFFF4030, 270, 250, 0}; v[10] = (Vertex){0xFFFF4030, 270+w2, 262, 0}; v[11] = (Vertex){0xFFFF4030, 270, 262, 0};
        sceGumDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 12, 0, v);
    }
    if (gameOver) {
        v = (Vertex *)sceGuGetMemory(sizeof(Vertex) * 6);
        if (v) {
            unsigned int col = playerWon ? 0xCC002200 : 0xCC220000;
            v[0] = (Vertex){col, 0, 0, 0};
            v[1] = (Vertex){col, SCREEN_WIDTH, 0, 0};
            v[2] = (Vertex){col, SCREEN_WIDTH, SCREEN_HEIGHT, 0};
            v[3] = (Vertex){col, 0, 0, 0};
            v[4] = (Vertex){col, SCREEN_WIDTH, SCREEN_HEIGHT, 0};
            v[5] = (Vertex){col, 0, SCREEN_HEIGHT, 0};
            sceGumDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 6, 0, v);
        }
    }
    sceGuEnable(GU_DEPTH_TEST);
}

/* Draw simple menu bars (no text rendering yet) */
static void drawMenu(int selected)
{
    Vertex *v;
    int i;
    sceGuDisable(GU_DEPTH_TEST);
    sceGumMatrixMode(GU_PROJECTION);
    sceGumLoadIdentity();
    sceGumOrtho(0, SCREEN_WIDTH, 0, SCREEN_HEIGHT, -1, 1);
    sceGumMatrixMode(GU_VIEW);
    sceGumLoadIdentity();
    sceGumMatrixMode(GU_MODEL);
    sceGumLoadIdentity();

    for (i = 0; i < 4; i++) {
        v = (Vertex *)sceGuGetMemory(sizeof(Vertex) * 6);
        if (v) {
            unsigned int col = (i == selected) ? 0xFF2050FF : 0xFF404050;
            float y0 = 200.0f - i * 36.0f;
            float y1 = y0 + 26.0f;
            v[0] = (Vertex){col, 140, y0, 0};
            v[1] = (Vertex){col, 340, y0, 0};
            v[2] = (Vertex){col, 340, y1, 0};
            v[3] = (Vertex){col, 140, y0, 0};
            v[4] = (Vertex){col, 340, y1, 0};
            v[5] = (Vertex){col, 140, y1, 0};
            sceGumDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 6, 0, v);
        }
    }
    sceGuEnable(GU_DEPTH_TEST);
}

int main(void)
{
    SceCtrlData pad, lastPad;
    int state = 0; /* 0 = Menu, 1 = Playing, 2 = Game Over */
    int menuSel = 0;
    float playerX = -3.0f, playerZ = 3.0f;
    float enemyX = 3.0f, enemyZ = -3.0f;
    float playerFacing = 3.14159f;
    float enemyFacing = 0.0f;
    int playerHp = 100, enemyHp = 100;
    int attacking = 0, enemyAttacking = 0;
    int blocking = 0;
    int attackCooldown = 0, enemyCooldown = 0;
    int hitstop = 0;
    int hurtTimer = 0, enemyHurtTimer = 0;
    int gameOverTimer = 0;
    float camX = 0.0f, camZ = 14.0f;

    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    sceGuInit();
    sceGuStart(GU_DIRECT, displayList);
    sceGuDrawBuffer(GU_PSM_8888, (void *)0, BUFFER_WIDTH);
    sceGuDispBuffer(SCREEN_WIDTH, SCREEN_HEIGHT, (void *)0x88000, BUFFER_WIDTH);
    sceGuDepthBuffer((void *)0x110000, BUFFER_WIDTH);
    sceGuOffset(2048 - SCREEN_WIDTH / 2, 2048 - SCREEN_HEIGHT / 2);
    sceGuViewport(2048, 2048, SCREEN_WIDTH, SCREEN_HEIGHT);
    sceGuDepthRange(65535, 0);
    sceGuScissor(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuEnable(GU_DEPTH_TEST);
    sceGuDepthFunc(GU_GEQUAL);
    sceGuDisable(GU_CULL_FACE);
    sceGuDisable(GU_TEXTURE_2D);
    sceGuClearColor(0xFF181420);
    sceGuClearDepth(0);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);

    initSound();
    lastPad = pad;

    while (1) {
        sceCtrlReadBufferPositive(&pad, 1);
        animPhase += 0.08f;

        if (state == 0) {
            if ((pad.Buttons & PSP_CTRL_UP) && !(lastPad.Buttons & PSP_CTRL_UP)) {
                menuSel = (menuSel + 3) % 4;
            }
            if ((pad.Buttons & PSP_CTRL_DOWN) && !(lastPad.Buttons & PSP_CTRL_DOWN)) {
                menuSel = (menuSel + 1) % 4;
            }
            if ((pad.Buttons & PSP_CTRL_CROSS) && !(lastPad.Buttons & PSP_CTRL_CROSS)) {
                if (menuSel == 0) { /* Start */
                    state = 1;
                    playerX = -3.0f; playerZ = 3.0f;
                    enemyX = 3.0f; enemyZ = -3.0f;
                    playerHp = 100; enemyHp = 100;
                } else if (menuSel == 1) { /* Settings */
                    language = 1 - language;
                } else if (menuSel == 2) { /* Difficulty */
                    difficulty = (difficulty + 1) % 3;
                } else if (menuSel == 3) { /* Exit */
                    break;
                }
            }
        } else if (state == 1) {
            float dx = enemyX - playerX, dz = enemyZ - playerZ;
            float dist = sqrtf(dx*dx + dz*dz);
            if (dist > 0.001f) playerFacing = atan2f(dx, dz) + 3.14159f;
            if (dist > 0.001f) enemyFacing  = atan2f(-dx, -dz) + 3.14159f;

            if (hitstop > 0) {
                hitstop--;
            } else {
                blocking = (pad.Buttons & PSP_CTRL_SQUARE) ? 1 : 0;

                float mvx = ((float)pad.Lx - 128.0f) / 128.0f;
                float mvz = -((float)pad.Ly - 128.0f) / 128.0f;
                if (!attacking) {
                    float sideX = -dz / dist;
                    float sideZ =  dx / dist;
                    playerX += (mvx * sideX + mvz * (dx/dist)) * 0.075f;
                    playerZ += (mvx * sideZ + mvz * (dz/dist)) * 0.075f;
                    /* Clamp to big field bounds */
                    if (playerX < -11.0f) playerX = -11.0f;
                    if (playerX >  11.0f) playerX =  11.0f;
                    if (playerZ < -11.0f) playerZ = -11.0f;
                    if (playerZ >  11.0f) playerZ =  11.0f;
                }

                if (attackCooldown == 0) {
                    if ((pad.Buttons & PSP_CTRL_CROSS) && !(lastPad.Buttons & PSP_CTRL_CROSS)) {
                        attacking = 1; attackCooldown = 18;
                    } else if ((pad.Buttons & PSP_CTRL_TRIANGLE) && !(lastPad.Buttons & PSP_CTRL_TRIANGLE)) {
                        attacking = 2; attackCooldown = 26;
                    }
                }
                if (attackCooldown > 0) attackCooldown--;
                if (attacking && attackCooldown == (attacking == 1 ? 10 : 18)) {
                    float range = (attacking == 1) ? 1.35f : 1.7f;
                    if (dist < range && enemyHp > 0) {
                        enemyHp -= (attacking == 1) ? 10 : 16;
                        if (enemyHp < 0) enemyHp = 0;
                        hitstop = 5;
                        camShake = 0.25f;
                        enemyHurtTimer = 8;
                        playSound(0, 120.0f, 128);
                    }
                }
                if (attacking && attackCooldown == 0) attacking = 0;
                if (enemyHurtTimer > 0) enemyHurtTimer--;

                if (enemyHp > 0 && !enemyAttacking) {
                    if (dist > 1.6f) {
                        enemyX += dx / dist * 0.028f;
                        enemyZ += dz / dist * 0.028f;
                    } else if (enemyCooldown == 0) {
                        enemyAttacking = 1; enemyCooldown = 55;
                    }
                }
                if (enemyCooldown > 0) enemyCooldown--;
                if (enemyAttacking && enemyCooldown == 40) {
                    if (dist < 1.6f) {
                        int dmg = 9;
                        if (blocking) dmg = 2;
                        playerHp -= dmg;
                        if (playerHp < 0) playerHp = 0;
                        hitstop = 5;
                        camShake = 0.2f;
                        hurtTimer = 8;
                        playSound(1, 90.0f, 128);
                    }
                }
                if (enemyAttacking && enemyCooldown == 0) enemyAttacking = 0;
                if (hurtTimer > 0) hurtTimer--;

                if (playerHp <= 0 || enemyHp <= 0) {
                    state = 2;
                    gameOverTimer = 180;
                    playSound(2, 60.0f, 512);
                }
            }
        } else if (state == 2) {
            gameOverTimer--;
            if (gameOverTimer <= 0) {
                state = 1;
                playerX = -3.0f; playerZ = 3.0f;
                enemyX = 3.0f; enemyZ = -3.0f;
                playerHp = 100; enemyHp = 100;
            }
        }

        if ((pad.Buttons & PSP_CTRL_START) && !(lastPad.Buttons & PSP_CTRL_START)) {
            if (state == 1) state = 0;
        }

        lastPad = pad;

        /* Render */
        sceGuStart(GU_DIRECT, displayList);
        sceGuClearColor(0xFF181420);
        sceGuClearDepth(0);
        sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);

        if (state == 0) {
            drawMenu(menuSel);
        } else {
            float midX = (playerX + enemyX) * 0.5f;
            float midZ = (playerZ + enemyZ) * 0.5f;
            float targetCamX = midX;
            float targetCamZ = midZ + 13.0f;
            camX += (targetCamX - camX) * 0.1f;
            camZ += (targetCamZ - camZ) * 0.1f;
            float shakeX = (camShake > 0.001f) ? (sinf(animPhase * 97.0f) * camShake) : 0.0f;
            float shakeY = (camShake > 0.001f) ? (cosf(animPhase * 71.0f) * camShake) : 0.0f;
            if (camShake > 0.0f) camShake *= 0.85f;

            sceGumMatrixMode(GU_PROJECTION);
            sceGumLoadIdentity();
            sceGumPerspective(46.0f, 16.0f / 9.0f, 0.5f, 200.0f);
            sceGumMatrixMode(GU_VIEW);
            sceGumLoadIdentity();
            {
                ScePspFVector3 eye = {camX + shakeX, 5.5f + shakeY, camZ};
                ScePspFVector3 center = {midX, 1.0f, midZ};
                ScePspFVector3 up = {0.0f, 1.0f, 0.0f};
                sceGumLookAt(&eye, &center, &up);
            }
            sceGumMatrixMode(GU_MODEL);
            sceGumLoadIdentity();

            drawArena();
            if (playerHp > 0) drawFighter(playerX, playerZ, playerFacing, 1, attacking, blocking, hurtTimer > 0);
            if (enemyHp > 0)  drawFighter(enemyX, enemyZ, enemyFacing, 0, enemyAttacking, 0, enemyHurtTimer > 0);

            drawHud(playerHp, enemyHp, state == 2, enemyHp == 0);
        }

        sceGuFinish();
        sceGuSync(0, 0);
        sceDisplayWaitVblankStart();
        sceGuSwapBuffers();
    }

    sceGuTerm();
    sceKernelExitGame();
    return 0;
}
