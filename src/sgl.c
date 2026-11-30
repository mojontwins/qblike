/*
 * QBLike - sgl.c: a software OpenGL 1.x subset that draws on the active SCREEN 13 page.
 *
 * Fixed-function pipeline: matrix stacks, immediate mode, vertex arrays, display lists, 2D
 * textures, lighting, fog, alpha test, blending, depth buffer, culling, scissor, polygon offset.
 * Colors are computed in RGB and each pixel is written as the nearest palette index (with
 * ordered dithering while GL_DITHER is enabled, as it is by default). With the 3-3-2 palette
 * (PALETTE i, 9*r + 2304*g + 1376256*b) the mapping is exact and fast; with any other palette a
 * lazily built 32K-entry table gives the nearest color.
 *
 * Written from the OpenGL 1.2 specification; the numeric values of the enums are the real ones,
 * so ported code can use the same numbers.
 */
#include "sgl.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

uint8_t *gfx_gl_target(int *w, int *h, uint8_t (**rgb)[3]);   /* screen.c: active 256-color page */
int mem_array_byte(Array *a, long boff);
void mem_array_setbyte(Array *a, long boff, int val);
int arr_elemsize(Array *a);

/* ------------------------------------------------------------------ */
/* enums                                                              */
/* ------------------------------------------------------------------ */
enum {
    GL_POINTS = 0, GL_LINES, GL_LINE_LOOP, GL_LINE_STRIP, GL_TRIANGLES, GL_TRIANGLE_STRIP, GL_TRIANGLE_FAN,
    GL_QUADS, GL_QUAD_STRIP, GL_POLYGON,
    GL_DEPTH_BUFFER_BIT = 0x100, GL_COLOR_BUFFER_BIT = 0x4000,
    GL_NEVER = 0x200, GL_LESS, GL_EQUAL, GL_LEQUAL, GL_GREATER, GL_NOTEQUAL, GL_GEQUAL, GL_ALWAYS,
    GL_ZERO = 0, GL_ONE = 1, GL_SRC_COLOR = 0x300, GL_ONE_MINUS_SRC_COLOR, GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA,
    GL_DST_ALPHA, GL_ONE_MINUS_DST_ALPHA, GL_DST_COLOR, GL_ONE_MINUS_DST_COLOR, GL_SRC_ALPHA_SATURATE,
    GL_CONSTANT_COLOR = 0x8001, GL_ONE_MINUS_CONSTANT_COLOR, GL_CONSTANT_ALPHA, GL_ONE_MINUS_CONSTANT_ALPHA,
    GL_FRONT = 0x404, GL_BACK = 0x405, GL_FRONT_AND_BACK = 0x408, GL_CW = 0x900, GL_CCW = 0x901,
    GL_POINT_SMOOTH = 0xB10, GL_LINE_SMOOTH = 0xB20, GL_LINE_STIPPLE = 0xB24, GL_CULL_FACE = 0xB44,
    GL_POLYGON_SMOOTH = 0xB41, GL_LIGHTING = 0xB50, GL_LIGHT_MODEL_LOCAL_VIEWER = 0xB51,
    GL_LIGHT_MODEL_TWO_SIDE = 0xB52, GL_LIGHT_MODEL_AMBIENT = 0xB53, GL_COLOR_MATERIAL = 0xB57,
    GL_FOG = 0xB60, GL_FOG_INDEX = 0xB61, GL_FOG_DENSITY = 0xB62, GL_FOG_START = 0xB63, GL_FOG_END = 0xB64,
    GL_FOG_MODE = 0xB65, GL_FOG_COLOR = 0xB66, GL_DEPTH_RANGE = 0xB70, GL_DEPTH_TEST = 0xB71,
    GL_DEPTH_WRITEMASK = 0xB72, GL_DEPTH_CLEAR_VALUE = 0xB73, GL_DEPTH_FUNC = 0xB74,
    GL_STENCIL_TEST = 0xB90, GL_MATRIX_MODE = 0xBA0, GL_NORMALIZE = 0xBA1, GL_VIEWPORT = 0xBA2,
    GL_MODELVIEW_STACK_DEPTH = 0xBA3, GL_PROJECTION_STACK_DEPTH = 0xBA4, GL_TEXTURE_STACK_DEPTH = 0xBA5,
    GL_MODELVIEW_MATRIX = 0xBA6, GL_PROJECTION_MATRIX = 0xBA7, GL_TEXTURE_MATRIX = 0xBA8,
    GL_ALPHA_TEST = 0xBC0, GL_DITHER = 0xBD0, GL_BLEND = 0xBE2, GL_COLOR_LOGIC_OP = 0xBF2,
    GL_SCISSOR_BOX = 0xC10, GL_SCISSOR_TEST = 0xC11, GL_COLOR_CLEAR_VALUE = 0xC22, GL_COLOR_WRITEMASK = 0xC23,
    GL_CURRENT_COLOR = 0xB00, GL_CURRENT_NORMAL = 0xB02, GL_CURRENT_TEXTURE_COORDS = 0xB03,
    GL_MAX_LIGHTS = 0xD31, GL_MAX_TEXTURE_SIZE = 0xD33, GL_MAX_MODELVIEW_STACK_DEPTH = 0xD36,
    GL_MAX_PROJECTION_STACK_DEPTH = 0xD38, GL_MAX_VIEWPORT_DIMS = 0xD3A, GL_TEXTURE_BINDING_2D = 0x8069,
    GL_LIST_INDEX = 0xB33, GL_LIST_MODE = 0xB30,
    GL_TEXTURE_1D = 0xDE0, GL_TEXTURE_2D = 0xDE1, GL_POLYGON_OFFSET_FILL = 0x8037, GL_RESCALE_NORMAL = 0x803A,
    GL_CLIP_PLANE0 = 0x3000, GL_LIGHT0 = 0x4000,
    GL_MODELVIEW = 0x1700, GL_PROJECTION = 0x1701, GL_TEXTURE = 0x1702,
    GL_FLAT = 0x1D00, GL_SMOOTH = 0x1D01, GL_EXP = 0x800, GL_EXP2 = 0x801, GL_LINEAR = 0x2601,
    GL_NEAREST = 0x2600, GL_NEAREST_MIPMAP_NEAREST = 0x2700, GL_LINEAR_MIPMAP_NEAREST,
    GL_NEAREST_MIPMAP_LINEAR, GL_LINEAR_MIPMAP_LINEAR,
    GL_TEXTURE_MAG_FILTER = 0x2800, GL_TEXTURE_MIN_FILTER, GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T,
    GL_CLAMP = 0x2900, GL_REPEAT = 0x2901, GL_CLAMP_TO_EDGE = 0x812F,
    GL_TEXTURE_ENV = 0x2300, GL_TEXTURE_ENV_MODE = 0x2200, GL_TEXTURE_ENV_COLOR = 0x2201,
    GL_MODULATE = 0x2100, GL_DECAL = 0x2101, GL_REPLACE = 0x1E01, GL_ADD = 0x104,
    GL_COLOR_INDEX = 0x1900, GL_RED = 0x1903, GL_GREEN, GL_BLUE, GL_ALPHA, GL_RGB, GL_RGBA, GL_LUMINANCE,
    GL_LUMINANCE_ALPHA, GL_BGR = 0x80E0, GL_BGRA = 0x80E1, GL_INTENSITY = 0x8049,
    GL_BYTE = 0x1400, GL_UNSIGNED_BYTE, GL_SHORT, GL_UNSIGNED_SHORT, GL_INT, GL_UNSIGNED_INT, GL_FLOAT,
    GL_DOUBLE = 0x140A,
    GL_VERTEX_ARRAY = 0x8074, GL_NORMAL_ARRAY, GL_COLOR_ARRAY, GL_INDEX_ARRAY, GL_TEXTURE_COORD_ARRAY,
    GL_COMPILE = 0x1300, GL_COMPILE_AND_EXECUTE = 0x1301,
    GL_AMBIENT = 0x1200, GL_DIFFUSE, GL_SPECULAR, GL_POSITION, GL_SPOT_DIRECTION, GL_SPOT_EXPONENT,
    GL_SPOT_CUTOFF, GL_CONSTANT_ATTENUATION, GL_LINEAR_ATTENUATION, GL_QUADRATIC_ATTENUATION,
    GL_EMISSION = 0x1600, GL_SHININESS, GL_AMBIENT_AND_DIFFUSE,
    GL_NO_ERROR = 0, GL_INVALID_ENUM = 0x500, GL_INVALID_VALUE, GL_INVALID_OPERATION, GL_STACK_OVERFLOW,
    GL_STACK_UNDERFLOW, GL_OUT_OF_MEMORY,
    GL_POINT = 0x1B00, GL_LINE, GL_FILL,
    GL_PIXEL_MAP_I_TO_R = 0xC72, GL_PIXEL_MAP_I_TO_G, GL_PIXEL_MAP_I_TO_B, GL_PIXEL_MAP_I_TO_A,
    GL_UNPACK_ALIGNMENT = 0xCF5, GL_PACK_ALIGNMENT = 0xD05
};

#define MAXSTACK 32
#define NLIGHTS 8

typedef struct { float m[16]; } Mat;   /* column-major, as GL: m[col * 4 + row] */

typedef struct {
    int w, h, wmask, hmask, pow2;
    uint32_t *p;                /* r | g << 8 | b << 16 | a << 24, row 0 first */
    int base;                   /* base format: GL_ALPHA, GL_LUMINANCE, ..., GL_RGB, GL_RGBA */
    int minf, magf, wraps, wrapt;
    int alive;
} Tex;

typedef struct {
    float amb[4], dif[4], spec[4], pos[4], sdir[3], sexp, scut, ca, la, qa;
} Light;

typedef struct { float amb[4], dif[4], spec[4], emi[4], shin; } Material;

typedef struct { int on, size, type, stride; GLPtr p; } VArr;

typedef struct { float *d; int n, cap; int alive; } List;

/* a vertex after transformation: clip coordinates and attributes */
typedef struct { float x, y, z, w; float c[4]; float s, t; float f; } CV;

static struct {
    int inited;
    Mat stk[3][MAXSTACK];
    int sp[3], mm;
    int nrm_dirty;
    float nrm[9];               /* normal matrix (inverse transpose of the modelview 3x3) */
    int vx, vy, vw, vh, vp_set;
    float dn, df;
    int sx, sy, sw, sh;
    /* enables */
    int tex2d, depth, cull, blend, alphat, fog, scissor, lighting, light_on[NLIGHTS], colormat, dither,
        polyoff, normalize;
    int depthfunc, depthmask, cmask[4], alphafunc, srcf, dstf, cullface, frontface, shade;
    float alpharef, bcolor[4], pofactor, pounits, linewidth, pointsize;
    int polymode[2];
    float clearc[4], cleard;
    int fogmode;
    float fogdens, fogstart, fogend, fogc[4];
    float cc[4], ctex[4], cn[3];
    Light lt[NLIGHTS];
    Material mat;
    float lmamb[4];
    int lmlocal, lmtwo, cmface, cmmode;
    int envmode;
    float envc[4];
    Tex *tex;                   /* texture objects, index = name */
    int ntex;
    int bound;
    float pmap[4][256];
    int pmapn[4];
    int unpack, pack;
    VArr va[4];                 /* vertex, color, texcoord, normal */
    List *lists;
    int nlists;
    int compiling, listmode, listbase, replay;
    int err;
    /* primitive assembly */
    int prim, inbegin, pcount;
    CV pv0, pring[4];
    /* framebuffer */
    uint8_t *fb;
    int fbw, fbh;
    float *zb;
    int zbw, zbh;
    uint8_t pal6[256][3];
    int prgb[256][3];
    int is332, palok;
    uint16_t *qtab;
} G;

static void seterr(int e) { if (!G.err) G.err = e; }

/* ------------------------------------------------------------------ */
/* matrices                                                           */
/* ------------------------------------------------------------------ */
static void mat_ident(Mat *m) { memset(m, 0, sizeof *m); m->m[0] = m->m[5] = m->m[10] = m->m[15] = 1; }

static void mat_mul(Mat *r, const Mat *a, const Mat *b) {   /* r = a * b */
    Mat t;
    for (int c = 0; c < 4; c++)
        for (int rr = 0; rr < 4; rr++) {
            float s = 0;
            for (int k = 0; k < 4; k++) s += a->m[k * 4 + rr] * b->m[c * 4 + k];
            t.m[c * 4 + rr] = s;
        }
    *r = t;
}

static Mat *curmat(void) { return &G.stk[G.mm][G.sp[G.mm]]; }
static Mat *mv(void) { return &G.stk[0][G.sp[0]]; }
static Mat *proj(void) { return &G.stk[1][G.sp[1]]; }
static Mat *texm(void) { return &G.stk[2][G.sp[2]]; }

static int mat_is_ident(const Mat *m) {
    static const float I[16] = { 1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1 };
    return !memcmp(m->m, I, sizeof I);
}

static void calc_normal_matrix(void) {
    const float *m = mv()->m;
    float a = m[0], b = m[4], c = m[8], d = m[1], e = m[5], f = m[9], g = m[2], h = m[6], i = m[10];
    float A = e * i - f * h, B = -(d * i - f * g), C = d * h - e * g;
    float det = a * A + b * B + c * C;
    if (fabsf(det) < 1e-30f) det = 1;
    float id = 1.0f / det;
    /* inverse transpose: row-major 3x3 n[r*3+c] */
    G.nrm[0] = A * id; G.nrm[1] = B * id; G.nrm[2] = C * id;
    G.nrm[3] = -(b * i - c * h) * id; G.nrm[4] = (a * i - c * g) * id; G.nrm[5] = -(a * h - b * g) * id;
    G.nrm[6] = (b * f - c * e) * id; G.nrm[7] = -(a * f - c * d) * id; G.nrm[8] = (a * e - b * d) * id;
    G.nrm_dirty = 0;
}

/* ------------------------------------------------------------------ */
/* reading and writing BASIC arrays                                   */
/* ------------------------------------------------------------------ */
static int field_size(Field *f) {
    if (f->t == T_STR) return f->fixlen;
    if (f->t == T_UDT) return rs->prog->udts[f->udt].size;
    return f->t == T_INT ? 2 : f->t == T_DBL ? 8 : 4;
}

/* value semantics: item k from the start (consecutive elements, or consecutive fields of records) */
static Value *ptr_item(GLPtr *p, long k) {
    if (!p->a) return k == 0 ? p->v : NULL;
    Array *a = p->a;
    if (!a->alive) rt_error(9);
    if (a->t == T_UDT) {
        Udt *u = &rs->prog->udts[a->udt];
        long rec = p->elem, f = (p->field < 0 ? 0 : p->field) + k;
        rec += f / u->nfields; f %= u->nfields;
        if (rec < 0 || rec >= a->count) rt_error(9);
        return &a->v[rec].r->f[f];
    }
    long i = p->elem + k;
    if (i < 0 || i >= a->count) rt_error(9);
    return &a->v[i];
}

static double ptr_num(GLPtr *p, long k) {
    if (p->a && ARR_PACKED(p->a)) {
        long i = p->elem + k;
        if (!p->a->alive) rt_error(9);
        if (i < 0 || i >= p->a->count) rt_error(9);
        return arr_getn(p->a, i);
    }
    Value *v = ptr_item(p, k);
    if (!v || !IS_NUM(v->t)) return 0;
    return v->n;
}

static void ptr_write(GLPtr *p, long k, double d) {
    int t = p->a ? p->a->t : p->v->t;
    Value *v = NULL;
    if (p->a && ARR_PACKED(p->a)) {
        if (!p->a->alive || p->elem + k < 0 || p->elem + k >= p->a->count) rt_error(9);
    } else {
        v = ptr_item(p, k);
        if (!v) rt_error(9);
        t = v->t;
    }
    if (!IS_NUM(t)) rt_error(13);
    if (t == T_INT || t == T_LNG) d = qb_round_even(d);
    if (t == T_INT && (d < -32768 || d > 32767)) rt_error(6);
    if (t == T_LNG && (d < -2147483648.0 || d > 2147483647.0)) rt_error(6);
    if (t == T_SNG) d = (double)(float)d;
    if (v) v->n = d; else arr_setn(p->a, p->elem + k, d);
}

