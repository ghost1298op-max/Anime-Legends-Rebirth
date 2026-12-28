#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspgum.h>
#include <pspctrl.h>
#include <math.h>
#include <stdio.h>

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

static void drawFighter(float x, float z, int player, int attacking)
{
    unsigned int jacket = player ? 0xFF2020B8 : 0xFFB05A20;
    unsigned int dark = 0xFF20202A;
    unsigned int hair = player ? 0xFF181820 : 0xFF303038;
    unsigned int skin = 0xFFE6B99A;
    unsigned int accent = player ? 0xFF3030FF : 0xFFFFA040;

    float reach = attacking ? 0.95f : 0.48f;

    drawBox(x-0.21f,0.25f,z,0.25f,0.55f,0.30f,dark);
    drawBox(x+0.21f,0.25f,z,0.25f,0.55f,0.30f,dark);
    drawBox(x-0.21f,0.035f,z+0.06f,0.32f,0.16f,0.42f,0xFF101018);
    drawBox(x+0.21f,0.035f,z+0.06f,0.32f,0.16f,0.42f,0xFF101018);

    drawBox(x,0.94f,z,0.76f,0.92f,0.42f,dark);
    drawBox(x,0.98f,z+0.225f,0.55f,0.78f,0.045f,jacket);
    drawBox(x,0.98f,z+0.255f,0.055f,0.75f,0.025f,accent);

    drawBox(x-0.43f,1.23f,z,0.24f,0.30f,0.34f,jacket);
    drawBox(x+0.43f,1.23f,z,0.24f,0.30f,0.34f,jacket);

    drawBox(x-0.49f,0.88f,z,0.22f,0.65f,0.27f,jacket);
    drawBox(x+reach,0.92f,z,0.23f,0.65f,0.27f,jacket);
    drawBox(x-0.49f,0.57f,z+0.02f,0.23f,0.22f,0.29f,dark);
    drawBox(x+reach,0.57f,z+0.02f,0.24f,0.22f,0.29f,dark);

    drawBox(x,0.49f,z+0.23f,0.62f,0.10f,0.045f,0xFF707080);
    drawBox(x,0.49f,z+0.26f,0.12f,0.12f,0.035f,accent);

    drawBox(x,1.62f,z+0.015f,0.48f,0.48f,0.43f,skin);

    drawBox(x,1.88f,z,0.56f,0.20f,0.49f,hair);
    drawBox(x-0.23f,1.78f,z,0.15f,0.27f,0.40f,hair);
    drawBox(x+0.23f,1.78f,z,0.15f,0.27f,0.40f,hair);
    drawBox(x-0.17f,2.02f,z,0.18f,0.20f,0.22f,hair);
    drawBox(x+0.02f,2.04f,z,0.18f,0.22f,0.22f,hair);
    drawBox(x+0.19f,1.99f,z,0.17f,0.18f,0.22f,hair);

    if (player) {
        drawBox(x+0.10f,2.045f,z+0.12f,0.12f,0.055f,0.055f,accent);
        drawBox(x-0.22f,1.91f,z+0.18f,0.07f,0.12f,0.045f,accent);
    }

    drawBox(x-0.11f,1.64f,z+0.235f,0.075f,0.045f,0.025f,0xFF202030);
    drawBox(x+0.11f,1.64f,z+0.235f,0.075f,0.045f,0.025f,0xFF202030);
    drawBox(x,1.53f,z+0.235f,0.10f,0.025f,0.025f,0xFF805050);
}

static void drawArena(void)
{
    int i;
    drawBox(0.0f, -0.18f, 0.0f, 14.0f, 0.30f, 14.0f, 0xFF292333);
    drawBox(0.0f, -0.01f, 0.0f, 9.0f, 0.04f, 9.0f, 0xFF49334D);
    for (i = -1; i <= 1; i += 2) {
        drawBox((float)i * 5.8f, 1.2f, -4.8f, 0.45f, 2.8f, 0.45f, 0xFF702B91);
        drawBox((float)i * 5.8f, 1.2f, 4.8f, 0.45f, 2.8f, 0.45f, 0xFF702B91);
    }
    drawBox(0.0f, 2.7f, -4.8f, 12.0f, 0.18f, 0.35f, 0xFF25203B);
}

/* HUD: simple 2D bars */
static void drawHud(int hp1, int hp2)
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
        /* Player bar background */
        v[0] = (Vertex){0xFF333333, 10, 250, 0}; v[1] = (Vertex){0xFF333333, 210, 250, 0}; v[2] = (Vertex){0xFF333333, 210, 262, 0};
        v[3] = (Vertex){0xFF333333, 10, 250, 0}; v[4] = (Vertex){0xFF333333, 210, 262, 0}; v[5] = (Vertex){0xFF333333, 10, 262, 0};
        /* Player bar fill */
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

    sceGuEnable(GU_DEPTH_TEST);
}

