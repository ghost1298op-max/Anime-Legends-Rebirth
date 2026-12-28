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

/* Draw fighter facing direction (facing = 0 means +Z away from camera) */
static void drawFighter(float x, float z, float facingAngle,
                        int player, int attacking, int blocking, int hurt)
{
    unsigned int jacket = player ? 0xFF2020B8 : 0xFFB05A20;
    unsigned int dark = 0xFF20202A;
    unsigned int hair = player ? 0xFF181820 : 0xFF303038;
    unsigned int skin = hurt ? 0xFFFFA0A0 : 0xFFE6B99A;
    unsigned int accent = player ? 0xFF3030FF : 0xFFFFA040;

    float bob = sinf(animPhase + (player ? 0.0f : 1.5f)) * 0.03f;
    float reach = attacking ? 1.05f : (blocking ? 0.10f : 0.48f);
    float armY = attacking ? 0.95f : 0.88f;

    ScePspFVector3 pos = {x, 0.0f, z};
    ScePspFVector3 rot = {0.0f, facingAngle, 0.0f};

    sceGumPushMatrix();
    sceGumTranslate(&pos);
    sceGumRotateXYZ(&rot);

    /* Shadow (flat quad under feet) */
    {
        Vertex *sv = (Vertex *)sceGuGetMemory(sizeof(Vertex) * 6);
        if (sv) {
            float s = 0.75f;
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
    drawBox(-0.21f,0.25f,0,0.25f,0.55f,0.30f,dark);
    drawBox( 0.21f,0.25f,0,0.25f,0.55f,0.30f,dark);
    drawBox(-0.21f,0.035f,0.06f,0.32f,0.16f,0.42f,0xFF101018);
    drawBox( 0.21f,0.035f,0.06f,0.32f,0.16f,0.42f,0xFF101018);

    /* Torso */
    drawBox(0,0.94f + bob,0,0.76f,0.92f,0.42f,dark);
    drawBox(0,0.98f + bob,-0.225f,0.55f,0.78f,0.045f,jacket);
    drawBox(0,0.98f + bob,-0.255f,0.055f,0.75f,0.025f,accent);

    /* Shoulders */
    drawBox(-0.43f,1.23f + bob,0,0.24f,0.30f,0.34f,jacket);
    drawBox( 0.43f,1.23f + bob,0,0.24f,0.30f,0.34f,jacket);

    /* Arms (reach toward -Z, away from camera) */
    drawBox(-0.49f,armY + bob,0,0.22f,0.65f,0.27f,jacket);
    drawBox( reach,armY + bob,-reach*0.5f,0.23f,0.65f,0.27f,jacket);
    drawBox(-0.49f,0.57f + bob,0.02f,0.23f,0.22f,0.29f,dark);
    drawBox( reach,0.57f + bob,-reach*0.5f + 0.02f,0.24f,0.22f,0.29f,dark);

    /* Belt */
    drawBox(0,0.49f + bob,-0.23f,0.62f,0.10f,0.045f,0xFF707080);
    drawBox(0,0.49f + bob,-0.26f,0.12f,0.12f,0.035f,accent);

    /* Head facing away (-Z) */
    drawBox(0,1.62f + bob,0,0.48f,0.48f,0.43f,skin);

    /* Hair */
    drawBox(0,1.88f + bob,0,0.56f,0.20f,0.49f,hair);
    drawBox(-0.23f,1.78f + bob,0,0.15f,0.27f,0.40f,hair);
    drawBox( 0.23f,1.78f + bob,0,0.15f,0.27f,0.40f,hair);
    drawBox(-0.17f,2.02f + bob,0,0.18f,0.20f,0.22f,hair);
    drawBox( 0.02f,2.04f + bob,0,0.18f,0.22f,0.22f,hair);
    drawBox( 0.19f,1.99f + bob,0,0.17f,0.18f,0.22f,hair);
    if (player) {
        drawBox(0.10f,2.045f + bob,-0.12f,0.12f,0.055f,0.055f,accent);
        drawBox(-0.22f,1.91f + bob,-0.18f,0.07f,0.12f,0.045f,accent);
    }

    sceGumPopMatrix();
}

static void drawArena(void)
{
    int i;
    drawBox(0.0f, -0.18f, 0.0f, 16.0f, 0.30f, 16.0f, 0xFF292333);
    drawBox(0.0f, -0.01f, 0.0f, 12.0f, 0.04f, 12.0f, 0xFF49334D);
    for (i = -1; i <= 1; i += 2) {
        drawBox((float)i * 7.0f, 1.4f, -7.0f, 0.5f, 3.2f, 0.5f, 0xFF702B91);
        drawBox((float)i * 7.0f, 1.4f,  7.0f, 0.5f, 3.2f, 0.5f, 0xFF702B91);
    }
    drawBox(0.0f, 3.0f, -7.0f, 14.0f, 0.20f, 0.40f, 0xFF25203B);
}

/* ---------- Sound (procedural PCM) ---------- */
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

/* ---------- HUD ---------- */
static void drawHud(int hp1, int hp2, int gameOver)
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
            v[0] = (Vertex){0xAA000000, 0, 0, 0};
            v[1] = (Vertex){0xAA000000, SCREEN_WIDTH, 0, 0};
            v[2] = (Vertex){0xAA000000, SCREEN_WIDTH, SCREEN_HEIGHT, 0};
            v[3] = (Vertex){0xAA000000, 0, 0, 0};
            v[4] = (Vertex){0xAA000000, SCREEN_WIDTH, SCREEN_HEIGHT, 0};
            v[5] = (Vertex){0xAA000000, 0, SCREEN_HEIGHT, 0};
            sceGumDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 6, 0, v);
        }
    }
    sceGuEnable(GU_DEPTH_TEST);
}

