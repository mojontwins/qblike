/*
 * QBLike - noise.c: PERLIN(x [, y [, z]]) and PERLIN SEED (QBLike extension)
 *
 * Ken Perlin's "improved noise" (2002): gradient noise on a 256-cell lattice, smooth (C2) with the
 * quintic fade curve, 0 at every integer point, roughly between -1 and 1. The default table is
 * Perlin's own; PERLIN SEED n shuffles it, so the same seed always gives the same world.
 */
#include <math.h>
#include <stdint.h>

static const unsigned char perlin_ref[256] = {
    151,160,137,91,90,15,131,13,201,95,96,53,194,233,7,225,140,36,103,30,69,142,8,99,37,240,21,10,23,
    190,6,148,247,120,234,75,0,26,197,62,94,252,219,203,117,35,11,32,57,177,33,88,237,149,56,87,174,20,
    125,136,171,168,68,175,74,165,71,134,139,48,27,166,77,146,158,231,83,111,229,122,60,211,133,230,220,
    105,92,41,55,46,245,40,244,102,143,54,65,25,63,161,1,216,80,73,209,76,132,187,208,89,18,169,200,196,
    135,130,116,188,159,86,164,100,109,198,173,186,3,64,52,217,226,250,124,123,5,202,38,147,118,126,255,
    82,85,212,207,206,59,227,47,16,58,17,182,189,28,42,223,183,170,213,119,248,152,2,44,154,163,70,221,
    153,101,155,167,43,172,9,129,22,39,253,19,98,108,110,79,113,224,232,178,185,112,104,218,246,97,228,
    251,34,242,193,238,210,144,12,191,179,162,241,81,51,145,235,249,14,239,107,49,192,214,31,181,199,106,
    157,184,84,204,176,115,121,50,45,127,4,150,254,138,236,205,93,222,114,67,29,24,72,243,141,128,195,78,
    66,215,61,156,180
};

static unsigned char perm[512];
static int perm_ready = 0;

/* seed 0: Perlin's table; any other seed: a Fisher-Yates shuffle driven by a 32-bit LCG */
void noise_seed(double seed) {
    int i;
    for (i = 0; i < 256; i++) perm[i] = perlin_ref[i];
    if (seed != 0) {
        uint32_t s = (uint32_t)(int64_t)floor(seed) ^ 0x9E3779B9u;
        unsigned char t[256];
        for (i = 0; i < 256; i++) t[i] = (unsigned char)i;
        for (i = 255; i > 0; i--) {
            s = s * 1664525u + 1013904223u;
            int j = (int)((s >> 8) % (uint32_t)(i + 1));
            unsigned char x = t[i]; t[i] = t[j]; t[j] = x;
        }
        for (i = 0; i < 256; i++) perm[i] = t[i];
    }
    for (i = 0; i < 256; i++) perm[256 + i] = perm[i];
    perm_ready = 1;
}

static double fade(double t) { return t * t * t * (t * (t * 6 - 15) + 10); }
static double lerp(double t, double a, double b) { return a + t * (b - a); }
static double grad(int h, double x, double y, double z) {
    h &= 15;
    double u = h < 8 ? x : y, v = h < 4 ? y : (h == 12 || h == 14) ? x : z;
    return ((h & 1) ? -u : u) + ((h & 2) ? -v : v);
}

double noise_perlin(double x, double y, double z) {
    if (!perm_ready) noise_seed(0);
    double fx = floor(x), fy = floor(y), fz = floor(z);
    int X = (int)((int64_t)fx & 255), Y = (int)((int64_t)fy & 255), Z = (int)((int64_t)fz & 255);
    x -= fx; y -= fy; z -= fz;
    double u = fade(x), v = fade(y), w = fade(z);
    int A = perm[X] + Y, AA = perm[A] + Z, AB = perm[A + 1] + Z;
    int B = perm[X + 1] + Y, BA = perm[B] + Z, BB = perm[B + 1] + Z;
    return lerp(w, lerp(v, lerp(u, grad(perm[AA], x, y, z), grad(perm[BA], x - 1, y, z)),
                           lerp(u, grad(perm[AB], x, y - 1, z), grad(perm[BB], x - 1, y - 1, z))),
                   lerp(v, lerp(u, grad(perm[AA + 1], x, y, z - 1), grad(perm[BA + 1], x - 1, y, z - 1)),
                           lerp(u, grad(perm[AB + 1], x, y - 1, z - 1), grad(perm[BB + 1], x - 1, y - 1, z - 1))));
}

/* fractal sum of 'octaves' layers, each at twice the frequency and half the amplitude of the
   previous one, scaled back to about -1..1 */
double noise_fbm(double x, double y, double z, int octaves) {
    double sum = 0, amp = 1, norm = 0;
    for (int i = 0; i < octaves; i++) {
        sum += amp * noise_perlin(x, y, z);
        norm += amp;
        amp *= 0.5; x *= 2; y *= 2; z *= 2;
    }
    return sum / norm;
}