/* byte offset of the start of a pointer inside its array */
static long ptr_boff(GLPtr *p) {
    Array *a = p->a;
    long b = p->elem * (long)arr_elemsize(a);
    if (a->t == T_UDT && p->field > 0) {
        Udt *u = &rs->prog->udts[a->udt];
        for (int i = 0; i < p->field && i < u->nfields; i++) b += field_size(&u->f[i]);
    }
    return b;
}

/* raw byte k from the start (memory semantics, as C reads it) */
static int ptr_byte(GLPtr *p, long boff0, long k) {
    if (!p->a) {
        Value *v = p->v;
        unsigned char b[8] = { 0 };
        if (v->t == T_INT) { int16_t x = (int16_t)v->n; memcpy(b, &x, 2); if (k < 2) return b[k]; }
        else if (v->t == T_LNG) { int32_t x = (int32_t)v->n; memcpy(b, &x, 4); if (k < 4) return b[k]; }
        else if (v->t == T_SNG) { float x = (float)v->n; memcpy(b, &x, 4); if (k < 4) return b[k]; }
        else if (v->t == T_DBL) { double x = v->n; memcpy(b, &x, 8); if (k < 8) return b[k]; }
        else if (v->t == T_STR) { if (k < v->slen) return (unsigned char)v->s[k]; }
        return 0;
    }
    long b = boff0 + k;
    long total = (long)p->a->count * arr_elemsize(p->a);
    if (b < 0 || b >= total) rt_error(9);
    return mem_array_byte(p->a, b);
}

static int is_bytetype(int type) { return type == GL_UNSIGNED_BYTE || type == GL_BYTE; }

/* component j of vertex i of a vertex array (or of pixel data), converted as GL does */
static float va_comp(VArr *va, long i, int j, int normalize) {
    GLPtr *p = &va->p;
    if (is_bytetype(va->type)) {
        long stride = va->stride ? va->stride : va->size;
        int b = ptr_byte(p, p->a ? ptr_boff(p) : 0, i * stride + j);
        if (va->type == GL_BYTE) { b = (int8_t)b; return normalize ? (2 * b + 1) / 255.0f : (float)b; }
        return normalize ? b / 255.0f : (float)b;
    }
    long k;
    if (p->a && p->a->t == T_UDT) {
        Udt *u = &rs->prog->udts[p->a->udt];
        long recstep = va->stride && u->size && va->stride % u->size == 0 ? va->stride / u->size : 1;
        k = i * recstep * u->nfields + j;
    } else {
        int es = p->a ? arr_elemsize(p->a) : 4;
        long step = va->stride && es ? va->stride / es : va->size;
        if (step < 1) step = va->size;
        k = i * step + j;
    }
    double d = ptr_num(p, k);
    if (normalize) {
        switch (va->type) {
            case GL_SHORT: return (float)((2 * d + 1) / 65535.0);
            case GL_UNSIGNED_SHORT: if (d < 0) d += 65536; return (float)(d / 65535.0);
            case GL_INT: return (float)((2 * d + 1) / 4294967295.0);
            case GL_UNSIGNED_INT: if (d < 0) d += 4294967296.0; return (float)(d / 4294967295.0);
        }
    } else if (va->type == GL_UNSIGNED_SHORT && d < 0) d += 65536;
    else if (va->type == GL_UNSIGNED_INT && d < 0) d += 4294967296.0;
    return (float)d;
}

/* n consecutive values of a 'p' argument */
static void ptr_floats(GLPtr *p, float *out, int n) {
    for (int i = 0; i < n; i++) out[i] = (float)ptr_num(p, i);
}

/* ------------------------------------------------------------------ */
/* framebuffer and palette                                            */
/* ------------------------------------------------------------------ */
static const uint8_t bayer4[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };

static void pal_update(uint8_t (*rgb)[3]) {
    if (G.palok && !memcmp(G.pal6, rgb, sizeof G.pal6)) return;
    memcpy(G.pal6, rgb, sizeof G.pal6);
    int is332 = 1;
    for (int i = 0; i < 256; i++) {
        for (int c = 0; c < 3; c++) { int v = rgb[i][c] & 63; G.prgb[i][c] = (v << 2) | (v >> 4); }
        int r = ((i >> 5) & 7) * 9, g = ((i >> 2) & 7) * 9, b = (i & 3) * 21;
        if (abs((rgb[i][0] & 63) - r) > 1 || abs((rgb[i][1] & 63) - g) > 1 || abs((rgb[i][2] & 63) - b) > 1) is332 = 0;
    }
    G.is332 = is332;
    if (!G.qtab) G.qtab = (uint16_t *)qb_alloc(32768 * sizeof(uint16_t));
    memset(G.qtab, 0xFF, 32768 * sizeof(uint16_t));
    G.palok = 1;
}