int main(void)
{
    SceCtrlData pad, lastPad;
    float playerX = -2.0f, playerZ = 2.0f;
    float enemyX = 2.0f, enemyZ = -2.0f;
    float playerFacing = 3.14159f;
    float enemyFacing = 0.0f;
    int playerHp = 100, enemyHp = 100;
    int attacking = 0, enemyAttacking = 0;
    int blocking = 0;
    int attackCooldown = 0, enemyCooldown = 0;
    int hitstop = 0;
    int gameOver = 0, gameOverTimer = 0;
    int hurtTimer = 0, enemyHurtTimer = 0;
    float camX = 0.0f, camZ = 12.0f;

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
    sceGuClearColor(0xFF180A20);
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

        if (hitstop > 0) {
            hitstop--;
        } else if (!gameOver) {
            float dx = enemyX - playerX, dz = enemyZ - playerZ;
            float dist = sqrtf(dx*dx + dz*dz);
            if (dist > 0.001f) playerFacing = atan2f(dx, dz) + 3.14159f;
            if (dist > 0.001f) enemyFacing  = atan2f(-dx, -dz) + 3.14159f;

            blocking = (pad.Buttons & PSP_CTRL_SQUARE) ? 1 : 0;

            float mvx = ((float)pad.Lx - 128.0f) / 128.0f;
            float mvz = -((float)pad.Ly - 128.0f) / 128.0f;
            if (!attacking) {
                float sideX = -dz / dist;
                float sideZ =  dx / dist;
                playerX += (mvx * sideX + mvz * (dx/dist)) * 0.075f;
                playerZ += (mvx * sideZ + mvz * (dz/dist)) * 0.075f;
                if (playerX < -6.5f) playerX = -6.5f;
                if (playerX >  6.5f) playerX =  6.5f;
                if (playerZ < -6.5f) playerZ = -6.5f;
                if (playerZ >  6.5f) playerZ =  6.5f;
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
                gameOver = 1; gameOverTimer = 180;
                playSound(2, 60.0f, 512);
            }
        } else {
            gameOverTimer--;
            if (gameOverTimer <= 0) {
                playerX = -2.0f; playerZ = 2.0f;
                enemyX = 2.0f; enemyZ = -2.0f;
                playerHp = 100; enemyHp = 100;
                gameOver = 0;
            }
        }

        if ((pad.Buttons & PSP_CTRL_START) && !(lastPad.Buttons & PSP_CTRL_START)) {
            playerX = -2.0f; playerZ = 2.0f;
            enemyX = 2.0f; enemyZ = -2.0f;
            playerHp = 100; enemyHp = 100;
            gameOver = 0; gameOverTimer = 0;
        }

        lastPad = pad;

        float midX = (playerX + enemyX) * 0.5f;
        float midZ = (playerZ + enemyZ) * 0.5f;
        float targetCamX = midX;
        float targetCamZ = midZ + 11.5f;
        camX += (targetCamX - camX) * 0.1f;
        camZ += (targetCamZ - camZ) * 0.1f;
        float shakeX = (camShake > 0.001f) ? (sinf(animPhase * 97.0f) * camShake) : 0.0f;
        float shakeY = (camShake > 0.001f) ? (cosf(animPhase * 71.0f) * camShake) : 0.0f;
        if (camShake > 0.0f) camShake *= 0.85f;

        sceGuStart(GU_DIRECT, displayList);
        sceGuClearColor(0xFF180A20);
        sceGuClearDepth(0);
        sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);

        sceGumMatrixMode(GU_PROJECTION);
        sceGumLoadIdentity();
        sceGumPerspective(46.0f, 16.0f / 9.0f, 0.5f, 100.0f);
        sceGumMatrixMode(GU_VIEW);
        sceGumLoadIdentity();
        {
            ScePspFVector3 eye = {camX + shakeX, 5.0f + shakeY, camZ};
            ScePspFVector3 center = {midX, 1.0f, midZ};
            ScePspFVector3 up = {0.0f, 1.0f, 0.0f};
            sceGumLookAt(&eye, &center, &up);
        }
        sceGumMatrixMode(GU_MODEL);
        sceGumLoadIdentity();

        drawArena();
        if (playerHp > 0) drawFighter(playerX, playerZ, playerFacing, 1, attacking, blocking, hurtTimer > 0);
        if (enemyHp > 0)  drawFighter(enemyX, enemyZ, enemyFacing, 0, enemyAttacking, 0, enemyHurtTimer > 0);

        drawHud(playerHp, enemyHp, gameOver);

        sceGuFinish();
        sceGuSync(0, 0);
        sceDisplayWaitVblankStart();
        sceGuSwapBuffers();
    }

    sceGuTerm();
    sceKernelExitGame();
    return 0;
}