int main(void)
{
    SceCtrlData pad;
    SceCtrlData lastPad;
    float playerX = -1.8f;
    float playerZ = 1.0f;
    float enemyX = 1.8f;
    float enemyZ = -1.8f;
    int playerHp = 100;
    int enemyHp = 100;
    int attacking = 0;
    int attackCooldown = 0;
    int enemyAttacking = 0;
    int enemyCooldown = 0;
    int hitstop = 0;
    int gameOver = 0;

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

    lastPad = pad;

    while (1) {
        sceCtrlReadBufferPositive(&pad, 1);

        if (hitstop > 0) {
            hitstop--;
        } else if (!gameOver) {
            float dx, dz, dist;

            /* Player movement */
            if (!attacking) {
                playerX += ((float)pad.Lx - 128.0f) / 128.0f * 0.075f;
                playerZ -= ((float)pad.Ly - 128.0f) / 128.0f * 0.075f;
                if (playerX < -4.0f) playerX = -4.0f;
                if (playerX > 4.0f) playerX = 4.0f;
                if (playerZ < -3.5f) playerZ = -3.5f;
                if (playerZ > 3.5f) playerZ = 3.5f;
            }

            /* Player attack */
            if ((pad.Buttons & PSP_CTRL_CROSS) && !(lastPad.Buttons & PSP_CTRL_CROSS) && attackCooldown == 0) {
                attacking = 1;
                attackCooldown = 10;
            }
            if (attackCooldown > 0) attackCooldown--;
            if (attacking && attackCooldown == 8) {
                dx = enemyX - playerX;
                dz = enemyZ - playerZ;
                dist = sqrtf(dx*dx + dz*dz);
                if (dist < 1.3f && enemyHp > 0) {
                    enemyHp -= 12;
                    if (enemyHp < 0) enemyHp = 0;
                    hitstop = 4;
                }
            }
            if (attacking && attackCooldown == 0) attacking = 0;

            /* Enemy AI */
            dx = playerX - enemyX;
            dz = playerZ - enemyZ;
            dist = sqrtf(dx*dx + dz*dz);
            if (enemyHp > 0 && !enemyAttacking) {
                if (dist > 1.4f) {
                    enemyX += dx / dist * 0.025f;
                    enemyZ += dz / dist * 0.025f;
                } else if (enemyCooldown == 0) {
                    enemyAttacking = 1;
                    enemyCooldown = 40;
                }
            }
            if (enemyCooldown > 0) enemyCooldown--;
            if (enemyAttacking && enemyCooldown == 30) {
                if (dist < 1.4f) {
                    playerHp -= 8;
                    if (playerHp < 0) playerHp = 0;
                    hitstop = 4;
                }
            }
            if (enemyAttacking && enemyCooldown == 0) enemyAttacking = 0;

            if (playerHp <= 0 || enemyHp <= 0) gameOver = 1;

            /* Reset on START */
            if ((pad.Buttons & PSP_CTRL_START) && !(lastPad.Buttons & PSP_CTRL_START)) {
                playerX = -1.8f; playerZ = 1.0f;
                enemyX = 1.8f; enemyZ = -1.8f;
                playerHp = 100; enemyHp = 100;
                gameOver = 0;
            }
        }

        lastPad = pad;

        /* Render */
        sceGuStart(GU_DIRECT, displayList);
        sceGuClearColor(0xFF180A20);
        sceGuClearDepth(0);
        sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);

        sceGumMatrixMode(GU_PROJECTION);
        sceGumLoadIdentity();
        sceGumPerspective(48.0f, 16.0f / 9.0f, 0.5f, 100.0f);
        sceGumMatrixMode(GU_VIEW);
        sceGumLoadIdentity();
        {
            ScePspFVector3 eye = {0.0f, 4.2f, 10.5f};
            ScePspFVector3 center = {0.0f, 0.8f, 0.0f};
            ScePspFVector3 up = {0.0f, 1.0f, 0.0f};
            sceGumLookAt(&eye, &center, &up);
        }
        sceGumMatrixMode(GU_MODEL);
        sceGumLoadIdentity();

        drawArena();
        if (playerHp > 0) drawFighter(playerX, playerZ, 1, attacking);
        if (enemyHp > 0) drawFighter(enemyX, enemyZ, 0, enemyAttacking);

        drawHud(playerHp, enemyHp);

        sceGuFinish();
        sceGuSync(0, 0);
        sceDisplayWaitVblankStart();
        sceGuSwapBuffers();
    }

    sceGuTerm();
    sceKernelExitGame();
    return 0;
}