static int nearest_index(int r, int g, int b) {
    int key = ((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3);
    uint16_t q = G.qtab[key];
    if (q != 0xFFFF) return q;
    int cr = (r & ~7) + 4, cg = (g & ~7) + 4, cb = (b & ~7) + 4, best = 0;
    long bd = 0x7FFFFFFF;
    for (int i = 0; i < 256; i++) {
        int dr = G.prgb[i][0] - cr, dg = G.prgb[i][1] - cg, db = G.prgb[i][2] - cb;
        long d = 3L * dr * dr + 4L * dg * dg + 2L * db * db;
        if (d < bd) { bd = d; best = i; }
    }
    G.qtab[key] = (uint16_t)best;
    return best;
}

/* RGB (0..255) -> palette index for pixel (x, y) */
static inline int quant(int r, int g, int b, int x, int y) {
    if (G.is332) {
        if (G.dither) {
            int t = bayer4[y & 3][x & 3] * 2 + 1;           /* threshold in 1/32 */
            int ir = (r * 7 * 32 / 255 + t) >> 5, ig = (g * 7 * 32 / 255 + t) >> 5, ib = (b * 3 * 32 / 255 + t) >> 5;
            if (ir > 7) ir = 7;
            if (ig > 7) ig = 7;
            if (ib > 3) ib = 3;
            return (ir << 5) | (ig << 2) | ib;
        }
        return (((r * 7 + 127) / 255) << 5) | (((g * 7 + 127) / 255) << 2) | ((b * 3 + 127) / 255);
    }
    if (G.dither) {
        int d = (bayer4[y & 3][x & 3] * 4 - 30) / 5;       /* -6..6: with an arbitrary palette, small steps */
        r += d; g += d; b += d;
        if (r < 0) r = 0; else if (r > 255) r = 255;
        if (g < 0) g = 0; else if (g > 255) g = 255;
        if (b < 0) b = 0; else if (b > 255) b = 255;
    }
    return nearest_index(r, g, b);
}

/* the target page; error if the screen is not a 256-color graphics mode */
static void fb_begin(void) {
    uint8_t (*rgb)[3];
    int w, h;
    uint8_t *pix = gfx_gl_target(&w, &h, &rgb);
    if (!pix) rt_error(5);
    G.fb = pix;
    if (w != G.fbw || h != G.fbh) {
        G.fbw = w; G.fbh = h;
        if (!G.vp_set) { G.vx = 0; G.vy = 0; G.vw = w; G.vh = h; G.sx = 0; G.sy = 0; G.sw = w; G.sh = h; }
    }
    if (G.zbw != w || G.zbh != h) {
        free(G.zb);
        G.zb = (float *)qb_alloc(sizeof(float) * (size_t)w * (size_t)h);
        for (long i = 0; i < (long)w * h; i++) G.zb[i] = 1.0f;
        G.zbw = w; G.zbh = h;
    }
    pal_update(rgb);
}

/* ------------------------------------------------------------------ */
/* fragments                                                          */
/* ------------------------------------------------------------------ */
typedef struct {
    Tex *tex;
    int filt;                   /* GL_NEAREST or GL_LINEAR for this primitive */
    int env, base;
    float envc[4];
    int fog, fogmode;
    float fs, fe, fd, fogc[4];
    int alphat, afunc;
    float aref;
    int blend, sf, df;
    float bc[4];
    int depth, dfunc, dmask;
    int cm, cmask[4];           /* cm: 0 nothing, 1 all channels, 2 some */
    int flat;
    float fc[4];
    float zoff;
} FC;

static void fc_setup(FC *F) {
    memset(F, 0, sizeof *F);
    F->tex = NULL;
    if (G.tex2d && G.bound >= 0 && G.bound < G.ntex && G.tex[G.bound].alive && G.tex[G.bound].p) {
        F->tex = &G.tex[G.bound];
        F->env = G.envmode;
        F->base = F->tex->base;
        memcpy(F->envc, G.envc, sizeof F->envc);
    }
    F->fog = G.fog; F->fogmode = G.fogmode; F->fs = G.fogstart; F->fe = G.fogend; F->fd = G.fogdens;
    memcpy(F->fogc, G.fogc, sizeof F->fogc);
    F->alphat = G.alphat && G.alphafunc != GL_ALWAYS; F->afunc = G.alphafunc; F->aref = G.alpharef;
    F->blend = G.blend && !(G.srcf == GL_ONE && G.dstf == GL_ZERO);
    F->sf = G.srcf; F->df = G.dstf;
    memcpy(F->bc, G.bcolor, sizeof F->bc);
    F->depth = G.depth; F->dfunc = G.depthfunc; F->dmask = G.depthmask;
    int n = G.cmask[0] + G.cmask[1] + G.cmask[2];
    F->cm = n == 0 ? 0 : n == 3 ? 1 : 2;
    memcpy(F->cmask, G.cmask, sizeof F->cmask);
}

static inline int ffloor(float x) { int i = (int)x; return x < (float)i ? i - 1 : i; }

static inline int wrapc(int i, int n, int mask, int pow2, int mode) {
    if (mode == GL_REPEAT) return pow2 ? (i & mask) : ((i % n) + n) % n;
    return i < 0 ? 0 : i >= n ? n - 1 : i;
}

static inline uint32_t texel(const Tex *t, int u, int v) {
    u = wrapc(u, t->w, t->wmask, t->pow2, t->wraps);
    v = wrapc(v, t->h, t->hmask, t->pow2, t->wrapt);
    return t->p[(long)v * t->w + u];
}

/* sampled texel as 0..255 components */
static inline void tex_sample(const FC *F, float s, float t, int *o) {
    const Tex *T = F->tex;
    if (F->filt == GL_NEAREST) {
        uint32_t c = texel(T, ffloor(s * T->w), ffloor(t * T->h));
        o[0] = c & 255; o[1] = (c >> 8) & 255; o[2] = (c >> 16) & 255; o[3] = c >> 24;
        return;
    }
    float x = s * T->w - 0.5f, y = t * T->h - 0.5f;
    int x0 = ffloor(x), y0 = ffloor(y);
    int fx = (int)((x - x0) * 256), fy = (int)((y - y0) * 256);
    uint32_t c00 = texel(T, x0, y0), c10 = texel(T, x0 + 1, y0), c01 = texel(T, x0, y0 + 1), c11 = texel(T, x0 + 1, y0 + 1);
    for (int k = 0; k < 4; k++) {
        int sh = k * 8;
        int a = (c00 >> sh) & 255, b = (c10 >> sh) & 255, c = (c01 >> sh) & 255, d = (c11 >> sh) & 255;
        int top = a * 256 + (b - a) * fx, bot = c * 256 + (d - c) * fx;
        o[k] = (top * 256 + (bot - top) * fy) >> 16;
    }
}

static inline int ztest(int f, float z, float d) {
    switch (f) {
        case GL_LESS: return z < d;
        case GL_LEQUAL: return z <= d;
        case GL_GREATER: return z > d;
        case GL_GEQUAL: return z >= d;
        case GL_EQUAL: return z == d;
        case GL_NOTEQUAL: return z != d;
        case GL_ALWAYS: return 1;
        default: return 0;
    }
}

static inline float bfac(int f, int ch, const float *s, const float *d, const float *bc) {
    switch (f) {
        case GL_ZERO: return 0;
        case GL_ONE: return 1;
        case GL_SRC_COLOR: return s[ch];
        case GL_ONE_MINUS_SRC_COLOR: return 1 - s[ch];
        case GL_DST_COLOR: return d[ch];
        case GL_ONE_MINUS_DST_COLOR: return 1 - d[ch];
        case GL_SRC_ALPHA: return s[3];
        case GL_ONE_MINUS_SRC_ALPHA: return 1 - s[3];
        case GL_DST_ALPHA: return 1;              /* the 8-bit framebuffer has no alpha: always 1 */
        case GL_ONE_MINUS_DST_ALPHA: return 0;
        case GL_SRC_ALPHA_SATURATE: return ch == 3 ? 1 : (s[3] < 1 - d[3] ? s[3] : 1 - d[3]);
        case GL_CONSTANT_COLOR: return bc[ch];
        case GL_ONE_MINUS_CONSTANT_COLOR: return 1 - bc[ch];
        case GL_CONSTANT_ALPHA: return bc[3];
        case GL_ONE_MINUS_CONSTANT_ALPHA: return 1 - bc[3];
    }
    return 0;
}

/* one fragment. at: iw, r*iw, g*iw, b*iw, a*iw, s*iw, t*iw, fog*iw */
static inline void frag(const FC *F, int x, int y, float z, const float *at) {
    long idx = (long)y * G.fbw + x;
    if (F->depth && !ztest(F->dfunc, z, G.zb[idx])) return;
    float w = 1.0f / at[0];
    float c[4];
    if (F->flat) { c[0] = F->fc[0]; c[1] = F->fc[1]; c[2] = F->fc[2]; c[3] = F->fc[3]; }
    else { c[0] = at[1] * w; c[1] = at[2] * w; c[2] = at[3] * w; c[3] = at[4] * w; }
    if (F->tex) {
        int t[4];
        tex_sample(F, at[5] * w, at[6] * w, t);
        float tr = t[0] * (1 / 255.0f), tg = t[1] * (1 / 255.0f), tb = t[2] * (1 / 255.0f), ta = t[3] * (1 / 255.0f);
        int rgbonly = F->base == GL_RGB || F->base == GL_LUMINANCE;
        if (rgbonly) ta = 1;
        switch (F->env) {
            case GL_REPLACE:
                if (F->base != GL_ALPHA) { c[0] = tr; c[1] = tg; c[2] = tb; }
                if (!rgbonly) c[3] = ta;
                break;
            case GL_DECAL:
                c[0] += (tr - c[0]) * ta; c[1] += (tg - c[1]) * ta; c[2] += (tb - c[2]) * ta;
                break;
            case GL_BLEND:
                c[0] = c[0] * (1 - tr) + F->envc[0] * tr; c[1] = c[1] * (1 - tg) + F->envc[1] * tg;
                c[2] = c[2] * (1 - tb) + F->envc[2] * tb; c[3] *= ta;
                break;
            case GL_ADD:
                c[0] += tr; c[1] += tg; c[2] += tb; c[3] *= ta;
                break;
            default: /* GL_MODULATE */
                c[0] *= tr; c[1] *= tg; c[2] *= tb; c[3] *= ta;
                break;
        }
    }
    if (F->fog) {
        float d = at[7] * w, f;
        if (F->fogmode == GL_LINEAR) f = F->fe != F->fs ? (F->fe - d) / (F->fe - F->fs) : 1;
        else if (F->fogmode == GL_EXP) f = expf(-F->fd * d);
        else { float e = F->fd * d; f = expf(-e * e); }
        if (f < 0) f = 0; else if (f > 1) f = 1;
        c[0] = c[0] * f + F->fogc[0] * (1 - f); c[1] = c[1] * f + F->fogc[1] * (1 - f); c[2] = c[2] * f + F->fogc[2] * (1 - f);
    }
    for (int k = 0; k < 4; k++) { if (c[k] < 0) c[k] = 0; else if (c[k] > 1) c[k] = 1; }
    if (F->alphat) {
        float a = c[3];
        int pass;
        switch (F->afunc) {
            case GL_NEVER: pass = 0; break;
            case GL_LESS: pass = a < F->aref; break;
            case GL_EQUAL: pass = a == F->aref; break;
            case GL_LEQUAL: pass = a <= F->aref; break;
            case GL_GREATER: pass = a > F->aref; break;
            case GL_NOTEQUAL: pass = a != F->aref; break;
            case GL_GEQUAL: pass = a >= F->aref; break;
            default: pass = 1;
        }
        if (!pass) return;
    }
    if (F->depth && F->dmask) G.zb[idx] = z;
    if (!F->cm) return;
    if (F->blend || F->cm == 2) {
        const int *dp = G.prgb[G.fb[idx]];
        float d[4] = { dp[0] * (1 / 255.0f), dp[1] * (1 / 255.0f), dp[2] * (1 / 255.0f), 1 };
        if (F->blend) {
            float r[3];
            for (int k = 0; k < 3; k++) {
                r[k] = c[k] * bfac(F->sf, k, c, d, F->bc) + d[k] * bfac(F->df, k, c, d, F->bc);
                if (r[k] > 1) r[k] = 1; else if (r[k] < 0) r[k] = 0;
            }
            c[0] = r[0]; c[1] = r[1]; c[2] = r[2];
        }
        if (F->cm == 2) for (int k = 0; k < 3; k++) if (!F->cmask[k]) c[k] = d[k];
    }
    G.fb[idx] = (uint8_t)quant((int)(c[0] * 255 + 0.5f), (int)(c[1] * 255 + 0.5f), (int)(c[2] * 255 + 0.5f), x, y);
}

/* ------------------------------------------------------------------ */
/* rasterization                                                      */
/* ------------------------------------------------------------------ */
typedef struct { float x, y, z, a[8]; } WV;   /* window vertex: x, y (down), z, iw + attributes / w */

static void to_window(const CV *v, WV *o) {
    float iw = 1.0f / v->w;
    o->x = (v->x * iw * 0.5f + 0.5f) * G.vw + G.vx;
    o->y = G.fbh - ((v->y * iw * 0.5f + 0.5f) * G.vh + G.vy);
    o->z = (v->z * iw) * (G.df - G.dn) * 0.5f + (G.df + G.dn) * 0.5f;
    o->a[0] = iw;
    o->a[1] = v->c[0] * iw; o->a[2] = v->c[1] * iw; o->a[3] = v->c[2] * iw; o->a[4] = v->c[3] * iw;
    o->a[5] = v->s * iw; o->a[6] = v->t * iw; o->a[7] = v->f * iw;
}

/* drawing rectangle: framebuffer, viewport and scissor box (in rows from the top) */
static void draw_rect(int *x0, int *y0, int *x1, int *y1) {
    int a = G.vx, b = G.fbh - (G.vy + G.vh), c = G.vx + G.vw, d = G.fbh - G.vy;
    if (G.scissor) {
        int sa = G.sx, sb = G.fbh - (G.sy + G.sh), sc = G.sx + G.sw, sd = G.fbh - G.sy;
        if (sa > a) a = sa;
        if (sb > b) b = sb;
        if (sc < c) c = sc;
        if (sd < d) d = sd;
    }
    if (a < 0) a = 0;
    if (b < 0) b = 0;
    if (c > G.fbw) c = G.fbw;
    if (d > G.fbh) d = G.fbh;
    *x0 = a; *y0 = b; *x1 = c; *y1 = d;    /* half-open */
}

static void raster_tri(FC *F, const CV *A, const CV *B, const CV *C) {
    WV v[3];
    to_window(A, &v[0]); to_window(B, &v[1]); to_window(C, &v[2]);
    float area = (v[1].x - v[0].x) * (v[2].y - v[0].y) - (v[2].x - v[0].x) * (v[1].y - v[0].y);
    if (fabsf(area) < 1e-9f) return;
    float sgn = area > 0 ? 1.0f : -1.0f;
    area *= sgn;
    int rx0, ry0, rx1, ry1;
    draw_rect(&rx0, &ry0, &rx1, &ry1);
    float mnx = fminf(v[0].x, fminf(v[1].x, v[2].x)), mxx = fmaxf(v[0].x, fmaxf(v[1].x, v[2].x));
    float mny = fminf(v[0].y, fminf(v[1].y, v[2].y)), mxy = fmaxf(v[0].y, fmaxf(v[1].y, v[2].y));
    int x0 = (int)floorf(mnx), x1 = (int)ceilf(mxx), y0 = (int)floorf(mny), y1 = (int)ceilf(mxy);
    if (x0 < rx0) x0 = rx0;
    if (y0 < ry0) y0 = ry0;
    if (x1 > rx1) x1 = rx1;
    if (y1 > ry1) y1 = ry1;
    if (x0 >= x1 || y0 >= y1) return;
    /* edges: e0 = BC (opposite A), e1 = CA, e2 = AB; E(p) = sgn * ((Q-P) x (p-P)) */
    const WV *P[3] = { &v[1], &v[2], &v[0] }, *Q[3] = { &v[2], &v[0], &v[1] };
    float ex[3], ey[3], er[3], bias[3];
    float px = x0 + 0.5f, py = y0 + 0.5f;
    for (int i = 0; i < 3; i++) {
        float dx = Q[i]->x - P[i]->x, dy = Q[i]->y - P[i]->y;
        ex[i] = -sgn * dy;                    /* dE/dx */
        ey[i] = sgn * dx;                     /* dE/dy */
        er[i] = sgn * (dx * (py - P[i]->y) - dy * (px - P[i]->x));
        int topleft = ex[i] > 0 || (ex[i] == 0 && ey[i] > 0);
        bias[i] = topleft ? 0.0f : 1e-6f;
    }
    /* attribute planes from barycentrics: l_i = E_i / area */
    float ia = 1.0f / area;
    float lx[3] = { ex[0] * ia, ex[1] * ia, ex[2] * ia }, ly[3] = { ey[0] * ia, ey[1] * ia, ey[2] * ia };
    float l0[3] = { er[0] * ia, er[1] * ia, er[2] * ia };
    float zx = v[0].z * lx[0] + v[1].z * lx[1] + v[2].z * lx[2];
    float zy = v[0].z * ly[0] + v[1].z * ly[1] + v[2].z * ly[2];
    float zr = v[0].z * l0[0] + v[1].z * l0[1] + v[2].z * l0[2];
    if (G.polyoff) {
        float m = fmaxf(fabsf(zx), fabsf(zy));
        zr += G.pofactor * m + G.pounits * (1.0f / 1048576.0f);
    }
    float ax[8], ay[8], ar[8];
    for (int k = 0; k < 8; k++) {
        ax[k] = v[0].a[k] * lx[0] + v[1].a[k] * lx[1] + v[2].a[k] * lx[2];
        ay[k] = v[0].a[k] * ly[0] + v[1].a[k] * ly[1] + v[2].a[k] * ly[2];
        ar[k] = v[0].a[k] * l0[0] + v[1].a[k] * l0[1] + v[2].a[k] * l0[2];
    }
    /* texture filter: magnification or minification for the whole triangle */
    if (F->tex) {
        const Tex *T = F->tex;
        float ta = fabsf((B->s - A->s) * (C->t - A->t) - (C->s - A->s) * (B->t - A->t)) * T->w * T->h;
        int f = ta > area ? T->minf : T->magf;
        F->filt = (f == GL_NEAREST || f == GL_NEAREST_MIPMAP_NEAREST || f == GL_NEAREST_MIPMAP_LINEAR) ? GL_NEAREST : GL_LINEAR;
    }
    for (int y = y0; y < y1; y++) {
        float e0 = er[0], e1 = er[1], e2 = er[2], z = zr, at[8];
        for (int k = 0; k < 8; k++) at[k] = ar[k];
        for (int x = x0; x < x1; x++) {
            if (e0 >= bias[0] && e1 >= bias[1] && e2 >= bias[2]) frag(F, x, y, z, at);
            e0 += ex[0]; e1 += ex[1]; e2 += ex[2]; z += zx;
            for (int k = 0; k < 8; k++) at[k] += ax[k];
        }
        er[0] += ey[0]; er[1] += ey[1]; er[2] += ey[2]; zr += zy;
        for (int k = 0; k < 8; k++) ar[k] += ay[k];
    }
}

static void raster_line(FC *F, const CV *A, const CV *B) {
    WV a, b;
    to_window(A, &a); to_window(B, &b);
    int rx0, ry0, rx1, ry1;
    draw_rect(&rx0, &ry0, &rx1, &ry1);
    float dx = b.x - a.x, dy = b.y - a.y;
    int n = (int)ceilf(fmaxf(fabsf(dx), fabsf(dy)));
    if (n < 1) n = 1;
    int wid = (int)(G.linewidth + 0.5f);
    if (wid < 1) wid = 1;
    int xmajor = fabsf(dx) >= fabsf(dy);
    if (F->tex) F->filt = F->tex->magf == GL_NEAREST ? GL_NEAREST : GL_LINEAR;
    for (int i = 0; i < n; i++) {
        float t = (i + 0.5f) / n;
        float x = a.x + dx * t, y = a.y + dy * t, z = a.z + (b.z - a.z) * t, at[8];
        for (int k = 0; k < 8; k++) at[k] = a.a[k] + (b.a[k] - a.a[k]) * t;
        int ix = ffloor(x), iy = ffloor(y);
        for (int k = 0; k < wid; k++) {
            int o = k - (wid - 1) / 2;
            int px = xmajor ? ix : ix + o, py = xmajor ? iy + o : iy;
            if (px >= rx0 && px < rx1 && py >= ry0 && py < ry1) frag(F, px, py, z, at);
        }
    }
}

static void raster_point(FC *F, const CV *A) {
    WV a;
    to_window(A, &a);
    int rx0, ry0, rx1, ry1;
    draw_rect(&rx0, &ry0, &rx1, &ry1);
    int size = (int)(G.pointsize + 0.5f);
    if (size < 1) size = 1;
    int x0 = ffloor(a.x - size * 0.5f + 0.5f), y0 = ffloor(a.y - size * 0.5f + 0.5f);
    if (F->tex) F->filt = GL_NEAREST;
    for (int y = y0; y < y0 + size; y++)
        for (int x = x0; x < x0 + size; x++)
            if (x >= rx0 && x < rx1 && y >= ry0 && y < ry1) frag(F, x, y, a.z, a.a);
}

/* ------------------------------------------------------------------ */
/* clipping (homogeneous, against the 6 planes of the view volume)    */
/* ------------------------------------------------------------------ */
static float pdist(const CV *v, int p) {
    switch (p) {
        case 0: return v->w + v->x;
        case 1: return v->w - v->x;
        case 2: return v->w + v->y;
        case 3: return v->w - v->y;
        case 4: return v->w + v->z;
        default: return v->w - v->z;
    }
}

static void cv_lerp(CV *o, const CV *a, const CV *b, float t) {
    o->x = a->x + (b->x - a->x) * t; o->y = a->y + (b->y - a->y) * t;
    o->z = a->z + (b->z - a->z) * t; o->w = a->w + (b->w - a->w) * t;
    for (int k = 0; k < 4; k++) o->c[k] = a->c[k] + (b->c[k] - a->c[k]) * t;
    o->s = a->s + (b->s - a->s) * t; o->t = a->t + (b->t - a->t) * t; o->f = a->f + (b->f - a->f) * t;
}

static int clip_poly(CV *buf, int n, CV *tmp) {   /* buf in/out (room for 16) */
    unsigned outall = 0;
    for (int i = 0; i < n; i++)
        for (int p = 0; p < 6; p++) if (pdist(&buf[i], p) < 0) outall |= 1u << p;
    if (!outall) return n;
    for (int p = 0; p < 6 && n > 0; p++) {
        if (!(outall & (1u << p))) continue;
        int m = 0;
        for (int i = 0; i < n; i++) {
            const CV *a = &buf[i], *b = &buf[(i + 1) % n];
            float da = pdist(a, p), db = pdist(b, p);
            if (da >= 0) tmp[m++] = *a;
            if ((da >= 0) != (db >= 0)) cv_lerp(&tmp[m++], a, b, da / (da - db));
        }
        memcpy(buf, tmp, sizeof(CV) * (size_t)m);
        n = m;
    }
    return n;
}

static int clip_line(CV *a, CV *b) {
    float t0 = 0, t1 = 1;
    for (int p = 0; p < 6; p++) {
        float da = pdist(a, p), db = pdist(b, p);
        if (da < 0 && db < 0) return 0;
        if (da < 0) { float t = da / (da - db); if (t > t0) t0 = t; }
        else if (db < 0) { float t = da / (da - db); if (t < t1) t1 = t; }
    }
    if (t0 > t1) return 0;
    CV na = *a, nb = *b;
    if (t0 > 0) cv_lerp(&na, a, b, t0);
    if (t1 < 1) cv_lerp(&nb, a, b, t1);
    *a = na; *b = nb;
    return 1;
}

static void draw_line(const CV *a0, const CV *b0) {
    CV a = *a0, b = *b0;
    if (!clip_line(&a, &b)) return;
    FC F;
    fc_setup(&F);
    if (G.shade == GL_FLAT) { F.flat = 1; memcpy(F.fc, b0->c, sizeof F.fc); }
    raster_line(&F, &a, &b);
}

static void draw_point(const CV *a) {
    for (int p = 0; p < 6; p++) if (pdist(a, p) < 0) return;
    FC F;
    fc_setup(&F);
    raster_point(&F, a);
}

/* a filled triangle; pv: vertex with the flat shading color */
static void draw_tri(const CV *a, const CV *b, const CV *c, const CV *pv) {
    float det = a->x * (b->y * c->w - c->y * b->w) - b->x * (a->y * c->w - c->y * a->w) + c->x * (a->y * b->w - b->y * a->w);
    int ccw = det > 0;
    int front = G.frontface == GL_CCW ? ccw : !ccw;
    if (G.cull) {
        if (G.cullface == GL_FRONT_AND_BACK) return;
        if (G.cullface == GL_BACK && !front) return;
        if (G.cullface == GL_FRONT && front) return;
    }
    int pm = G.polymode[front ? 0 : 1];
    if (pm == GL_LINE) { draw_line(a, b); draw_line(b, c); draw_line(c, a); return; }
    if (pm == GL_POINT) { draw_point(a); draw_point(b); draw_point(c); return; }
    CV buf[16], tmp[16];
    buf[0] = *a; buf[1] = *b; buf[2] = *c;
    int n = clip_poly(buf, 3, tmp);
    if (n < 3) return;
    FC F;
    fc_setup(&F);
    if (G.shade == GL_FLAT) { F.flat = 1; memcpy(F.fc, pv->c, sizeof F.fc); }
    for (int i = 1; i + 1 < n; i++) raster_tri(&F, &buf[0], &buf[i], &buf[i + 1]);
}

static void do_clear_now(int mask) {
    fb_begin();
    int x0, y0, x1, y1;
    if (G.scissor) {
        x0 = G.sx; y0 = G.fbh - (G.sy + G.sh); x1 = G.sx + G.sw; y1 = G.fbh - G.sy;
        if (x0 < 0) x0 = 0;
        if (y0 < 0) y0 = 0;
        if (x1 > G.fbw) x1 = G.fbw;
        if (y1 > G.fbh) y1 = G.fbh;
    } else { x0 = 0; y0 = 0; x1 = G.fbw; y1 = G.fbh; }
    if (x0 >= x1 || y0 >= y1) return;
    if ((mask & GL_COLOR_BUFFER_BIT) && (G.cmask[0] || G.cmask[1] || G.cmask[2])) {
        int c[3];
        for (int k = 0; k < 3; k++) { float v = G.clearc[k]; c[k] = (int)((v < 0 ? 0 : v > 1 ? 1 : v) * 255 + 0.5f); }
        int all = G.cmask[0] && G.cmask[1] && G.cmask[2];
        if (all && !G.dither) {
            uint8_t q = (uint8_t)quant(c[0], c[1], c[2], 0, 0);
            for (int y = y0; y < y1; y++) memset(G.fb + (long)y * G.fbw + x0, q, (size_t)(x1 - x0));
        } else {
            for (int y = y0; y < y1; y++)
                for (int x = x0; x < x1; x++) {
                    long i = (long)y * G.fbw + x;
                    int r = c[0], g = c[1], b = c[2];
                    if (!all) {
                        const int *d = G.prgb[G.fb[i]];
                        if (!G.cmask[0]) r = d[0];
                        if (!G.cmask[1]) g = d[1];
                        if (!G.cmask[2]) b = d[2];
                    }
                    G.fb[i] = (uint8_t)quant(r, g, b, x, y);
                }
        }
    }
    if ((mask & GL_DEPTH_BUFFER_BIT) && G.depthmask) {
        float d = G.cleard < 0 ? 0 : G.cleard > 1 ? 1 : G.cleard;
        for (int y = y0; y < y1; y++)
            for (int x = x0; x < x1; x++) G.zb[(long)y * G.fbw + x] = d;
    }
}

/* ------------------------------------------------------------------ */
/* display lists: recorded commands                                   */
/* ------------------------------------------------------------------ */
enum {
    OP_VERTEX = 1, OP_COLOR, OP_TEXCOORD, OP_NORMAL, OP_BEGIN, OP_END, OP_ENABLE, OP_DISABLE, OP_MATRIXMODE,
    OP_LOADIDENT, OP_LOADMAT, OP_MULTMAT, OP_PUSH, OP_POP, OP_BINDTEX, OP_TEXPARAM, OP_TEXENV, OP_BLENDFUNC,
    OP_ALPHAFUNC, OP_DEPTHFUNC, OP_DEPTHMASK, OP_COLORMASK, OP_CULLFACE, OP_FRONTFACE, OP_SHADEMODEL, OP_FOG,
    OP_LIGHT, OP_MATERIAL, OP_LIGHTMODEL, OP_COLORMATERIAL, OP_POLYOFFSET, OP_CLEAR, OP_CLEARCOLOR,
    OP_CLEARDEPTH, OP_CALLLIST, OP_LINEWIDTH, OP_POINTSIZE, OP_SCISSOR, OP_VIEWPORT, OP_BLENDCOLOR,
    OP_DEPTHRANGE, OP_POLYMODE, OP_VTX
};

/* Each command is one header float (op + 256 * number of arguments + 65536 * flags) and its
   arguments. Colors, texture coordinates and normals are held back and stored together with the
   next vertex in one OP_VTX: x y z [w] [rgba packed in 32 bits] [s t [r q]] [nx ny nz]. A
   textured, colored quad takes about 120 bytes. */
enum { VX_W = 1, VX_COLOR = 2, VX_TEX = 4, VX_TEX4 = 8, VX_NORMAL = 16 };
static struct { int mask; float c[4], t[4], n[3]; } pend;

static float *rec_room(List *L, int n) {
    if (L->n + n > L->cap) {
        L->cap = (L->n + n) * 2 + 64;
        L->d = (float *)qb_realloc(L->d, sizeof(float) * (size_t)L->cap);
    }
    float *p = L->d + L->n;
    L->n += n;
    return p;
}
static void rec_raw(int op, int n, const float *a, int flags) {
    List *L = &G.lists[G.compiling];
    float *p = rec_room(L, n + 1);
    p[0] = (float)(op + 256 * n + 65536 * flags);
    for (int i = 0; i < n; i++) p[1 + i] = a[i];
}
static uint32_t pack_rgba(const float *c) {
    uint32_t u = 0;
    for (int k = 0; k < 4; k++) {
        float x = c[k] < 0 ? 0 : c[k] > 1 ? 1 : c[k];
        u |= (uint32_t)(x * 255.0f + 0.5f) << (8 * k);
    }
    return u;
}
static float u32_as_float(uint32_t u) { float f; memcpy(&f, &u, 4); return f; }
static uint32_t float_as_u32(const float *f) { uint32_t u; memcpy(&u, f, 4); return u; }
/* attributes held back with no vertex after them: stored as plain commands */
static void rec_flush_pending(void) {
    if (!pend.mask) return;
    int m = pend.mask; pend.mask = 0;
    if (m & VX_COLOR) rec_raw(OP_COLOR, 4, pend.c, 0);
    if (m & VX_TEX) rec_raw(OP_TEXCOORD, 4, pend.t, 0);
    if (m & VX_NORMAL) rec_raw(OP_NORMAL, 3, pend.n, 0);
}
static void rec(int op, int n, const float *a) {
    if (op == OP_COLOR) { memcpy(pend.c, a, sizeof pend.c); pend.mask |= VX_COLOR; return; }
    if (op == OP_TEXCOORD) { memcpy(pend.t, a, sizeof pend.t); pend.mask |= VX_TEX; return; }
    if (op == OP_NORMAL) { memcpy(pend.n, a, sizeof pend.n); pend.mask |= VX_NORMAL; return; }
    if (op == OP_VERTEX) {
        float b[13];
        int k = 0, m = pend.mask & (VX_COLOR | VX_TEX | VX_NORMAL);
        b[k++] = a[0]; b[k++] = a[1]; b[k++] = a[2];
        if (a[3] != 1) { b[k++] = a[3]; m |= VX_W; }
        if (m & VX_COLOR) b[k++] = u32_as_float(pack_rgba(pend.c));
        if (m & VX_TEX) {
            b[k++] = pend.t[0]; b[k++] = pend.t[1];
            if (pend.t[2] != 0 || pend.t[3] != 1) { b[k++] = pend.t[2]; b[k++] = pend.t[3]; m |= VX_TEX4; }
        }
        if (m & VX_NORMAL) { b[k++] = pend.n[0]; b[k++] = pend.n[1]; b[k++] = pend.n[2]; }
        pend.mask = 0;
        rec_raw(OP_VTX, k, b, m);
        return;
    }
    rec_flush_pending();
    rec_raw(op, n, a, 0);
}
/* glEndList: store what is held back and give back the spare room */
static void rec_finish(List *L) {
    rec_flush_pending();
    if (L->cap > L->n + 16) {
        L->cap = L->n;
        L->d = (float *)qb_realloc(L->d, sizeof(float) * (size_t)(L->cap ? L->cap : 1));
    }
}

/* record the command while compiling a list; in GL_COMPILE mode, don't execute it */
#define RECN(op, n, arr) do { if (G.compiling && !G.replay) { rec(op, n, arr); if (G.listmode == GL_COMPILE) return; } } while (0)
#define REC(op, ...) do { float _a[] = { __VA_ARGS__ }; RECN(op, (int)(sizeof _a / sizeof _a[0]), _a); } while (0)
#define REC0(op) RECN(op, 0, NULL)

/* ------------------------------------------------------------------ */
/* vertices and primitives                                            */
/* ------------------------------------------------------------------ */
static void do_lighting(const float *eye, float *col) {
    if (G.nrm_dirty) calc_normal_matrix();
    float n[3];
    for (int r = 0; r < 3; r++) n[r] = G.nrm[r * 3] * G.cn[0] + G.nrm[r * 3 + 1] * G.cn[1] + G.nrm[r * 3 + 2] * G.cn[2];
    float nl = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
    if (nl > 0) { n[0] /= nl; n[1] /= nl; n[2] /= nl; }
    float amb[4], dif[4], spe[4], emi[4];
    memcpy(amb, G.mat.amb, sizeof amb); memcpy(dif, G.mat.dif, sizeof dif);
    memcpy(spe, G.mat.spec, sizeof spe); memcpy(emi, G.mat.emi, sizeof emi);
    if (G.colormat) {
        switch (G.cmmode) {
            case GL_AMBIENT: memcpy(amb, G.cc, sizeof amb); break;
            case GL_DIFFUSE: memcpy(dif, G.cc, sizeof dif); break;
            case GL_SPECULAR: memcpy(spe, G.cc, sizeof spe); break;
            case GL_EMISSION: memcpy(emi, G.cc, sizeof emi); break;
            default: memcpy(amb, G.cc, sizeof amb); memcpy(dif, G.cc, sizeof dif); break;
        }
    }
    float ex = eye[0] / eye[3], ey = eye[1] / eye[3], ez = eye[2] / eye[3];
    float c[3];
    for (int k = 0; k < 3; k++) c[k] = emi[k] + G.lmamb[k] * amb[k];
    for (int i = 0; i < NLIGHTS; i++) {
        if (!G.light_on[i]) continue;
        Light *L = &G.lt[i];
        float lx, ly, lz, att = 1, spot = 1;
        if (L->pos[3] == 0) { lx = L->pos[0]; ly = L->pos[1]; lz = L->pos[2]; }
        else {
            lx = L->pos[0] / L->pos[3] - ex; ly = L->pos[1] / L->pos[3] - ey; lz = L->pos[2] / L->pos[3] - ez;
            float d = sqrtf(lx * lx + ly * ly + lz * lz);
            float a = L->ca + L->la * d + L->qa * d * d;
            att = a > 0 ? 1 / a : 1;
        }
        float ll = sqrtf(lx * lx + ly * ly + lz * lz);
        if (ll > 0) { lx /= ll; ly /= ll; lz /= ll; }
        if (L->scut != 180 && L->pos[3] != 0) {
            float sl = sqrtf(L->sdir[0] * L->sdir[0] + L->sdir[1] * L->sdir[1] + L->sdir[2] * L->sdir[2]);
            float ca = sl > 0 ? -(lx * L->sdir[0] + ly * L->sdir[1] + lz * L->sdir[2]) / sl : 0;
            spot = ca < cosf(L->scut * (float)M_PI / 180) ? 0 : powf(ca > 0 ? ca : 0, L->sexp);
        }
        float ndl = n[0] * lx + n[1] * ly + n[2] * lz;
        if (ndl < 0) ndl = 0;
        for (int k = 0; k < 3; k++) c[k] += att * spot * (L->amb[k] * amb[k] + ndl * L->dif[k] * dif[k]);
        if (ndl > 0 && (spe[0] > 0 || spe[1] > 0 || spe[2] > 0)) {
            float vx = 0, vy = 0, vz = 1;
            if (G.lmlocal) { float vl = sqrtf(ex * ex + ey * ey + ez * ez); if (vl > 0) { vx = -ex / vl; vy = -ey / vl; vz = -ez / vl; } }
            float hx = lx + vx, hy = ly + vy, hz = lz + vz, hl = sqrtf(hx * hx + hy * hy + hz * hz);
            float ndh = hl > 0 ? (n[0] * hx + n[1] * hy + n[2] * hz) / hl : 0;
            if (ndh > 0) {
                float s = G.mat.shin > 0 ? powf(ndh, G.mat.shin) : 1;
                for (int k = 0; k < 3; k++) c[k] += att * spot * s * L->spec[k] * spe[k];
            }
        }
    }
    for (int k = 0; k < 3; k++) col[k] = c[k] < 0 ? 0 : c[k] > 1 ? 1 : c[k];
    col[3] = dif[3] < 0 ? 0 : dif[3] > 1 ? 1 : dif[3];
}

static void assemble(const CV *v) {
    int n = G.pcount;
    CV *r = G.pring;
    switch (G.prim) {
        case GL_POINTS: draw_point(v); break;
        case GL_LINES: if (n & 1) draw_line(&r[(n - 1) & 3], v); break;
        case GL_LINE_STRIP: case GL_LINE_LOOP:
            if (n == 0) G.pv0 = *v; else draw_line(&r[(n - 1) & 3], v);
            break;
        case GL_TRIANGLES: if (n % 3 == 2) draw_tri(&r[(n - 2) & 3], &r[(n - 1) & 3], v, v); break;
        case GL_TRIANGLE_STRIP:
            if (n >= 2) {
                if (n & 1) draw_tri(&r[(n - 1) & 3], &r[(n - 2) & 3], v, v);
                else draw_tri(&r[(n - 2) & 3], &r[(n - 1) & 3], v, v);
            }
            break;
        case GL_TRIANGLE_FAN: case GL_POLYGON:
            if (n == 0) G.pv0 = *v;
            else if (n >= 2) draw_tri(&G.pv0, &r[(n - 1) & 3], v, G.prim == GL_POLYGON ? &G.pv0 : v);
            break;
        case GL_QUADS:
            if (n % 4 == 3) {
                const CV *q0 = &r[(n - 3) & 3], *q1 = &r[(n - 2) & 3], *q2 = &r[(n - 1) & 3];
                draw_tri(q0, q1, q2, v);
                draw_tri(q0, q2, v, v);
            }
            break;
        case GL_QUAD_STRIP:
            if (n >= 3 && (n & 1)) {
                const CV *q0 = &r[(n - 3) & 3], *q1 = &r[(n - 2) & 3], *q3 = &r[(n - 1) & 3];
                draw_tri(q0, q1, v, v);
                draw_tri(q0, v, q3, v);
            }
            break;
    }
    r[n & 3] = *v;
    G.pcount = n + 1;
}

static void do_vertex(float x, float y, float z, float w) {
    REC(OP_VERTEX, x, y, z, w);
    if (!G.inbegin) return;
    const float *m = mv()->m;
    float e[4];
    for (int k = 0; k < 4; k++) e[k] = m[k] * x + m[4 + k] * y + m[8 + k] * z + m[12 + k] * w;
    const float *p = proj()->m;
    CV v;
    v.x = p[0] * e[0] + p[4] * e[1] + p[8] * e[2] + p[12] * e[3];
    v.y = p[1] * e[0] + p[5] * e[1] + p[9] * e[2] + p[13] * e[3];
    v.z = p[2] * e[0] + p[6] * e[1] + p[10] * e[2] + p[14] * e[3];
    v.w = p[3] * e[0] + p[7] * e[1] + p[11] * e[2] + p[15] * e[3];
    if (G.lighting) do_lighting(e, v.c);
    else memcpy(v.c, G.cc, sizeof v.c);
    const Mat *T = texm();
    if (mat_is_ident(T)) {
        float q = G.ctex[3] != 0 ? G.ctex[3] : 1;
        v.s = G.ctex[0] / q; v.t = G.ctex[1] / q;
    } else {
        const float *t = T->m;
        float s = t[0] * G.ctex[0] + t[4] * G.ctex[1] + t[8] * G.ctex[2] + t[12] * G.ctex[3];
        float tt = t[1] * G.ctex[0] + t[5] * G.ctex[1] + t[9] * G.ctex[2] + t[13] * G.ctex[3];
        float q = t[3] * G.ctex[0] + t[7] * G.ctex[1] + t[11] * G.ctex[2] + t[15] * G.ctex[3];
        if (q == 0) q = 1;
        v.s = s / q; v.t = tt / q;
    }
    v.f = e[3] != 0 ? fabsf(e[2] / e[3]) : 0;
    assemble(&v);
}

static void do_color(float r, float g, float b, float a) {
    REC(OP_COLOR, r, g, b, a);
    G.cc[0] = r; G.cc[1] = g; G.cc[2] = b; G.cc[3] = a;
}

static void do_texcoord(float s, float t, float r, float q) {
    REC(OP_TEXCOORD, s, t, r, q);
    G.ctex[0] = s; G.ctex[1] = t; G.ctex[2] = r; G.ctex[3] = q;
}

static void do_normal(float x, float y, float z) {
    REC(OP_NORMAL, x, y, z);
    G.cn[0] = x; G.cn[1] = y; G.cn[2] = z;
}

static void do_begin(int mode) {
    REC(OP_BEGIN, (float)mode);
    if (G.inbegin) { seterr(GL_INVALID_OPERATION); return; }
    if (mode < GL_POINTS || mode > GL_POLYGON) { seterr(GL_INVALID_ENUM); return; }
    fb_begin();
    G.prim = mode; G.inbegin = 1; G.pcount = 0;
}

static void do_end(void) {
    REC0(OP_END);
    if (!G.inbegin) { seterr(GL_INVALID_OPERATION); return; }
    if (G.prim == GL_LINE_LOOP && G.pcount > 1) draw_line(&G.pring[(G.pcount - 1) & 3], &G.pv0);
    G.inbegin = 0;
}

/* ------------------------------------------------------------------ */
/* matrices                                                           */
/* ------------------------------------------------------------------ */
static void mat_changed(void) { if (G.mm == 0) G.nrm_dirty = 1; }

static void do_matrixmode(int m) {
    REC(OP_MATRIXMODE, (float)m);
    if (m == GL_MODELVIEW) G.mm = 0;
    else if (m == GL_PROJECTION) G.mm = 1;
    else if (m == GL_TEXTURE) G.mm = 2;
    else seterr(GL_INVALID_ENUM);
}

static void do_loadident(void) { REC0(OP_LOADIDENT); mat_ident(curmat()); mat_changed(); }

static void do_loadmat(const float *m) {
    RECN(OP_LOADMAT, 16, m);
    memcpy(curmat()->m, m, sizeof(float) * 16);
    mat_changed();
}

static void do_multmat(const float *m) {
    RECN(OP_MULTMAT, 16, m);
    Mat b;
    memcpy(b.m, m, sizeof b.m);
    mat_mul(curmat(), curmat(), &b);
    mat_changed();
}

static void do_push(void) {
    REC0(OP_PUSH);
    if (G.sp[G.mm] + 1 >= MAXSTACK) { seterr(GL_STACK_OVERFLOW); return; }
    G.stk[G.mm][G.sp[G.mm] + 1] = G.stk[G.mm][G.sp[G.mm]];
    G.sp[G.mm]++;
}

static void do_pop(void) {
    REC0(OP_POP);
    if (G.sp[G.mm] == 0) { seterr(GL_STACK_UNDERFLOW); return; }
    G.sp[G.mm]--;
    mat_changed();
}

static void mult_translate(float x, float y, float z) {
    float m[16] = { 1,0,0,0, 0,1,0,0, 0,0,1,0, x,y,z,1 };
    do_multmat(m);
}

static void mult_scale(float x, float y, float z) {
    float m[16] = { x,0,0,0, 0,y,0,0, 0,0,z,0, 0,0,0,1 };
    do_multmat(m);
}

static void mult_rotate(float ang, float x, float y, float z) {
    float l = sqrtf(x * x + y * y + z * z);
    if (l == 0) return;
    x /= l; y /= l; z /= l;
    float a = ang * (float)M_PI / 180, c = cosf(a), s = sinf(a), t = 1 - c;
    float m[16] = {
        x * x * t + c,     y * x * t + z * s, x * z * t - y * s, 0,
        x * y * t - z * s, y * y * t + c,     y * z * t + x * s, 0,
        x * z * t + y * s, y * z * t - x * s, z * z * t + c,     0,
        0, 0, 0, 1 };
    do_multmat(m);
}

static void mult_frustum(double l, double r, double b, double t, double n, double f) {
    if (n <= 0 || f <= 0 || l == r || b == t || n == f) { seterr(GL_INVALID_VALUE); return; }
    float m[16] = { (float)(2 * n / (r - l)), 0, 0, 0,
                    0, (float)(2 * n / (t - b)), 0, 0,
                    (float)((r + l) / (r - l)), (float)((t + b) / (t - b)), (float)(-(f + n) / (f - n)), -1,
                    0, 0, (float)(-2 * f * n / (f - n)), 0 };
    do_multmat(m);
}

static void mult_ortho(double l, double r, double b, double t, double n, double f) {
    if (l == r || b == t || n == f) { seterr(GL_INVALID_VALUE); return; }
    float m[16] = { (float)(2 / (r - l)), 0, 0, 0,
                    0, (float)(2 / (t - b)), 0, 0,
                    0, 0, (float)(-2 / (f - n)), 0,
                    (float)(-(r + l) / (r - l)), (float)(-(t + b) / (t - b)), (float)(-(f + n) / (f - n)), 1 };
    do_multmat(m);
}

static void mult_lookat(double ex, double ey, double ez, double cx, double cy, double cz, double ux, double uy, double uz) {
    double fx = cx - ex, fy = cy - ey, fz = cz - ez, fl = sqrt(fx * fx + fy * fy + fz * fz);
    if (fl == 0) return;
    fx /= fl; fy /= fl; fz /= fl;
    double sx = fy * uz - fz * uy, sy = fz * ux - fx * uz, sz = fx * uy - fy * ux, sl = sqrt(sx * sx + sy * sy + sz * sz);
    if (sl == 0) return;
    sx /= sl; sy /= sl; sz /= sl;
    double vx = sy * fz - sz * fy, vy = sz * fx - sx * fz, vz = sx * fy - sy * fx;
    float m[16] = { (float)sx, (float)vx, (float)-fx, 0, (float)sy, (float)vy, (float)-fy, 0,
                    (float)sz, (float)vz, (float)-fz, 0, 0, 0, 0, 1 };
    do_multmat(m);
    mult_translate((float)-ex, (float)-ey, (float)-ez);
}

/* ------------------------------------------------------------------ */
/* state                                                              */
/* ------------------------------------------------------------------ */
static int *cap_flag(int cap) {
    switch (cap) {
        case GL_TEXTURE_2D: return &G.tex2d;
        case GL_DEPTH_TEST: return &G.depth;
        case GL_CULL_FACE: return &G.cull;
        case GL_BLEND: return &G.blend;
        case GL_ALPHA_TEST: return &G.alphat;
        case GL_FOG: return &G.fog;
        case GL_SCISSOR_TEST: return &G.scissor;
        case GL_LIGHTING: return &G.lighting;
        case GL_COLOR_MATERIAL: return &G.colormat;
        case GL_DITHER: return &G.dither;
        case GL_POLYGON_OFFSET_FILL: return &G.polyoff;
        case GL_NORMALIZE: case GL_RESCALE_NORMAL: return &G.normalize;
    }
    if (cap >= GL_LIGHT0 && cap < GL_LIGHT0 + NLIGHTS) return &G.light_on[cap - GL_LIGHT0];
    return NULL;
}

static int cap_ignored(int cap) {
    switch (cap) {
        case GL_POINT_SMOOTH: case GL_LINE_SMOOTH: case GL_LINE_STIPPLE: case GL_POLYGON_SMOOTH:
        case GL_TEXTURE_1D: case GL_STENCIL_TEST: case GL_COLOR_LOGIC_OP: case 0xB42 /* POLYGON_STIPPLE */:
        case 0x2A01 /* POLYGON_OFFSET_LINE */: case 0x2A02 /* POLYGON_OFFSET_POINT */: case 0xC60: case 0xC61: /* TEXTURE_GEN_S/T */
        case 0x809D /* MULTISAMPLE */: case 0x8C3E:
            return 1;
    }
    return cap >= GL_CLIP_PLANE0 && cap < GL_CLIP_PLANE0 + 6;
}

static void do_enable(int cap, int on) {
    if (on) REC(OP_ENABLE, (float)cap); else REC(OP_DISABLE, (float)cap);
    int *f = cap_flag(cap);
    if (f) *f = on;
    else if (!cap_ignored(cap)) seterr(GL_INVALID_ENUM);
}

static void do_light(int light, int pname, const float *v) {
    REC(OP_LIGHT, (float)light, (float)pname, v[0], v[1], v[2], v[3]);
    int i = light - GL_LIGHT0;
    if (i < 0 || i >= NLIGHTS) { seterr(GL_INVALID_ENUM); return; }
    Light *L = &G.lt[i];
    const float *m = mv()->m;
    switch (pname) {
        case GL_AMBIENT: memcpy(L->amb, v, sizeof L->amb); break;
        case GL_DIFFUSE: memcpy(L->dif, v, sizeof L->dif); break;
        case GL_SPECULAR: memcpy(L->spec, v, sizeof L->spec); break;
        case GL_POSITION:
            for (int k = 0; k < 4; k++) L->pos[k] = m[k] * v[0] + m[4 + k] * v[1] + m[8 + k] * v[2] + m[12 + k] * v[3];
            break;
        case GL_SPOT_DIRECTION:
            for (int k = 0; k < 3; k++) L->sdir[k] = m[k] * v[0] + m[4 + k] * v[1] + m[8 + k] * v[2];
            break;
        case GL_SPOT_EXPONENT: L->sexp = v[0]; break;
        case GL_SPOT_CUTOFF: L->scut = v[0]; break;
        case GL_CONSTANT_ATTENUATION: L->ca = v[0]; break;
        case GL_LINEAR_ATTENUATION: L->la = v[0]; break;
        case GL_QUADRATIC_ATTENUATION: L->qa = v[0]; break;
        default: seterr(GL_INVALID_ENUM);
    }
}

static void do_material(int face, int pname, const float *v) {
    REC(OP_MATERIAL, (float)face, (float)pname, v[0], v[1], v[2], v[3]);
    (void)face;   /* one material for both faces */
    Material *M = &G.mat;
    switch (pname) {
        case GL_AMBIENT: memcpy(M->amb, v, sizeof M->amb); break;
        case GL_DIFFUSE: memcpy(M->dif, v, sizeof M->dif); break;
        case GL_SPECULAR: memcpy(M->spec, v, sizeof M->spec); break;
        case GL_EMISSION: memcpy(M->emi, v, sizeof M->emi); break;
        case GL_SHININESS: M->shin = v[0]; break;
        case GL_AMBIENT_AND_DIFFUSE: memcpy(M->amb, v, sizeof M->amb); memcpy(M->dif, v, sizeof M->dif); break;
        default: seterr(GL_INVALID_ENUM);
    }
}

static void do_lightmodel(int pname, const float *v) {
    REC(OP_LIGHTMODEL, (float)pname, v[0], v[1], v[2], v[3]);
    switch (pname) {
        case GL_LIGHT_MODEL_AMBIENT: memcpy(G.lmamb, v, sizeof G.lmamb); break;
        case GL_LIGHT_MODEL_LOCAL_VIEWER: G.lmlocal = v[0] != 0; break;
        case GL_LIGHT_MODEL_TWO_SIDE: G.lmtwo = v[0] != 0; break;
        default: seterr(GL_INVALID_ENUM);
    }
}

static void do_fog(int pname, const float *v) {
    REC(OP_FOG, (float)pname, v[0], v[1], v[2], v[3]);
    switch (pname) {
        case GL_FOG_MODE: G.fogmode = (int)v[0]; break;
        case GL_FOG_DENSITY: G.fogdens = v[0]; break;
        case GL_FOG_START: G.fogstart = v[0]; break;
        case GL_FOG_END: G.fogend = v[0]; break;
        case GL_FOG_COLOR: memcpy(G.fogc, v, sizeof G.fogc); break;
        case GL_FOG_INDEX: case 0xC54 /* FOG_HINT */: break;
        default: seterr(GL_INVALID_ENUM);
    }
}

static void do_texparam(int pname, int val) {
    REC(OP_TEXPARAM, (float)pname, (float)val);
    if (G.bound < 0 || G.bound >= G.ntex) return;
    Tex *T = &G.tex[G.bound];
    switch (pname) {
        case GL_TEXTURE_MIN_FILTER: T->minf = val; break;
        case GL_TEXTURE_MAG_FILTER: T->magf = val; break;
        case GL_TEXTURE_WRAP_S: T->wraps = val == GL_REPEAT ? GL_REPEAT : GL_CLAMP; break;
        case GL_TEXTURE_WRAP_T: T->wrapt = val == GL_REPEAT ? GL_REPEAT : GL_CLAMP; break;
        case 0x813C: case 0x813D: case 0x813A: case 0x813B: case 0x8191: case 0x84FE: break;   /* levels, LOD, GENERATE_MIPMAP, anisotropy */
        default: seterr(GL_INVALID_ENUM);
    }
}

static void do_texenv(int pname, const float *v) {
    REC(OP_TEXENV, (float)pname, v[0], v[1], v[2], v[3]);
    if (pname == GL_TEXTURE_ENV_MODE) G.envmode = (int)v[0];
    else if (pname == GL_TEXTURE_ENV_COLOR) memcpy(G.envc, v, sizeof G.envc);
    else seterr(GL_INVALID_ENUM);
}

static void tex_ensure(int id) {
    if (id < G.ntex) return;
    int n = id + 16;
    G.tex = (Tex *)qb_realloc(G.tex, sizeof(Tex) * (size_t)n);
    memset(&G.tex[G.ntex], 0, sizeof(Tex) * (size_t)(n - G.ntex));
    G.ntex = n;
}

static void tex_init(Tex *T) {
    free(T->p);
    memset(T, 0, sizeof *T);
    T->minf = GL_NEAREST_MIPMAP_LINEAR; T->magf = GL_LINEAR; T->wraps = T->wrapt = GL_REPEAT;
    T->base = GL_RGBA;
    T->alive = 1;
}

static void do_bindtex(int id) {
    REC(OP_BINDTEX, (float)id);
    if (id < 0) { seterr(GL_INVALID_VALUE); return; }
    tex_ensure(id);
    if (!G.tex[id].alive) tex_init(&G.tex[id]);
    G.bound = id;
}

static void list_call(int id, int depth);

static void list_replay(List *L, int depth) {
    G.replay++;
    float *d = L->d;
    int n = L->n;
    for (int i = 0; i < n;) {
        int h = (int)d[i], op = h & 255, k = (h >> 8) & 255;
        float *a = d + i + 1;
        i += 1 + k;
        switch (op) {
            case OP_VTX: {
                int m = h >> 16, j = 3;
                float w = 1;
                if (m & VX_W) w = a[j++];
                if (m & VX_COLOR) {
                    uint32_t u = float_as_u32(a + j++);
                    for (int c = 0; c < 4; c++) G.cc[c] = ((u >> (8 * c)) & 255) / 255.0f;
                }
                if (m & VX_TEX) {
                    G.ctex[0] = a[j++]; G.ctex[1] = a[j++];
                    if (m & VX_TEX4) { G.ctex[2] = a[j++]; G.ctex[3] = a[j++]; } else { G.ctex[2] = 0; G.ctex[3] = 1; }
                }
                if (m & VX_NORMAL) { G.cn[0] = a[j++]; G.cn[1] = a[j++]; G.cn[2] = a[j++]; }
                do_vertex(a[0], a[1], a[2], w);
                break;
            }
            case OP_VERTEX: do_vertex(a[0], a[1], a[2], a[3]); break;
            case OP_COLOR: do_color(a[0], a[1], a[2], a[3]); break;
            case OP_TEXCOORD: do_texcoord(a[0], a[1], a[2], a[3]); break;
            case OP_NORMAL: do_normal(a[0], a[1], a[2]); break;
            case OP_BEGIN: do_begin((int)a[0]); break;
            case OP_END: do_end(); break;
            case OP_ENABLE: do_enable((int)a[0], 1); break;
            case OP_DISABLE: do_enable((int)a[0], 0); break;
            case OP_MATRIXMODE: do_matrixmode((int)a[0]); break;
            case OP_LOADIDENT: do_loadident(); break;
            case OP_LOADMAT: do_loadmat(a); break;
            case OP_MULTMAT: do_multmat(a); break;
            case OP_PUSH: do_push(); break;
            case OP_POP: do_pop(); break;
            case OP_BINDTEX: do_bindtex((int)a[0]); break;
            case OP_TEXPARAM: do_texparam((int)a[0], (int)a[1]); break;
            case OP_TEXENV: do_texenv((int)a[0], a + 1); break;
            case OP_BLENDFUNC: G.srcf = (int)a[0]; G.dstf = (int)a[1]; break;
            case OP_ALPHAFUNC: G.alphafunc = (int)a[0]; G.alpharef = a[1]; break;
            case OP_DEPTHFUNC: G.depthfunc = (int)a[0]; break;
            case OP_DEPTHMASK: G.depthmask = a[0] != 0; break;
            case OP_COLORMASK: for (int c = 0; c < 4; c++) G.cmask[c] = a[c] != 0; break;
            case OP_CULLFACE: G.cullface = (int)a[0]; break;
            case OP_FRONTFACE: G.frontface = (int)a[0]; break;
            case OP_SHADEMODEL: G.shade = (int)a[0]; break;
            case OP_FOG: do_fog((int)a[0], a + 1); break;
            case OP_LIGHT: do_light((int)a[0], (int)a[1], a + 2); break;
            case OP_MATERIAL: do_material((int)a[0], (int)a[1], a + 2); break;
            case OP_LIGHTMODEL: do_lightmodel((int)a[0], a + 1); break;
            case OP_COLORMATERIAL: G.cmface = (int)a[0]; G.cmmode = (int)a[1]; break;
            case OP_POLYOFFSET: G.pofactor = a[0]; G.pounits = a[1]; break;
            case OP_CLEAR: do_clear_now((int)a[0]); break;
            case OP_CLEARCOLOR: memcpy(G.clearc, a, sizeof G.clearc); break;
            case OP_CLEARDEPTH: G.cleard = a[0]; break;
            case OP_CALLLIST: list_call((int)a[0], depth + 1); break;
            case OP_LINEWIDTH: G.linewidth = a[0]; break;
            case OP_POINTSIZE: G.pointsize = a[0]; break;
            case OP_SCISSOR: G.sx = (int)a[0]; G.sy = (int)a[1]; G.sw = (int)a[2]; G.sh = (int)a[3]; break;
            case OP_VIEWPORT: G.vx = (int)a[0]; G.vy = (int)a[1]; G.vw = (int)a[2]; G.vh = (int)a[3]; G.vp_set = 1; break;
            case OP_BLENDCOLOR: memcpy(G.bcolor, a, sizeof G.bcolor); break;
            case OP_DEPTHRANGE: G.dn = a[0]; G.df = a[1]; break;
            case OP_POLYMODE:
                if ((int)a[0] != GL_BACK) G.polymode[0] = (int)a[1];
                if ((int)a[0] != GL_FRONT) G.polymode[1] = (int)a[1];
                break;
        }
    }
    G.replay--;
}

static void list_call(int id, int depth) {
    if (depth > 64) return;
    if (id <= 0 || id >= G.nlists || !G.lists[id].alive) return;
    if (id == G.compiling) return;
    list_replay(&G.lists[id], depth);
}

/* ------------------------------------------------------------------ */
/* textures: pixel transfer                                           */
/* ------------------------------------------------------------------ */
uint8_t (*gfx_palette_rgb(void))[3];   /* screen.c: the current palette (6-bit DAC values) */

static int fmt_ncomp(int f) {
    switch (f) {
        case GL_RGBA: case GL_BGRA: return 4;
        case GL_RGB: case GL_BGR: return 3;
        case GL_LUMINANCE_ALPHA: return 2;
        case GL_COLOR_INDEX: case GL_LUMINANCE: case GL_ALPHA: case GL_RED: case GL_GREEN: case GL_BLUE: return 1;
    }
    return 0;
}

static int base_format(int ifmt) {
    switch (ifmt) {
        case 1: case GL_LUMINANCE: return GL_LUMINANCE;
        case 2: case GL_LUMINANCE_ALPHA: return GL_LUMINANCE_ALPHA;
        case 3: case GL_RGB: return GL_RGB;
        case 4: case GL_RGBA: return GL_RGBA;
        case GL_ALPHA: return GL_ALPHA;
        case GL_INTENSITY: return GL_INTENSITY;
    }
    if (ifmt >= 0x803B && ifmt <= 0x803E) return GL_ALPHA;
    if (ifmt >= 0x803F && ifmt <= 0x8042) return GL_LUMINANCE;
    if (ifmt >= 0x8043 && ifmt <= 0x8048) return GL_LUMINANCE_ALPHA;
    if (ifmt >= 0x804A && ifmt <= 0x804D) return GL_INTENSITY;
    if (ifmt >= 0x804F && ifmt <= 0x8054) return GL_RGB;
    if (ifmt >= 0x8055 && ifmt <= 0x805B) return GL_RGBA;
    return 0;
}

static uint32_t to_base(int base, int r, int g, int b, int a) {
    switch (base) {
        case GL_LUMINANCE: g = b = r; a = 255; break;
        case GL_LUMINANCE_ALPHA: g = b = r; break;
        case GL_INTENSITY: g = b = a = r; break;
        case GL_ALPHA: r = g = b = 255; break;
        case GL_RGB: a = 255; break;
    }
    return (uint32_t)r | ((uint32_t)g << 8) | ((uint32_t)b << 16) | ((uint32_t)a << 24);
}

static int comp255(double v, int type) {
    switch (type) {
        case GL_FLOAT: case GL_DOUBLE: v *= 255; break;
        case GL_SHORT: v = v * 255 / 32767; break;
        case GL_UNSIGNED_SHORT: if (v < 0) v += 65536; v = v * 255 / 65535; break;
        case GL_INT: v = v * 255 / 2147483647.0; break;
        case GL_UNSIGNED_INT: if (v < 0) v += 4294967296.0; v = v * 255 / 4294967295.0; break;
        case GL_BYTE: v = v * 255 / 127; break;
    }
    int i = (int)(v + 0.5);
    return i < 0 ? 0 : i > 255 ? 255 : i;
}

static void index_rgba(int idx, int *o) {
    idx &= 255;
    for (int k = 0; k < 4; k++) {
        if (G.pmapn[k] > 0) {
            float m = G.pmap[k][idx % G.pmapn[k]];
            o[k] = (int)((m < 0 ? 0 : m > 1 ? 1 : m) * 255 + 0.5f);
        } else o[k] = k < 3 ? G.prgb[idx][k] : 255;
    }
}

/* source pixels -> RGBA in the base format; p NULL (a number instead of an array): zeros */
static void unpack(GLPtr *p, int w, int h, int format, int type, int base, uint32_t *out) {
    int nc = fmt_ncomp(format);
    if (!nc) { seterr(GL_INVALID_ENUM); nc = 4; }
    pal_update(gfx_palette_rgb());
    int bytes = is_bytetype(type);
    long row = (long)w * nc;
    if (bytes && G.unpack > 1) row = (row + G.unpack - 1) / G.unpack * G.unpack;
    long b0 = p->a ? ptr_boff(p) : 0;
    int nul = !p->a && !p->v;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            int c[4] = { 0, 0, 0, 255 };
            int s[4] = { 0, 0, 0, 0 };
            if (!nul) {
                for (int k = 0; k < nc; k++) {
                    if (bytes) { int b = ptr_byte(p, b0, y * row + (long)x * nc + k); s[k] = type == GL_BYTE ? comp255((int8_t)b, GL_BYTE) : b; }
                    else s[k] = format == GL_COLOR_INDEX ? (int)ptr_num(p, ((long)y * w + x) * nc + k)
                                                         : comp255(ptr_num(p, ((long)y * w + x) * nc + k), type);
                }
            }
            switch (format) {
                case GL_RGBA: c[0] = s[0]; c[1] = s[1]; c[2] = s[2]; c[3] = s[3]; break;
                case GL_BGRA: c[0] = s[2]; c[1] = s[1]; c[2] = s[0]; c[3] = s[3]; break;
                case GL_RGB: c[0] = s[0]; c[1] = s[1]; c[2] = s[2]; break;
                case GL_BGR: c[0] = s[2]; c[1] = s[1]; c[2] = s[0]; break;
                case GL_LUMINANCE: c[0] = c[1] = c[2] = s[0]; break;
                case GL_LUMINANCE_ALPHA: c[0] = c[1] = c[2] = s[0]; c[3] = s[1]; break;
                case GL_ALPHA: c[0] = c[1] = c[2] = 0; c[3] = s[0]; break;
                case GL_RED: c[0] = s[0]; break;
                case GL_GREEN: c[1] = s[0]; break;
                case GL_BLUE: c[2] = s[0]; break;
                case GL_COLOR_INDEX: if (!nul) index_rgba(s[0], c); else c[3] = 0; break;
            }
            if (nul) { c[0] = c[1] = c[2] = 0; c[3] = 0; }
            out[(long)y * w + x] = to_base(base, c[0], c[1], c[2], c[3]);
        }
}

