#include <stdio.h>
#include <string.h>

/* Globals that race/lightSystem.c reads; in the game they live in dr.c. */
int dword_464F14;
int circuitImageOffsetX_456ABC, circuitImageOffsetY_456AC0, leftMenuInRaceWidth_456AA0;
int raceEffectiveHalfWidth_445014, raceEffectiveHalfHeight_44501C;
int dword_481BE8, dword_50351C, dword_4A8A80, dword_4A7A4C, dword_46ECE4, dword_50EF20, dword_4A6AD0;
int trxSHA1Bpk_50E718;

#include "../race/lightSystem.c"

static unsigned char framebuffer[512 * 200 + 512];
static unsigned char lightTable[256];

/* Draws one triangle on a blank screen and returns how many pixels it lit;
   the lit pixels are left in framebuffer. */
static int draw(const int v[6])
{
    int i, lit = 0;
    memset(framebuffer, 0, sizeof framebuffer);
    dword_464F14 = (int)framebuffer;
    iluminateTriangle_43D530(v[0], v[1], v[2], v[3], v[4], v[5], (int)lightTable);
    for (i = 0; i < (int)sizeof framebuffer; ++i)
        lit += framebuffer[i] != 0;
    return lit;
}

/* Every pixel the triangle lights must fall inside its bounding box. */
static int insideBox(const int v[6], const char *name)
{
    int minX = v[0], maxX = v[0], minY = v[1], maxY = v[1], i, x, y;
    for (i = 2; i < 6; i += 2) {
        if (v[i] < minX) minX = v[i];
        if (v[i] > maxX) maxX = v[i];
        if (v[i + 1] < minY) minY = v[i + 1];
        if (v[i + 1] > maxY) maxY = v[i + 1];
    }
    for (i = 0; i < (int)sizeof framebuffer; ++i) {
        if (!framebuffer[i]) continue;
        x = i % 512 - 96;
        y = i / 512;
        if (x < minX - 1 || x > maxX + 1 || y < minY || y > maxY) {
            printf("FAIL %s: lit pixel (%d,%d) outside the triangle box x %d..%d y %d..%d\n",
                   name, x, y, minX, maxX, minY, maxY);
            return 1;
        }
    }
    return 0;
}

/* The same triangle must light the same pixels whatever the vertex order. */
static int allOrders(const int t[6], const char *name)
{
    static const int orders[6][3] = { {0,1,2}, {0,2,1}, {1,0,2}, {1,2,0}, {2,0,1}, {2,1,0} };
    static unsigned char reference[sizeof framebuffer];
    int o, k, v[6], lit, referenceLit = -1, failures = 0;
    for (o = 0; o < 6; ++o) {
        for (k = 0; k < 3; ++k) {
            v[2 * k] = t[2 * orders[o][k]];
            v[2 * k + 1] = t[2 * orders[o][k] + 1];
        }
        lit = draw(v);
        failures += insideBox(v, name);
        if (o == 0) {
            referenceLit = lit;
            memcpy(reference, framebuffer, sizeof framebuffer);
            if (lit == 0) { printf("FAIL %s: lit nothing\n", name); ++failures; }
        } else if (memcmp(reference, framebuffer, sizeof framebuffer) != 0) {
            printf("FAIL %s: order %d%d%d lit %d pixels, order 012 lit %d\n",
                   name, orders[o][0], orders[o][1], orders[o][2], lit, referenceLit);
            ++failures;
        }
    }
    return failures;
}

int main(void)
{
    int failures = 0;
    /* Headlight of a car pointing almost straight up: apex (the car) first and
       lowest, the far corner 2 above corner 3. dr.exe picks vertex 1 as the bottom
       (0x43D586: cmp esi,eax); a wrong compare stretched it across the screen. */
    static const int headlight[6] = { 150, 150, 140, 117, 165, 120 };
    /* No two vertices on the same row, and a flat top: already right before. */
    static const int scalene[6] = { 60, 20, 120, 90, 30, 140 };
    static const int flatTop[6] = { 200, 40, 260, 40, 230, 100 };
    memset(lightTable, 1, sizeof lightTable);

    failures += allOrders(headlight, "headlight");
    failures += allOrders(scalene, "scalene");
    failures += allOrders(flatTop, "flat top");
    if (failures) return 1;
    printf("OK light triangles\n");
    return 0;
}