static Tex *bound_tex(int target) {
    if (target != GL_TEXTURE_2D) { seterr(GL_INVALID_ENUM); return NULL; }
    tex_ensure(G.bound);
    if (!G.tex[G.bound].alive) tex_init(&G.tex[G.bound]);
    return &G.tex[G.bound];
}

static void tex_alloc(Tex *T, int w, int h, int base) {
    free(T->p);
    T->p = (uint32_t *)qb_alloc(sizeof(uint32_t) * (size_t)w * (size_t)h);
    T->w = w; T->h = h; T->base = base;
    T->pow2 = (w & (w - 1)) == 0 && (h & (h - 1)) == 0;
    T->wmask = w - 1; T->hmask = h - 1;
}

static void tex_image(int target, int level, int ifmt, int w, int h, int format, int type, GLPtr *p) {
    Tex *T = bound_tex(target);
    if (!T) return;
    if (level != 0) return;   /* mipmap levels are accepted and ignored: the base level is always used */
    int base = base_format(ifmt);
    if (!base) { seterr(GL_INVALID_VALUE); return; }
    if (w <= 0 || h <= 0 || w > 4096 || h > 4096) { seterr(GL_INVALID_VALUE); return; }
    tex_alloc(T, w, h, base);
    unpack(p, w, h, format, type, base, T->p);
}

static void tex_subimage(int target, int level, int xo, int yo, int w, int h, int format, int type, GLPtr *p) {
    Tex *T = bound_tex(target);
    if (!T || level != 0) return;
    if (!T->p || xo < 0 || yo < 0 || xo + w > T->w || yo + h > T->h || w < 0 || h < 0) { seterr(GL_INVALID_VALUE); return; }
    uint32_t *tmp = (uint32_t *)qb_alloc(sizeof(uint32_t) * (size_t)(w ? w : 1) * (size_t)(h ? h : 1));
    unpack(p, w, h, format, type, T->base, tmp);
    for (int y = 0; y < h; y++) memcpy(T->p + (long)(yo + y) * T->w + xo, tmp + (long)y * w, sizeof(uint32_t) * (size_t)w);
    free(tmp);
}

/* framebuffer pixel at window coordinates (origin bottom-left) as RGBA */
static uint32_t fb_rgba(int x, int y, int base) {
    if (x < 0 || y < 0 || x >= G.fbw || y >= G.fbh) return to_base(base, 0, 0, 0, 0);
    int c[4];
    index_rgba(G.fb[(long)(G.fbh - 1 - y) * G.fbw + x], c);
    if (G.pmapn[0] == 0 && G.pmapn[1] == 0 && G.pmapn[2] == 0) { /* palette colors */ }
    return to_base(base, c[0], c[1], c[2], c[3]);
}

static void tex_copy(int target, int level, int ifmt, int x, int y, int w, int h) {
    Tex *T = bound_tex(target);
    if (!T || level != 0) return;
    int base = base_format(ifmt);
    if (!base || w <= 0 || h <= 0) { seterr(GL_INVALID_VALUE); return; }
    fb_begin();
    tex_alloc(T, w, h, base);
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) T->p[(long)j * w + i] = fb_rgba(x + i, y + j, base);
}

static void tex_copysub(int target, int level, int xo, int yo, int x, int y, int w, int h) {
    Tex *T = bound_tex(target);
    if (!T || level != 0) return;
    if (!T->p || xo < 0 || yo < 0 || xo + w > T->w || yo + h > T->h) { seterr(GL_INVALID_VALUE); return; }
    fb_begin();
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) T->p[(long)(yo + j) * T->w + xo + i] = fb_rgba(x + i, y + j, T->base);
}

static void read_pixels(int x, int y, int w, int h, int format, int type, GLPtr *p) {
    fb_begin();
    int nc = fmt_ncomp(format);
    if (!nc) { seterr(GL_INVALID_ENUM); return; }
    int bytes = is_bytetype(type);
    long row = (long)w * nc;
    if (bytes && G.pack > 1) row = (row + G.pack - 1) / G.pack * G.pack;
    long b0 = p->a ? ptr_boff(p) : 0;
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) {
            int wx = x + i, wy = y + j, idx = 0, c[4] = { 0, 0, 0, 255 };
            if (wx >= 0 && wy >= 0 && wx < G.fbw && wy < G.fbh) {
                idx = G.fb[(long)(G.fbh - 1 - wy) * G.fbw + wx];
                c[0] = G.prgb[idx][0]; c[1] = G.prgb[idx][1]; c[2] = G.prgb[idx][2];
            }
            int s[4];
            switch (format) {
                case GL_BGRA: s[0] = c[2]; s[1] = c[1]; s[2] = c[0]; s[3] = 255; break;
                case GL_BGR: s[0] = c[2]; s[1] = c[1]; s[2] = c[0]; break;
                case GL_COLOR_INDEX: s[0] = idx; break;
                case GL_LUMINANCE: s[0] = (c[0] * 299 + c[1] * 587 + c[2] * 114) / 1000; break;
                case GL_ALPHA: s[0] = 255; break;
                case GL_LUMINANCE_ALPHA: s[0] = (c[0] * 299 + c[1] * 587 + c[2] * 114) / 1000; s[1] = 255; break;
                case GL_RED: s[0] = c[0]; break;
                case GL_GREEN: s[0] = c[1]; break;
                case GL_BLUE: s[0] = c[2]; break;
                default: s[0] = c[0]; s[1] = c[1]; s[2] = c[2]; s[3] = 255;
            }
            for (int k = 0; k < nc; k++) {
                if (bytes) {
                    if (!p->a) rt_error(5);
                    long b = b0 + j * row + (long)i * nc + k;
                    if (b >= (long)p->a->count * arr_elemsize(p->a)) rt_error(9);
                    mem_array_setbyte(p->a, b, s[k]);
                } else {
                    double v = format == GL_COLOR_INDEX ? s[k] : s[k] / 255.0;
                    ptr_write(p, ((long)j * w + i) * nc + k, v);
                }
            }
        }
}

/* ------------------------------------------------------------------ */
/* vertex arrays                                                      */
/* ------------------------------------------------------------------ */
static void array_element(long i) {
    VArr *va = G.va;
    if (va[1].on) {
        float c[4] = { 0, 0, 0, 1 };
        for (int k = 0; k < va[1].size && k < 4; k++) c[k] = va_comp(&va[1], i, k, va[1].type != GL_FLOAT && va[1].type != GL_DOUBLE);
        do_color(c[0], c[1], c[2], c[3]);
    }
    if (va[2].on) {
        float t[4] = { 0, 0, 0, 1 };
        for (int k = 0; k < va[2].size && k < 4; k++) t[k] = va_comp(&va[2], i, k, 0);
        do_texcoord(t[0], t[1], t[2], t[3]);
    }
    if (va[3].on) {
        float n[3];
        for (int k = 0; k < 3; k++) n[k] = va_comp(&va[3], i, k, va[3].type != GL_FLOAT && va[3].type != GL_DOUBLE);
        do_normal(n[0], n[1], n[2]);
    }
    if (va[0].on) {
        float v[4] = { 0, 0, 0, 1 };
        for (int k = 0; k < va[0].size && k < 4; k++) v[k] = va_comp(&va[0], i, k, 0);
        do_vertex(v[0], v[1], v[2], v[3]);
    }
}

static void set_pointer(int which, int size, int type, int stride, GLPtr *p) {
    if (size < 1 || size > 4 || stride < 0) { seterr(GL_INVALID_VALUE); return; }
    if (!p->a && !p->v) { seterr(GL_INVALID_VALUE); return; }
    VArr *va = &G.va[which];
    va->size = size; va->type = type; va->stride = stride; va->p = *p;
}

static int client_index(int cap) {
    switch (cap) {
        case GL_VERTEX_ARRAY: return 0;
        case GL_COLOR_ARRAY: return 1;
        case GL_TEXTURE_COORD_ARRAY: return 2;
        case GL_NORMAL_ARRAY: return 3;
    }
    return -1;
}

static long index_at(GLPtr *p, int type, long k) {
    if (is_bytetype(type)) return ptr_byte(p, p->a ? ptr_boff(p) : 0, k);
    double d = ptr_num(p, k);
    if (type == GL_UNSIGNED_SHORT && d < 0) d += 65536;
    if (type == GL_UNSIGNED_INT && d < 0) d += 4294967296.0;
    return (long)d;
}

/* ------------------------------------------------------------------ */
/* queries                                                            */
/* ------------------------------------------------------------------ */
static int get_values(int pname, double *o) {
    switch (pname) {
        case GL_MODELVIEW_MATRIX: for (int i = 0; i < 16; i++) o[i] = mv()->m[i]; return 16;
        case GL_PROJECTION_MATRIX: for (int i = 0; i < 16; i++) o[i] = proj()->m[i]; return 16;
        case GL_TEXTURE_MATRIX: for (int i = 0; i < 16; i++) o[i] = texm()->m[i]; return 16;
        case GL_VIEWPORT: o[0] = G.vx; o[1] = G.vy; o[2] = G.vw; o[3] = G.vh; return 4;
        case GL_SCISSOR_BOX: o[0] = G.sx; o[1] = G.sy; o[2] = G.sw; o[3] = G.sh; return 4;
        case GL_CURRENT_COLOR: for (int i = 0; i < 4; i++) o[i] = G.cc[i]; return 4;
        case GL_CURRENT_TEXTURE_COORDS: for (int i = 0; i < 4; i++) o[i] = G.ctex[i]; return 4;
        case GL_CURRENT_NORMAL: for (int i = 0; i < 3; i++) o[i] = G.cn[i]; return 3;
        case GL_COLOR_CLEAR_VALUE: for (int i = 0; i < 4; i++) o[i] = G.clearc[i]; return 4;
        case GL_FOG_COLOR: for (int i = 0; i < 4; i++) o[i] = G.fogc[i]; return 4;
        case GL_COLOR_WRITEMASK: for (int i = 0; i < 4; i++) o[i] = G.cmask[i]; return 4;
        case GL_DEPTH_RANGE: o[0] = G.dn; o[1] = G.df; return 2;
        case GL_MAX_VIEWPORT_DIMS: o[0] = 4096; o[1] = 4096; return 2;
        case GL_DEPTH_CLEAR_VALUE: o[0] = G.cleard; return 1;
        case GL_DEPTH_FUNC: o[0] = G.depthfunc; return 1;
        case GL_DEPTH_WRITEMASK: o[0] = G.depthmask; return 1;
        case GL_MATRIX_MODE: o[0] = G.mm == 0 ? GL_MODELVIEW : G.mm == 1 ? GL_PROJECTION : GL_TEXTURE; return 1;
        case GL_MODELVIEW_STACK_DEPTH: o[0] = G.sp[0] + 1; return 1;
        case GL_PROJECTION_STACK_DEPTH: o[0] = G.sp[1] + 1; return 1;
        case GL_TEXTURE_STACK_DEPTH: o[0] = G.sp[2] + 1; return 1;
        case GL_MAX_MODELVIEW_STACK_DEPTH: case GL_MAX_PROJECTION_STACK_DEPTH: o[0] = MAXSTACK; return 1;
        case GL_MAX_TEXTURE_SIZE: o[0] = 4096; return 1;
        case GL_MAX_LIGHTS: o[0] = NLIGHTS; return 1;
        case GL_TEXTURE_BINDING_2D: o[0] = G.bound; return 1;
        case GL_LIST_INDEX: o[0] = G.compiling; return 1;
        case GL_LIST_MODE: o[0] = G.compiling ? G.listmode : 0; return 1;
        case 0xB21: o[0] = G.linewidth; return 1;    /* LINE_WIDTH */
        case 0xB11: o[0] = G.pointsize; return 1;    /* POINT_SIZE */
        case 0xB54: o[0] = G.shade; return 1;        /* SHADE_MODEL */
        case 0xB45: o[0] = G.cullface; return 1;     /* CULL_FACE_MODE */
        case 0xB46: o[0] = G.frontface; return 1;    /* FRONT_FACE */
        case 0xBE1: o[0] = G.srcf; return 1;         /* BLEND_SRC */
        case 0xBE0: o[0] = G.dstf; return 1;         /* BLEND_DST */
        case 0xBC1: o[0] = G.alphafunc; return 1;    /* ALPHA_TEST_FUNC */
        case 0xBC2: o[0] = G.alpharef; return 1;     /* ALPHA_TEST_REF */
        case GL_FOG_MODE: o[0] = G.fogmode; return 1;
        case GL_FOG_DENSITY: o[0] = G.fogdens; return 1;
        case GL_FOG_START: o[0] = G.fogstart; return 1;
        case GL_FOG_END: o[0] = G.fogend; return 1;
        case 0xD50: case 0xD52: case 0xD53: case 0xD54: o[0] = 8; return 1;   /* SUBPIXEL_BITS, RED/GREEN/BLUE_BITS */
        case 0xD56: o[0] = 24; return 1;   /* DEPTH_BITS */
    }
    int *f = cap_flag(pname);
    if (f) { o[0] = *f; return 1; }
    if (client_index(pname) >= 0) { o[0] = G.va[client_index(pname)].on; return 1; }
    seterr(GL_INVALID_ENUM);
    return 0;
}

/* ------------------------------------------------------------------ */
/* small state setters (recorded in lists)                            */
/* ------------------------------------------------------------------ */
static void st_blendfunc(int s, int d) { REC(OP_BLENDFUNC, (float)s, (float)d); G.srcf = s; G.dstf = d; }
static void st_alphafunc(int f, float r) { REC(OP_ALPHAFUNC, (float)f, r); G.alphafunc = f; G.alpharef = r < 0 ? 0 : r > 1 ? 1 : r; }
static void st_depthfunc(int f) { REC(OP_DEPTHFUNC, (float)f); G.depthfunc = f; }
static void st_depthmask(int m) { REC(OP_DEPTHMASK, (float)m); G.depthmask = m != 0; }
static void st_colormask(int r, int g, int b, int a) {
    REC(OP_COLORMASK, (float)r, (float)g, (float)b, (float)a);
    G.cmask[0] = r != 0; G.cmask[1] = g != 0; G.cmask[2] = b != 0; G.cmask[3] = a != 0;
}
static void st_cullface(int m) { REC(OP_CULLFACE, (float)m); G.cullface = m; }
static void st_frontface(int m) { REC(OP_FRONTFACE, (float)m); G.frontface = m; }
static void st_shademodel(int m) { REC(OP_SHADEMODEL, (float)m); G.shade = m; }
static void st_colormaterial(int f, int m) { REC(OP_COLORMATERIAL, (float)f, (float)m); G.cmface = f; G.cmmode = m; }
static void st_polyoffset(float f, float u) { REC(OP_POLYOFFSET, f, u); G.pofactor = f; G.pounits = u; }
static void st_clear(int m) { REC(OP_CLEAR, (float)m); do_clear_now(m); }
static void st_clearcolor(float r, float g, float b, float a) { REC(OP_CLEARCOLOR, r, g, b, a); G.clearc[0] = r; G.clearc[1] = g; G.clearc[2] = b; G.clearc[3] = a; }
static void st_cleardepth(float d) { REC(OP_CLEARDEPTH, d); G.cleard = d; }
static void st_linewidth(float w) { REC(OP_LINEWIDTH, w); G.linewidth = w; }
static void st_pointsize(float s) { REC(OP_POINTSIZE, s); G.pointsize = s; }
static void st_scissor(int x, int y, int w, int h) { REC(OP_SCISSOR, (float)x, (float)y, (float)w, (float)h); G.sx = x; G.sy = y; G.sw = w; G.sh = h; }
static void st_viewport(int x, int y, int w, int h) {
    REC(OP_VIEWPORT, (float)x, (float)y, (float)w, (float)h);
    if (w < 0 || h < 0) { seterr(GL_INVALID_VALUE); return; }
    G.vx = x; G.vy = y; G.vw = w; G.vh = h; G.vp_set = 1;
}
static void st_blendcolor(float r, float g, float b, float a) { REC(OP_BLENDCOLOR, r, g, b, a); G.bcolor[0] = r; G.bcolor[1] = g; G.bcolor[2] = b; G.bcolor[3] = a; }
static void st_depthrange(float n, float f) { REC(OP_DEPTHRANGE, n, f); G.dn = n < 0 ? 0 : n > 1 ? 1 : n; G.df = f < 0 ? 0 : f > 1 ? 1 : f; }
static void st_polymode(int face, int mode) {
    REC(OP_POLYMODE, (float)face, (float)mode);
    if (face != GL_BACK) G.polymode[0] = mode;
    if (face != GL_FRONT) G.polymode[1] = mode;
}
static void st_calllist(int id) { REC(OP_CALLLIST, (float)id); list_call(id, 0); }

static void rect(float x1, float y1, float x2, float y2) {
    do_begin(GL_POLYGON);
    do_vertex(x1, y1, 0, 1); do_vertex(x2, y1, 0, 1); do_vertex(x2, y2, 0, 1); do_vertex(x1, y2, 0, 1);
    do_end();
}

/* ------------------------------------------------------------------ */
/* defaults                                                           */
/* ------------------------------------------------------------------ */
static void set4(float *d, float a, float b, float c, float e) { d[0] = a; d[1] = b; d[2] = c; d[3] = e; }

void sgl_reset(void) {
    for (int i = 0; i < G.ntex; i++) free(G.tex[i].p);
    free(G.tex);
    for (int i = 0; i < G.nlists; i++) free(G.lists[i].d);
    free(G.lists);
    float *zb = G.zb;
    int zbw = G.zbw, zbh = G.zbh;
    uint16_t *qt = G.qtab;
    memset(&G, 0, sizeof G);
    G.zb = zb; G.zbw = zbw; G.zbh = zbh; G.qtab = qt;
    for (int k = 0; k < 3; k++) mat_ident(&G.stk[k][0]);
    G.nrm_dirty = 1;
    G.vw = 320; G.vh = 200; G.sw = 320; G.sh = 200;
    G.dn = 0; G.df = 1;
    G.dither = 1;
    G.depthfunc = GL_LESS; G.depthmask = 1;
    G.cmask[0] = G.cmask[1] = G.cmask[2] = G.cmask[3] = 1;
    G.alphafunc = GL_ALWAYS;
    G.srcf = GL_ONE; G.dstf = GL_ZERO;
    G.cullface = GL_BACK; G.frontface = GL_CCW; G.shade = GL_SMOOTH;
    G.polymode[0] = G.polymode[1] = GL_FILL;
    G.linewidth = 1; G.pointsize = 1;
    G.cleard = 1;
    G.fogmode = GL_EXP; G.fogdens = 1; G.fogstart = 0; G.fogend = 1;
    set4(G.cc, 1, 1, 1, 1); set4(G.ctex, 0, 0, 0, 1);
    G.cn[0] = 0; G.cn[1] = 0; G.cn[2] = 1;
    for (int i = 0; i < NLIGHTS; i++) {
        Light *L = &G.lt[i];
        set4(L->amb, 0, 0, 0, 1);
        if (i == 0) { set4(L->dif, 1, 1, 1, 1); set4(L->spec, 1, 1, 1, 1); }
        else { set4(L->dif, 0, 0, 0, 1); set4(L->spec, 0, 0, 0, 1); }
        set4(L->pos, 0, 0, 1, 0);
        L->sdir[0] = 0; L->sdir[1] = 0; L->sdir[2] = -1;
        L->scut = 180; L->ca = 1;
    }
    set4(G.mat.amb, 0.2f, 0.2f, 0.2f, 1); set4(G.mat.dif, 0.8f, 0.8f, 0.8f, 1);
    set4(G.mat.spec, 0, 0, 0, 1); set4(G.mat.emi, 0, 0, 0, 1);
    set4(G.lmamb, 0.2f, 0.2f, 0.2f, 1);
    G.cmface = GL_FRONT_AND_BACK; G.cmmode = GL_AMBIENT_AND_DIFFUSE;
    G.envmode = GL_MODULATE;
    G.unpack = 4; G.pack = 4;
    tex_ensure(0);
    tex_init(&G.tex[0]);
    G.inited = 1;
}

/* ------------------------------------------------------------------ */
/* entry point                                                        */
/* ------------------------------------------------------------------ */
static int needptr(GLPtr *p) {
    if (!p->a && !p->v) rt_error(5);
    return 1;
}

double sgl_call(int id, const double *n, GLPtr *P) {
    if (!G.inited) sgl_reset();
    float f[16];
    switch (id) {
        case SGL_glEnable: do_enable((int)n[0], 1); break;
        case SGL_glDisable: do_enable((int)n[0], 0); break;
        case SGL_glIsEnabled: {
            int c = (int)n[0];
            int *fl = cap_flag(c);
            if (fl) return *fl;
            if (client_index(c) >= 0) return G.va[client_index(c)].on;
            if (!cap_ignored(c)) seterr(GL_INVALID_ENUM);
            return 0;
        }
        case SGL_glGetError: { int e = G.err; G.err = 0; return e; }
        case SGL_glFlush: case SGL_glFinish: case SGL_glHint: break;
        case SGL_glClear: st_clear((int)n[0]); break;
        case SGL_glClearColor: st_clearcolor((float)n[0], (float)n[1], (float)n[2], (float)n[3]); break;
        case SGL_glClearDepth: st_cleardepth((float)n[0]); break;
        case SGL_glViewport: st_viewport((int)n[0], (int)n[1], (int)n[2], (int)n[3]); break;
        case SGL_glScissor: st_scissor((int)n[0], (int)n[1], (int)n[2], (int)n[3]); break;
        case SGL_glDepthRange: st_depthrange((float)n[0], (float)n[1]); break;
        case SGL_glDepthFunc: st_depthfunc((int)n[0]); break;
        case SGL_glDepthMask: st_depthmask((int)n[0]); break;
        case SGL_glColorMask: st_colormask((int)n[0], (int)n[1], (int)n[2], (int)n[3]); break;
        case SGL_glAlphaFunc: st_alphafunc((int)n[0], (float)n[1]); break;
        case SGL_glBlendFunc: st_blendfunc((int)n[0], (int)n[1]); break;
        case SGL_glBlendColor: st_blendcolor((float)n[0], (float)n[1], (float)n[2], (float)n[3]); break;
        case SGL_glCullFace: st_cullface((int)n[0]); break;
        case SGL_glFrontFace: st_frontface((int)n[0]); break;
        case SGL_glShadeModel: st_shademodel((int)n[0]); break;
        case SGL_glPolygonOffset: st_polyoffset((float)n[0], (float)n[1]); break;
        case SGL_glPolygonMode: st_polymode((int)n[0], (int)n[1]); break;
        case SGL_glLineWidth: st_linewidth((float)n[0]); break;
        case SGL_glPointSize: st_pointsize((float)n[0]); break;
        case SGL_glFogf: case SGL_glFogi: f[0] = (float)n[1]; f[1] = f[2] = f[3] = 0; do_fog((int)n[0], f); break;
        case SGL_glFogfv: case SGL_glFogiv:
            needptr(&P[1]);
            if ((int)n[0] == GL_FOG_COLOR) {
                ptr_floats(&P[1], f, 4);
                if (id == SGL_glFogiv) for (int k = 0; k < 4; k++) f[k] = f[k] / 2147483647.0f;
            } else { ptr_floats(&P[1], f, 1); f[1] = f[2] = f[3] = 0; }
            do_fog((int)n[0], f);
            break;
        case SGL_glGetFloatv: case SGL_glGetDoublev: case SGL_glGetIntegerv: case SGL_glGetBooleanv: {
            needptr(&P[1]);
            double o[16];
            int k = get_values((int)n[0], o);
            for (int i = 0; i < k; i++) {
                double v = o[i];
                if (id == SGL_glGetIntegerv) v = floor(v + 0.5);
                if (id == SGL_glGetBooleanv) v = v != 0;
                if (id == SGL_glGetFloatv) v = (float)v;
                ptr_write(&P[1], i, v);
            }
            break;
        }
        case SGL_glMatrixMode: do_matrixmode((int)n[0]); break;
        case SGL_glLoadIdentity: do_loadident(); break;
        case SGL_glPushMatrix: do_push(); break;
        case SGL_glPopMatrix: do_pop(); break;
        case SGL_glLoadMatrixf: case SGL_glLoadMatrixd: needptr(&P[0]); ptr_floats(&P[0], f, 16); do_loadmat(f); break;
        case SGL_glMultMatrixf: case SGL_glMultMatrixd: needptr(&P[0]); ptr_floats(&P[0], f, 16); do_multmat(f); break;
        case SGL_glTranslatef: case SGL_glTranslated: mult_translate((float)n[0], (float)n[1], (float)n[2]); break;
        case SGL_glRotatef: case SGL_glRotated: mult_rotate((float)n[0], (float)n[1], (float)n[2], (float)n[3]); break;
        case SGL_glScalef: case SGL_glScaled: mult_scale((float)n[0], (float)n[1], (float)n[2]); break;
        case SGL_glFrustum: mult_frustum(n[0], n[1], n[2], n[3], n[4], n[5]); break;
        case SGL_glOrtho: mult_ortho(n[0], n[1], n[2], n[3], n[4], n[5]); break;
        case SGL_gluOrtho2D: mult_ortho(n[0], n[1], n[2], n[3], -1, 1); break;
        case SGL_gluPerspective: {
            double t = n[2] * tan(n[0] * M_PI / 360);
            mult_frustum(-t * n[1], t * n[1], -t, t, n[2], n[3]);
            break;
        }
        case SGL_gluLookAt: mult_lookat(n[0], n[1], n[2], n[3], n[4], n[5], n[6], n[7], n[8]); break;
        case SGL_glBegin: do_begin((int)n[0]); break;
        case SGL_glEnd: do_end(); break;
        case SGL_glVertex2f: case SGL_glVertex2d: case SGL_glVertex2i: case SGL_glVertex2s:
            do_vertex((float)n[0], (float)n[1], 0, 1); break;
        case SGL_glVertex3f: case SGL_glVertex3d: case SGL_glVertex3i: case SGL_glVertex3s:
            do_vertex((float)n[0], (float)n[1], (float)n[2], 1); break;
        case SGL_glVertex4f: case SGL_glVertex4d: case SGL_glVertex4i: case SGL_glVertex4s:
            do_vertex((float)n[0], (float)n[1], (float)n[2], (float)n[3]); break;
        case SGL_glVertex2fv: case SGL_glVertex2dv: case SGL_glVertex2iv: case SGL_glVertex2sv:
            needptr(&P[0]); ptr_floats(&P[0], f, 2); do_vertex(f[0], f[1], 0, 1); break;
        case SGL_glVertex3fv: case SGL_glVertex3dv: case SGL_glVertex3iv: case SGL_glVertex3sv:
            needptr(&P[0]); ptr_floats(&P[0], f, 3); do_vertex(f[0], f[1], f[2], 1); break;
        case SGL_glVertex4fv: case SGL_glVertex4dv: case SGL_glVertex4iv: case SGL_glVertex4sv:
            needptr(&P[0]); ptr_floats(&P[0], f, 4); do_vertex(f[0], f[1], f[2], f[3]); break;
        case SGL_glColor3f: case SGL_glColor3d: do_color((float)n[0], (float)n[1], (float)n[2], 1); break;
        case SGL_glColor4f: case SGL_glColor4d: do_color((float)n[0], (float)n[1], (float)n[2], (float)n[3]); break;
        case SGL_glColor3ub: do_color((float)n[0] / 255, (float)n[1] / 255, (float)n[2] / 255, 1); break;
        case SGL_glColor4ub: do_color((float)n[0] / 255, (float)n[1] / 255, (float)n[2] / 255, (float)n[3] / 255); break;
        case SGL_glColor3fv: case SGL_glColor3dv: needptr(&P[0]); ptr_floats(&P[0], f, 3); do_color(f[0], f[1], f[2], 1); break;
        case SGL_glColor4fv: case SGL_glColor4dv: needptr(&P[0]); ptr_floats(&P[0], f, 4); do_color(f[0], f[1], f[2], f[3]); break;
        case SGL_glColor3ubv: needptr(&P[0]); ptr_floats(&P[0], f, 3); do_color(f[0] / 255, f[1] / 255, f[2] / 255, 1); break;
        case SGL_glColor4ubv: needptr(&P[0]); ptr_floats(&P[0], f, 4); do_color(f[0] / 255, f[1] / 255, f[2] / 255, f[3] / 255); break;
        case SGL_glTexCoord1f: case SGL_glTexCoord1d: do_texcoord((float)n[0], 0, 0, 1); break;
        case SGL_glTexCoord2f: case SGL_glTexCoord2d: case SGL_glTexCoord2i: case SGL_glTexCoord2s:
            do_texcoord((float)n[0], (float)n[1], 0, 1); break;
        case SGL_glTexCoord2fv: case SGL_glTexCoord2dv: needptr(&P[0]); ptr_floats(&P[0], f, 2); do_texcoord(f[0], f[1], 0, 1); break;
        case SGL_glNormal3f: case SGL_glNormal3d: do_normal((float)n[0], (float)n[1], (float)n[2]); break;
        case SGL_glNormal3b: do_normal((float)n[0] / 127, (float)n[1] / 127, (float)n[2] / 127); break;
        case SGL_glNormal3s: do_normal((float)n[0] / 32767, (float)n[1] / 32767, (float)n[2] / 32767); break;
        case SGL_glNormal3i: do_normal((float)(n[0] / 2147483647.0), (float)(n[1] / 2147483647.0), (float)(n[2] / 2147483647.0)); break;
        case SGL_glNormal3fv: case SGL_glNormal3dv: needptr(&P[0]); ptr_floats(&P[0], f, 3); do_normal(f[0], f[1], f[2]); break;
        case SGL_glRectf: case SGL_glRectd: case SGL_glRecti: rect((float)n[0], (float)n[1], (float)n[2], (float)n[3]); break;
        case SGL_glVertexPointer: set_pointer(0, (int)n[0], (int)n[1], (int)n[2], &P[3]); break;
        case SGL_glColorPointer: set_pointer(1, (int)n[0], (int)n[1], (int)n[2], &P[3]); break;
        case SGL_glTexCoordPointer: set_pointer(2, (int)n[0], (int)n[1], (int)n[2], &P[3]); break;
        case SGL_glNormalPointer: set_pointer(3, 3, (int)n[0], (int)n[1], &P[2]); break;
        case SGL_glEnableClientState: case SGL_glDisableClientState: {
            int k = client_index((int)n[0]);
            if (k < 0) { seterr(GL_INVALID_ENUM); break; }
            G.va[k].on = id == SGL_glEnableClientState;
            break;
        }
        case SGL_glDrawArrays: {
            long first = (long)n[1], count = (long)n[2];
            if (count < 0 || first < 0) { seterr(GL_INVALID_VALUE); break; }
            do_begin((int)n[0]);
            for (long i = 0; i < count; i++) array_element(first + i);
            do_end();
            break;
        }
        case SGL_glDrawElements: case SGL_glDrawRangeElements: {
            int base = id == SGL_glDrawRangeElements ? 3 : 1;
            long count = (long)n[base];
            int type = (int)n[base + 1];
            GLPtr *ip = &P[base + 2];
            needptr(ip);
            if (count < 0) { seterr(GL_INVALID_VALUE); break; }
            do_begin((int)n[0]);
            for (long i = 0; i < count; i++) array_element(index_at(ip, type, i));
            do_end();
            break;
        }
        case SGL_glArrayElement: array_element((long)n[0]); break;
        case SGL_glGenLists: {
            int range = (int)n[0];
            if (range <= 0) return 0;
            int start = 1;
            for (;;) {
                int ok = 1;
                for (int i = start; i < start + range; i++) if (i < G.nlists && G.lists[i].alive) { ok = 0; start = i + 1; break; }
                if (ok) break;
            }
            if (start + range > G.nlists) {
                int nn = start + range + 16;
                G.lists = (List *)qb_realloc(G.lists, sizeof(List) * (size_t)nn);
                memset(&G.lists[G.nlists], 0, sizeof(List) * (size_t)(nn - G.nlists));
                G.nlists = nn;
            }
            for (int i = start; i < start + range; i++) { G.lists[i].alive = 1; G.lists[i].n = 0; }
            return start;
        }
        case SGL_glNewList: {
            int lid = (int)n[0], mode = (int)n[1];
            if (G.compiling) { seterr(GL_INVALID_OPERATION); break; }
            if (lid <= 0) { seterr(GL_INVALID_VALUE); break; }
            if (mode != GL_COMPILE && mode != GL_COMPILE_AND_EXECUTE) { seterr(GL_INVALID_ENUM); break; }
            if (lid >= G.nlists) {
                int nn = lid + 16;
                G.lists = (List *)qb_realloc(G.lists, sizeof(List) * (size_t)nn);
                memset(&G.lists[G.nlists], 0, sizeof(List) * (size_t)(nn - G.nlists));
                G.nlists = nn;
            }
            G.lists[lid].alive = 1;
            G.lists[lid].n = 0;
            pend.mask = 0;
            G.compiling = lid; G.listmode = mode;
            break;
        }
        case SGL_glEndList:
            if (!G.compiling) { seterr(GL_INVALID_OPERATION); break; }
            rec_finish(&G.lists[G.compiling]);
            G.compiling = 0;
            break;
        case SGL_glCallList: st_calllist((int)n[0]); break;
        case SGL_glCallLists: {
            needptr(&P[2]);
            long cnt = (long)n[0];
            int type = (int)n[1];
            for (long i = 0; i < cnt; i++) st_calllist(G.listbase + (int)index_at(&P[2], type, i));
            break;
        }
        case SGL_glDeleteLists:
            for (int i = (int)n[0]; i < (int)n[0] + (int)n[1]; i++)
                if (i > 0 && i < G.nlists) { free(G.lists[i].d); memset(&G.lists[i], 0, sizeof(List)); }
            break;
        case SGL_glIsList: { int i = (int)n[0]; return i > 0 && i < G.nlists && G.lists[i].alive; }
        case SGL_glListBase: G.listbase = (int)n[0]; break;
        case SGL_glGenTextures: {
            needptr(&P[1]);
            int cnt = (int)n[0], next = 1;
            for (int k = 0; k < cnt; k++) {
                while (next < G.ntex && G.tex[next].alive) next++;
                tex_ensure(next);
                tex_init(&G.tex[next]);
                ptr_write(&P[1], k, next);
            }
            break;
        }
        case SGL_glDeleteTextures: {
            needptr(&P[1]);
            for (int k = 0; k < (int)n[0]; k++) {
                int t = (int)ptr_num(&P[1], k);
                if (t > 0 && t < G.ntex) { free(G.tex[t].p); memset(&G.tex[t], 0, sizeof(Tex)); if (G.bound == t) G.bound = 0; }
            }
            break;
        }
        case SGL_glBindTexture:
            if ((int)n[0] != GL_TEXTURE_2D) { seterr(GL_INVALID_ENUM); break; }
            do_bindtex((int)n[1]);
            break;
        case SGL_glIsTexture: { int t = (int)n[0]; return t > 0 && t < G.ntex && G.tex[t].alive; }
        case SGL_glTexImage2D:
            tex_image((int)n[0], (int)n[1], (int)n[2], (int)n[3], (int)n[4], (int)n[6], (int)n[7], &P[8]);
            break;
        case SGL_gluBuild2DMipmaps:
            tex_image((int)n[0], 0, (int)n[1], (int)n[2], (int)n[3], (int)n[4], (int)n[5], &P[6]);
            break;
        case SGL_glTexSubImage2D:
            tex_subimage((int)n[0], (int)n[1], (int)n[2], (int)n[3], (int)n[4], (int)n[5], (int)n[6], (int)n[7], &P[8]);
            break;
        case SGL_glCopyTexImage2D:
            tex_copy((int)n[0], (int)n[1], (int)n[2], (int)n[3], (int)n[4], (int)n[5], (int)n[6]);
            break;
        case SGL_glCopyTexSubImage2D:
            tex_copysub((int)n[0], (int)n[1], (int)n[2], (int)n[3], (int)n[4], (int)n[5], (int)n[6], (int)n[7]);
            break;
        case SGL_glTexParameteri: case SGL_glTexParameterf:
            if ((int)n[0] != GL_TEXTURE_2D) { seterr(GL_INVALID_ENUM); break; }
            do_texparam((int)n[1], (int)n[2]);
            break;
        case SGL_glTexEnvi: case SGL_glTexEnvf:
            f[0] = (float)n[2]; f[1] = f[2] = f[3] = 0;
            do_texenv((int)n[1], f);
            break;
        case SGL_glTexEnvfv:
            needptr(&P[2]);
            if ((int)n[1] == GL_TEXTURE_ENV_COLOR) ptr_floats(&P[2], f, 4);
            else { ptr_floats(&P[2], f, 1); f[1] = f[2] = f[3] = 0; }
            do_texenv((int)n[1], f);
            break;
        case SGL_glPixelStorei:
            if ((int)n[0] == GL_UNPACK_ALIGNMENT) G.unpack = (int)n[1];
            else if ((int)n[0] == GL_PACK_ALIGNMENT) G.pack = (int)n[1];
            break;
        case SGL_glPixelMapfv: {
            int m = (int)n[0] - GL_PIXEL_MAP_I_TO_R, size = (int)n[1];
            if (m < 0 || m > 3) break;   /* other maps are accepted and ignored */
            if (size < 0 || size > 256) { seterr(GL_INVALID_VALUE); break; }
            if (size > 0) needptr(&P[2]);
            for (int i = 0; i < size; i++) G.pmap[m][i] = (float)ptr_num(&P[2], i);
            G.pmapn[m] = size;
            break;
        }
        case SGL_glReadPixels:
            needptr(&P[6]);
            read_pixels((int)n[0], (int)n[1], (int)n[2], (int)n[3], (int)n[4], (int)n[5], &P[6]);
            break;
        case SGL_glLightf: case SGL_glLighti: f[0] = (float)n[2]; f[1] = f[2] = f[3] = 0; do_light((int)n[0], (int)n[1], f); break;
        case SGL_glLightfv: case SGL_glLightiv: {
            needptr(&P[2]);
            int pn = (int)n[1];
            int cnt = pn == GL_SPOT_DIRECTION ? 3 : (pn == GL_AMBIENT || pn == GL_DIFFUSE || pn == GL_SPECULAR || pn == GL_POSITION) ? 4 : 1;
            f[0] = f[1] = f[2] = f[3] = 0;
            ptr_floats(&P[2], f, cnt);
            if (id == SGL_glLightiv && cnt == 4 && pn != GL_POSITION) for (int k = 0; k < 4; k++) f[k] /= 2147483647.0f;
            do_light((int)n[0], pn, f);
            break;
        }
        case SGL_glMaterialf: case SGL_glMateriali: f[0] = (float)n[2]; f[1] = f[2] = f[3] = 0; do_material((int)n[0], (int)n[1], f); break;
        case SGL_glMaterialfv: case SGL_glMaterialiv: {
            needptr(&P[2]);
            int pn = (int)n[1];
            int cnt = pn == GL_SHININESS ? 1 : 4;
            f[0] = f[1] = f[2] = f[3] = 0;
            ptr_floats(&P[2], f, cnt);
            if (id == SGL_glMaterialiv && cnt == 4) for (int k = 0; k < 4; k++) f[k] /= 2147483647.0f;
            do_material((int)n[0], pn, f);
            break;
        }
        case SGL_glLightModelf: case SGL_glLightModeli: f[0] = (float)n[1]; f[1] = f[2] = f[3] = 0; do_lightmodel((int)n[0], f); break;
        case SGL_glLightModelfv:
            needptr(&P[1]);
            f[0] = f[1] = f[2] = f[3] = 0;
            ptr_floats(&P[1], f, (int)n[0] == GL_LIGHT_MODEL_AMBIENT ? 4 : 1);
            do_lightmodel((int)n[0], f);
            break;
        case SGL_glColorMaterial: st_colormaterial((int)n[0], (int)n[1]); break;
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* names                                                              */
/* ------------------------------------------------------------------ */
typedef struct { const char *name; const char *sig; char ret; } SglDef;
#define SGL_DEF(name, sig, ret) { #name, sig, ret },
static const SglDef sgl_defs[SGL_COUNT] = { { "", "", 'v' }, SGL_FUNCS(SGL_DEF) };
#undef SGL_DEF

int sgl_lookup(const char *upname, const char **sig, int *isfunc) {
    if ((upname[0] != 'G' && upname[0] != 'g') || (upname[1] != 'L' && upname[1] != 'l')) return 0;
    for (int i = 1; i < SGL_COUNT; i++)
        if (!qb_stricmp(sgl_defs[i].name, upname)) {
            if (sig) *sig = sgl_defs[i].sig;
            if (isfunc) *isfunc = sgl_defs[i].ret == 'n';
            return i;
        }
    return 0;
}

const char *sgl_name(int id) { return id > 0 && id < SGL_COUNT ? sgl_defs[id].name : ""; }
