#ifndef MIDNIGHT_PARTY_FX_H
#define MIDNIGHT_PARTY_FX_H

#include <math.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

/* Quick appearance & arena toggles */
#define SWAP_BOYS_LOOKS      1     /* Set to 1 to swap Walker & Robert PJ outfits */
#define ROBERT_YELLOW_HOODIE 0     /* Set to 1 for the bright yellow zip-up hoodie */
#define MPFX_ARENA_R         31.5f /* Adjust if world.c uses a wider/smaller pool */

static float mpfx_clamp01(float v) {
    return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}

static void mpfx_l2w(float px, float py, float pz, float yaw,
                     float lx, float ly, float lz,
                     float *wx, float *wy, float *wz) {
    float c = cosf(yaw), s = sinf(yaw);
    *wx = px + lx * c + lz * s;
    *wy = py + ly;
    *wz = pz - lx * s + lz * c;
}

typedef struct {
    Vec3 pos;
    float r, g, b;
    float radius;
} MpfxLight;

static MpfxLight g_mpfx_lights[4];
static int g_mpfx_light_count = 0;

static void mpfx_set_lights(const GameState *gs) {
    g_mpfx_light_count = 0;
    for (int i = 0; i < MAX_PLAYERS && g_mpfx_light_count < 3; i++) {
        const Player *p = &gs->players[i];
        if ((!p->active && !p->is_ai) || p->revive_state) continue;
        if (p->id == CHAR_WALKER || p->id == CHAR_ROBERT) {
            float fx = sinf(p->yaw), fz = cosf(p->yaw);
            float flicker = 0.92f + 0.08f * sinf(gs->time * 7.5f + p->id * 2.1f);
            MpfxLight *l = &g_mpfx_lights[g_mpfx_light_count++];
            l->pos.x = p->pos.x + fx * 0.42f;
            l->pos.y = p->pos.y + 0.72f;
            l->pos.z = p->pos.z + fz * 0.42f;
            l->r = 1.00f * flicker;
            l->g = 0.78f * flicker;
            l->b = 0.34f * flicker;
            l->radius = 6.8f;
        } else if (p->id == CHAR_BRAMBLE) {
            MpfxLight *l = &g_mpfx_lights[g_mpfx_light_count++];
            l->pos.x = p->pos.x;
            l->pos.y = p->pos.y + 0.48f;
            l->pos.z = p->pos.z;
            l->r = 0.34f;
            l->g = 0.90f;
            l->b = 0.62f;
            l->radius = 3.8f;
        }
    }
}

static void mpfx_vp_lit(float x, float y, float z,
                        float nx, float ny, float nz,
                        float br, float bg, float bb, float a,
                        Vec3 cam_pos) {
    float nl = sqrtf(nx * nx + ny * ny + nz * nz) + 1e-6f;
    nx /= nl; ny /= nl; nz /= nl;

    /* Cool twilight hemisphere bounce */
    float hemi = 0.5f + 0.5f * ny;
    float lr = 0.16f + 0.22f * hemi;
    float lg = 0.26f + 0.24f * hemi;
    float lb = 0.30f + 0.30f * hemi;

    /* Moonlit key */
    float ndl = nx * 0.45f + ny * 0.78f + nz * 0.42f;
    if (ndl > 0.0f) {
        lr += ndl * 0.40f;
        lg += ndl * 0.48f;
        lb += ndl * 0.52f;
    }

    /* Lantern + Bramble point lights */
    for (int i = 0; i < g_mpfx_light_count; i++) {
        const MpfxLight *l = &g_mpfx_lights[i];
        float dx = l->pos.x - x, dy = l->pos.y - y, dz = l->pos.z - z;
        float dist = sqrtf(dx * dx + dy * dy + dz * dz + 0.35f);
        float falloff = 1.0f - dist / l->radius;
        if (falloff <= 0.0f) continue;
        falloff *= falloff;
        float pdl = (nx * dx + ny * dy + nz * dz) / dist;
        if (pdl < 0.0f) pdl = 0.16f;
        lr += l->r * pdl * falloff * 1.25f;
        lg += l->g * pdl * falloff * 1.25f;
        lb += l->b * pdl * falloff * 1.25f;
    }

    float r = br * lr, g = bg * lg, b = bb * lb;

    /* Fog blending into 0xFF0A1F28 clear color */
    float fx = x - cam_pos.x, fy = y - cam_pos.y, fz = z - cam_pos.z;
    float fog = mpfx_clamp01((sqrtf(fx * fx + fy * fy + fz * fz) - 16.0f) / 34.0f) * 0.62f;
    r = r * (1.0f - fog) + 0.039f * fog;
    g = g * (1.0f - fog) + 0.122f * fog;
    b = b * (1.0f - fog) + 0.157f * fog;

    vp(x, y, z, mpfx_clamp01(r), mpfx_clamp01(g), mpfx_clamp01(b), mpfx_clamp01(a));
}

static void mpfx_frustum(float px, float py, float pz, float yaw,
                         float lx, float ly, float lz,
                         float r0, float r1, float h, int segs,
                         float cr, float cg, float cb, float a,
                         Vec3 cam_pos) {
    float y0 = ly, y1 = ly + h;
    float slope = (r0 - r1) / (h + 1e-5f);
    tiny3d_SetPolygon(TINY3D_QUADS);
    for (int i = 0; i < segs; i++) {
        float a0 = (float)i / segs * 2.0f * M_PI;
        float a1 = (float)(i + 1) / segs * 2.0f * M_PI;
        float c0 = cosf(a0), s0 = sinf(a0);
        float c1 = cosf(a1), s1 = sinf(a1);
        float wx, wy, wz, nx, ny, nz;

        mpfx_l2w(0, 0, 0, yaw, c0, slope, s0, &nx, &ny, &nz);
        mpfx_l2w(px, py, pz, yaw, lx + c0 * r0, y0, lz + s0 * r0, &wx, &wy, &wz);
        mpfx_vp_lit(wx, wy, wz, nx, ny, nz, cr, cg, cb, a, cam_pos);

        mpfx_l2w(px, py, pz, yaw, lx + c0 * r1, y1, lz + s0 * r1, &wx, &wy, &wz);
        mpfx_vp_lit(wx, wy, wz, nx, ny, nz, cr, cg, cb, a, cam_pos);

        mpfx_l2w(0, 0, 0, yaw, c1, slope, s1, &nx, &ny, &nz);
        mpfx_l2w(px, py, pz, yaw, lx + c1 * r1, y1, lz + s1 * r1, &wx, &wy, &wz);
        mpfx_vp_lit(wx, wy, wz, nx, ny, nz, cr, cg, cb, a, cam_pos);

        mpfx_l2w(px, py, pz, yaw, lx + c1 * r0, y0, lz + s1 * r0, &wx, &wy, &wz);
        mpfx_vp_lit(wx, wy, wz, nx, ny, nz, cr, cg, cb, a, cam_pos);
    }
    tiny3d_End();
}

static void mpfx_ellipsoid(float px, float py, float pz, float yaw,
                           float lx, float ly, float lz,
                           float rx, float ry, float rz,
                           int slices, int stacks,
                           float cr, float cg, float cb, float a,
                           int lit, Vec3 cam_pos) {
    float irx = 1.0f / (rx + 1e-5f);
    float iry = 1.0f / (ry + 1e-5f);
    float irz = 1.0f / (rz + 1e-5f);
    tiny3d_SetPolygon(TINY3D_QUADS);
    for (int st = 0; st < stacks; st++) {
        float p0 = -0.5f * M_PI + (float)st / stacks * M_PI;
        float p1 = -0.5f * M_PI + (float)(st + 1) / stacks * M_PI;
        float cp0 = cosf(p0), sp0 = sinf(p0);
        float cp1 = cosf(p1), sp1 = sinf(p1);
        for (int sl = 0; sl < slices; sl++) {
            float t0 = (float)sl / slices * 2.0f * M_PI;
            float t1 = (float)(sl + 1) / slices * 2.0f * M_PI;
            float ct0 = cosf(t0), st0 = sinf(t0);
            float ct1 = cosf(t1), st1 = sinf(t1);
            float c[4][3] = {
                { cp0 * ct0, sp0, cp0 * st0 },
                { cp1 * ct0, sp1, cp1 * st0 },
                { cp1 * ct1, sp1, cp1 * st1 },
                { cp0 * ct1, sp0, cp0 * st1 }
            };
            for (int k = 0; k < 4; k++) {
                float wx, wy, wz;
                mpfx_l2w(px, py, pz, yaw,
                         lx + c[k][0] * rx, ly + c[k][1] * ry, lz + c[k][2] * rz,
                         &wx, &wy, &wz);
                if (lit) {
                    float nx, ny, nz;
                    mpfx_l2w(0, 0, 0, yaw,
                             c[k][0] * irx, c[k][1] * iry, c[k][2] * irz,
                             &nx, &ny, &nz);
                    mpfx_vp_lit(wx, wy, wz, nx, ny, nz, cr, cg, cb, a, cam_pos);
                } else {
                    vp(wx, wy, wz, mpfx_clamp01(cr), mpfx_clamp01(cg), mpfx_clamp01(cb), mpfx_clamp01(a));
                }
            }
        }
    }
    tiny3d_End();
}

static void mpfx_box_rot(float px, float py, float pz, float yaw,
                         float lx, float ly, float lz,
                         float hx, float hy, float hz,
                         float cr, float cg, float cb, float a,
                         Vec3 cam_pos) {
    static const float faces[6][4][3] = {
        { {-1,-1, 1}, { 1,-1, 1}, { 1, 1, 1}, {-1, 1, 1} },
        { { 1,-1,-1}, {-1,-1,-1}, {-1, 1,-1}, { 1, 1,-1} },
        { {-1,-1,-1}, {-1,-1, 1}, {-1, 1, 1}, {-1, 1,-1} },
        { { 1,-1, 1}, { 1,-1,-1}, { 1, 1,-1}, { 1, 1, 1} },
        { {-1, 1, 1}, { 1, 1, 1}, { 1, 1,-1}, {-1, 1,-1} },
        { {-1,-1,-1}, { 1,-1,-1}, { 1,-1, 1}, {-1,-1, 1} }
    };
    static const float norms[6][3] = {
        { 0, 0, 1}, { 0, 0,-1}, {-1, 0, 0}, { 1, 0, 0}, { 0, 1, 0}, { 0,-1, 0}
    };
    tiny3d_SetPolygon(TINY3D_QUADS);
    for (int f = 0; f < 6; f++) {
        float nx, ny, nz;
        mpfx_l2w(0, 0, 0, yaw, norms[f][0], norms[f][1], norms[f][2], &nx, &ny, &nz);
        for (int k = 0; k < 4; k++) {
            float wx, wy, wz;
            mpfx_l2w(px, py, pz, yaw,
                     lx + faces[f][k][0] * hx,
                     ly + faces[f][k][1] * hy,
                     lz + faces[f][k][2] * hz,
                     &wx, &wy, &wz);
            mpfx_vp_lit(wx, wy, wz, nx, ny, nz, cr, cg, cb, a, cam_pos);
        }
    }
    tiny3d_End();
}

static void mpfx_shadow(float x, float y, float z, float r) {
    draw_ring_3d(x, y + 0.030f, z, 0.0f, r * 1.15f, 0.02f, 0.05f, 0.06f, 0.22f);
    draw_ring_3d(x, y + 0.036f, z, 0.0f, r * 0.72f, 0.01f, 0.03f, 0.04f, 0.36f);
}

static void mpfx_glow(float px, float py, float pz, float yaw,
                      float lx, float ly, float lz,
                      float r, float cr, float cg, float cb, Vec3 cam_pos) {
    mpfx_ellipsoid(px, py, pz, yaw, lx, ly, lz, r, r, r, 6, 4, cr, cg, cb, 0.95f, 0, cam_pos);
    mpfx_ellipsoid(px, py, pz, yaw, lx, ly, lz, r*2.1f, r*2.1f, r*2.1f, 6, 4, cr, cg*0.9f, cb*0.6f, 0.20f, 0, cam_pos);
    mpfx_ellipsoid(px, py, pz, yaw, lx, ly, lz, r*3.3f, r*3.3f, r*3.3f, 6, 4, cr, cg*0.8f, cb*0.4f, 0.08f, 0, cam_pos);
}

/* Drop-in poll_pads fix (uses static inline so -Wunused-function won't trigger) */
static inline void mpfx_poll_pads(PadSample out[MAX_PLAYERS]) {
    static PadSample s_prev[MAX_PLAYERS];
    padInfo padinfo;
    padData paddata;

    memset(out, 0, sizeof(PadSample) * MAX_PLAYERS);
    memset(&padinfo, 0, sizeof(padinfo));
    ioPadGetInfo(&padinfo);

    for (int i = 0; i < MAX_PLAYERS; i++) {
        if (!padinfo.status[i]) {
            memset(&s_prev[i], 0, sizeof(PadSample));
            continue;
        }
        memset(&paddata, 0, sizeof(paddata));
        paddata.ANA_L_H = 128;
        paddata.ANA_L_V = 128;

        int ret = ioPadGetData(i, &paddata);
        if (ret != 0 || paddata.len == 0) {
            out[i] = s_prev[i];
            out[i].connected = 1;
            continue;
        }

        PadSample *ps = &out[i];
        ps->connected = 1;

        float ax = ((float)paddata.ANA_L_H - 127.5f) / 127.5f;
        float ay = ((float)paddata.ANA_L_V - 127.5f) / 127.5f;
        float mag = sqrtf(ax * ax + ay * ay);
        const float deadzone = 0.24f;

        if (mag < deadzone) {
            ax = 0.0f; ay = 0.0f;
        } else {
            float scaled = (mag - deadzone) / (1.0f - deadzone);
            if (scaled > 1.0f) scaled = 1.0f;
            ax = (ax / mag) * scaled;
            ay = (ay / mag) * scaled;
        }

        ps->lx = ax; ps->ly = ay;
        ps->start = paddata.BTN_START;   ps->select = paddata.BTN_SELECT;
        ps->cross = paddata.BTN_CROSS;   ps->square = paddata.BTN_SQUARE;
        ps->circle = paddata.BTN_CIRCLE; ps->triangle = paddata.BTN_TRIANGLE;
        ps->l1 = paddata.BTN_L1;         ps->r1 = paddata.BTN_R1;
        ps->up = paddata.BTN_UP;         ps->down = paddata.BTN_DOWN;
        ps->left = paddata.BTN_LEFT;     ps->right = paddata.BTN_RIGHT;
        s_prev[i] = *ps;
    }
}

/* Kid base head/hair helper shared by Walker & Robert (no beards!) */
static void mpfx_draw_boy_head(float px, float py, float pz, float yaw,
                               float hy, float scale, int bangs_forward,
                               Vec3 cam_pos) {
    /* Fair kid face */
    mpfx_ellipsoid(px, py, pz, yaw, 0, hy, 0, 0.21f*scale, 0.21f*scale, 0.20f*scale, 8, 6,
                   0.95f, 0.78f, 0.67f, 1.0f, 1, cam_pos);
    /* Ears */
    mpfx_ellipsoid(px, py, pz, yaw, -0.20f*scale, hy, -0.02f, 0.04f*scale, 0.06f*scale, 0.04f*scale, 5, 4,
                   0.93f, 0.74f, 0.63f, 1.0f, 1, cam_pos);
    mpfx_ellipsoid(px, py, pz, yaw,  0.20f*scale, hy, -0.02f, 0.04f*scale, 0.06f*scale, 0.04f*scale, 5, 4,
                   0.93f, 0.74f, 0.63f, 1.0f, 1, cam_pos);
    /* Dark-brown kid eyes */
    mpfx_ellipsoid(px, py, pz, yaw, -0.075f*scale, hy + 0.02f*scale, 0.175f*scale,
                   0.026f*scale, 0.032f*scale, 0.020f*scale, 5, 4, 0.16f, 0.11f, 0.09f, 1.0f, 0, cam_pos);
    mpfx_ellipsoid(px, py, pz, yaw,  0.075f*scale, hy + 0.02f*scale, 0.175f*scale,
                   0.026f*scale, 0.032f*scale, 0.020f*scale, 5, 4, 0.16f, 0.11f, 0.09f, 1.0f, 0, cam_pos);
    /* Small smile */
    mpfx_ellipsoid(px, py, pz, yaw, 0, hy - 0.075f*scale, 0.180f*scale,
                   0.048f*scale, 0.015f*scale, 0.015f*scale, 5, 3, 0.80f, 0.44f, 0.42f, 1.0f, 0, cam_pos);
    /* Short sandy-brown hair cap */
    mpfx_ellipsoid(px, py, pz, yaw, 0, hy + 0.085f*scale, -0.02f*scale,
                   0.225f*scale, 0.165f*scale, 0.215f*scale, 8, 5, 0.48f, 0.36f, 0.24f, 1.0f, 1, cam_pos);
    if (bangs_forward) {
        mpfx_ellipsoid(px, py, pz, yaw, 0.03f*scale, hy + 0.13f*scale, 0.145f*scale,
                       0.16f*scale, 0.055f*scale, 0.07f*scale, 6, 4, 0.50f, 0.38f, 0.25f, 1.0f, 1, cam_pos);
    } else {
        /* Slight upward front tuft */
        mpfx_ellipsoid(px, py, pz, yaw, -0.03f*scale, hy + 0.19f*scale, 0.13f*scale,
                       0.12f*scale, 0.07f*scale, 0.08f*scale, 6, 4, 0.52f, 0.40f, 0.26f, 1.0f, 1, cam_pos);
    }
}

/* Boy A: gray Minecraft-style pixel PJs with dark collar piping */
static void mpfx_draw_boy_minecraft(const Player *p, float swing, Vec3 cam_pos) {
    float px = p->pos.x, py = p->pos.y + sinf(p->anim_phase) * 0.045f, pz = p->pos.z, yaw = p->yaw;
    /* Pajama legs + socks */
    mpfx_frustum(px, py, pz, yaw, -0.10f, 0.02f,  swing*0.7f, 0.085f, 0.080f, 0.28f, 7, 0.36f, 0.38f, 0.42f, 1.0f, cam_pos);
    mpfx_frustum(px, py, pz, yaw,  0.10f, 0.02f, -swing*0.7f, 0.085f, 0.080f, 0.28f, 7, 0.36f, 0.38f, 0.42f, 1.0f, cam_pos);
    mpfx_ellipsoid(px, py, pz, yaw, -0.10f, 0.05f,  swing*0.7f + 0.04f, 0.08f, 0.05f, 0.10f, 6, 3, 0.24f, 0.26f, 0.30f, 1.0f, 1, cam_pos);
    mpfx_ellipsoid(px, py, pz, yaw,  0.10f, 0.05f, -swing*0.7f + 0.04f, 0.08f, 0.05f, 0.10f, 6, 3, 0.24f, 0.26f, 0.30f, 1.0f, 1, cam_pos);
    /* Gray button-up PJ torso + dark collar piping */
    mpfx_frustum(px, py, pz, yaw, 0, 0.27f, 0, 0.21f, 0.19f, 0.39f, 8, 0.40f, 0.42f, 0.46f, 1.0f, cam_pos);
    mpfx_frustum(px, py, pz, yaw, 0, 0.62f, 0, 0.19f, 0.16f, 0.05f, 8, 0.16f, 0.17f, 0.20f, 1.0f, cam_pos);
    /* Green & blue blocky Minecraft-inspired pixel patches */
    mpfx_box_rot(px, py, pz, yaw, -0.09f, 0.50f,  0.175f, 0.048f, 0.048f, 0.018f, 0.22f, 0.68f, 0.28f, 1.0f, cam_pos);
    mpfx_box_rot(px, py, pz, yaw,  0.09f, 0.40f,  0.180f, 0.048f, 0.048f, 0.018f, 0.20f, 0.54f, 0.84f, 1.0f, cam_pos);
    mpfx_box_rot(px, py, pz, yaw,  0.00f, 0.46f, -0.178f, 0.058f, 0.058f, 0.020f, 0.22f, 0.68f, 0.28f, 1.0f, cam_pos);
    mpfx_box_rot(px, py, pz, yaw, -0.11f, 0.18f,  0.082f + swing*0.7f, 0.036f, 0.036f, 0.016f, 0.20f, 0.54f, 0.84f, 1.0f, cam_pos);
    /* Arms */
    mpfx_ellipsoid(px, py, pz, yaw, -0.22f, 0.48f, -swing*0.5f, 0.068f, 0.145f, 0.068f, 6, 4, 0.40f, 0.42f, 0.46f, 1.0f, 1, cam_pos);
    mpfx_ellipsoid(px, py, pz, yaw,  0.22f, 0.50f,  0.10f,      0.068f, 0.145f, 0.068f, 6, 4, 0.40f, 0.42f, 0.46f, 1.0f, 1, cam_pos);
    /* Small explorer pack + head + warm lantern */
    mpfx_box_rot(px, py, pz, yaw, 0, 0.47f, -0.21f, 0.13f, 0.14f, 0.06f, 0.44f, 0.30f, 0.16f, 1.0f, cam_pos);
    mpfx_draw_boy_head(px, py, pz, yaw, 0.83f, 1.00f, 1, cam_pos);
    mpfx_glow(px, py, pz, yaw, 0.25f, 0.56f, 0.30f, 0.095f, 1.0f, 0.84f, 0.36f, cam_pos);
}

/* Boy B: light-blue Snorlax-style PJs (or bright yellow zip hoodie toggle) */
static void mpfx_draw_boy_snorlax(const Player *p, float swing, Vec3 cam_pos) {
    float px = p->pos.x, py = p->pos.y + sinf(p->anim_phase) * 0.045f, pz = p->pos.z, yaw = p->yaw;
    /* Pajama legs (slightly shorter 4yo scale) */
#if ROBERT_YELLOW_HOODIE
    float tr = 0.94f, tg = 0.77f, tb = 0.16f; /* bright yellow zip-up hoodie */
    float pr = 0.28f, pg = 0.42f, pb = 0.62f; /* soft blue bottoms */
#else
    float tr = 0.52f, tg = 0.74f, tb = 0.84f; /* light sky-blue Snorlax PJs */
    float pr = 0.50f, pg = 0.71f, pb = 0.81f;
#endif
    mpfx_frustum(px, py, pz, yaw, -0.095f, 0.02f,  swing*0.7f, 0.080f, 0.075f, 0.26f, 7, pr, pg, pb, 1.0f, cam_pos);
    mpfx_frustum(px, py, pz, yaw,  0.095f, 0.02f, -swing*0.7f, 0.080f, 0.075f, 0.26f, 7, pr, pg, pb, 1.0f, cam_pos);
    mpfx_ellipsoid(px, py, pz, yaw, -0.095f, 0.05f,  swing*0.7f + 0.035f, 0.075f, 0.048f, 0.095f, 6, 3, 0.26f, 0.36f, 0.46f, 1.0f, 1, cam_pos);
    mpfx_ellipsoid(px, py, pz, yaw,  0.095f, 0.05f, -swing*0.7f + 0.035f, 0.075f, 0.048f, 0.095f, 6, 3, 0.26f, 0.36f, 0.46f, 1.0f, 1, cam_pos);
    /* Top */
    mpfx_frustum(px, py, pz, yaw, 0, 0.25f, 0, 0.20f, 0.18f, 0.36f, 8, tr, tg, tb, 1.0f, cam_pos);
#if ROBERT_YELLOW_HOODIE
    mpfx_box_rot(px, py, pz, yaw, 0, 0.43f, 0.185f, 0.014f, 0.165f, 0.014f, 0.94f, 0.94f, 0.92f, 1.0f, cam_pos);
#else
    /* Cute sleepy-critter navy/cream circular patches matching Snorlax PJs */
    mpfx_ellipsoid(px, py, pz, yaw, -0.08f, 0.45f, 0.175f, 0.058f, 0.062f, 0.020f, 6, 4, 0.16f, 0.30f, 0.44f, 1.0f, 1, cam_pos);
    mpfx_ellipsoid(px, py, pz, yaw, -0.08f, 0.44f, 0.188f, 0.038f, 0.040f, 0.012f, 5, 3, 0.92f, 0.87f, 0.72f, 1.0f, 1, cam_pos);
    mpfx_ellipsoid(px, py, pz, yaw,  0.08f, 0.36f, 0.180f, 0.055f, 0.058f, 0.020f, 6, 4, 0.16f, 0.30f, 0.44f, 1.0f, 1, cam_pos);
    mpfx_ellipsoid(px, py, pz, yaw,  0.08f, 0.35f, 0.193f, 0.036f, 0.038f, 0.012f, 5, 3, 0.92f, 0.87f, 0.72f, 1.0f, 1, cam_pos);
    mpfx_ellipsoid(px, py, pz, yaw,  0.00f, 0.44f, -0.176f, 0.065f, 0.068f, 0.022f, 6, 4, 0.16f, 0.30f, 0.44f, 1.0f, 1, cam_pos);
#endif
    /* Arms */
    mpfx_ellipsoid(px, py, pz, yaw, -0.21f, 0.45f, -swing*0.5f, 0.064f, 0.135f, 0.064f, 6, 4, tr, tg, tb, 1.0f, 1, cam_pos);
    mpfx_ellipsoid(px, py, pz, yaw,  0.21f, 0.47f,  0.10f,      0.064f, 0.135f, 0.064f, 6, 4, tr, tg, tb, 1.0f, 1, cam_pos);
    /* Head + lantern */
    mpfx_draw_boy_head(px, py, pz, yaw, 0.77f, 0.94f, 0, cam_pos);
    mpfx_glow(px, py, pz, yaw, 0.24f, 0.53f, 0.29f, 0.095f, 1.0f, 0.86f, 0.38f, cam_pos);
}

static void mpfx_draw_player(const Player *p, float t, Vec3 cam_pos) {
    if (!p->active && !p->is_ai) return;

    float bob = sinf(p->anim_phase) * 0.045f;
    float swing = sinf(p->anim_phase) * 0.14f;
    float pulse = 0.88f + 0.12f * sinf(t * 4.5f + p->id);
    float px = p->pos.x, py = p->pos.y + bob, pz = p->pos.z, yaw = p->yaw;

    mpfx_shadow(p->pos.x, p->pos.y, p->pos.z, p->id == CHAR_BRAMBLE ? 0.34f : 0.56f);
    draw_ring_3d(p->pos.x, p->pos.y + 0.05f, p->pos.z, 0.44f, 0.58f * pulse,
                 p->ring_r, p->ring_g, p->ring_b, 0.52f);

    if (p->revive_state) {
        mpfx_glow(p->pos.x, p->pos.y + 0.78f, p->pos.z, 0.0f, 0, 0, 0,
                  0.34f, p->ring_r, p->ring_g, p->ring_b, cam_pos);
        return;
    }

    if (p->id == CHAR_WALKER || p->id == CHAR_ROBERT) {
#if SWAP_BOYS_LOOKS
        if (p->id == CHAR_WALKER) mpfx_draw_boy_snorlax(p, swing, cam_pos);
        else                      mpfx_draw_boy_minecraft(p, swing, cam_pos);
#else
        if (p->id == CHAR_WALKER) mpfx_draw_boy_minecraft(p, swing, cam_pos);
        else                      mpfx_draw_boy_snorlax(p, swing, cam_pos);
#endif
        if (p->attack_timer > 0.0f) {
            float fx = sinf(yaw), fz = cosf(yaw);
            draw_ring_3d(px + fx * 1.10f, py + 0.58f, pz + fz * 1.10f,
                         0.72f, 0.98f, 1.0f, 0.86f, 0.30f, 0.82f);
        }
    } else if (p->id == CHAR_BUTTERCUP) {
        /* Sturdy chocolate-black Pitbull-Lab with folded ears & happy pink tongue */
        mpfx_ellipsoid(px, py, pz, yaw, 0, 0.34f, 0.00f, 0.23f, 0.20f, 0.39f, 8, 6, 0.14f, 0.12f, 0.13f, 1.0f, 1, cam_pos);
        mpfx_ellipsoid(px, py, pz, yaw, 0, 0.36f, 0.24f, 0.24f, 0.18f, 0.17f, 7, 5, 0.15f, 0.13f, 0.14f, 1.0f, 1, cam_pos);
        mpfx_ellipsoid(px, py, pz, yaw, -0.13f, 0.13f,  0.22f + swing*0.65f, 0.075f, 0.135f, 0.075f, 6, 4, 0.12f, 0.11f, 0.12f, 1.0f, 1, cam_pos);
        mpfx_ellipsoid(px, py, pz, yaw,  0.13f, 0.13f,  0.22f - swing*0.65f, 0.075f, 0.135f, 0.075f, 6, 4, 0.12f, 0.11f, 0.12f, 1.0f, 1, cam_pos);
        mpfx_ellipsoid(px, py, pz, yaw, -0.13f, 0.13f, -0.22f - swing*0.65f, 0.075f, 0.135f, 0.075f, 6, 4, 0.12f, 0.11f, 0.12f, 1.0f, 1, cam_pos);
        mpfx_ellipsoid(px, py, pz, yaw,  0.13f, 0.13f, -0.22f + swing*0.65f, 0.075f, 0.135f, 0.075f, 6, 4, 0.12f, 0.11f, 0.12f, 1.0f, 1, cam_pos);
        /* Broad head, snout, dark eyes, light speck, folded ears */
        mpfx_ellipsoid(px, py, pz, yaw, 0, 0.56f, 0.36f, 0.19f, 0.165f, 0.19f, 8, 6, 0.15f, 0.13f, 0.14f, 1.0f, 1, cam_pos);
        mpfx_ellipsoid(px, py, pz, yaw, 0, 0.52f, 0.52f, 0.095f, 0.072f, 0.115f, 6, 4, 0.18f, 0.16f, 0.17f, 1.0f, 1, cam_pos);
        mpfx_ellipsoid(px, py, pz, yaw, 0, 0.55f, 0.625f, 0.042f, 0.028f, 0.024f, 5, 3, 0.08f, 0.07f, 0.08f, 1.0f, 1, cam_pos);
        /* Warm dark-brown eyes */
        mpfx_ellipsoid(px, py, pz, yaw, -0.075f, 0.60f, 0.51f, 0.024f, 0.024f, 0.018f, 5, 3, 0.38f, 0.24f, 0.14f, 1.0f, 0, cam_pos);
        mpfx_ellipsoid(px, py, pz, yaw,  0.075f, 0.60f, 0.51f, 0.024f, 0.024f, 0.018f, 5, 3, 0.38f, 0.24f, 0.14f, 1.0f, 0, cam_pos);
        /* Folded-back ears */
        mpfx_ellipsoid(px, py, pz, yaw, -0.175f, 0.64f, 0.30f, 0.068f, 0.038f, 0.085f, 5, 4, 0.12f, 0.10f, 0.11f, 1.0f, 1, cam_pos);
        mpfx_ellipsoid(px, py, pz, yaw,  0.175f, 0.64f, 0.30f, 0.068f, 0.038f, 0.085f, 5, 4, 0.12f, 0.10f, 0.11f, 1.0f, 1, cam_pos);
        /* Signature happy pink tongue */
        mpfx_ellipsoid(px, py, pz, yaw, 0.028f, 0.455f, 0.575f, 0.044f, 0.020f, 0.088f, 5, 3, 0.94f, 0.46f, 0.52f, 1.0f, 0, cam_pos);
        /* Wagging tail */
        float wag = sinf(t * 14.0f) * 0.15f;
        mpfx_ellipsoid(px, py, pz, yaw, wag, 0.46f, -0.43f, 0.048f, 0.145f, 0.055f, 6, 4, 0.14f, 0.12f, 0.13f, 1.0f, 1, cam_pos);
    } else {
        /* Bramble: smaller than Buttercup, rounded mossy spirit + twin blossoms */
        mpfx_ellipsoid(px, py, pz, yaw, 0, 0.26f, 0, 0.20f, 0.22f, 0.18f, 8, 6, 0.20f, 0.56f, 0.28f, 1.0f, 1, cam_pos);
        mpfx_ellipsoid(px, py, pz, yaw, 0, 0.49f, 0, 0.155f, 0.145f, 0.145f, 8, 6, 0.28f, 0.70f, 0.34f, 1.0f, 1, cam_pos);
        mpfx_glow(px, py, pz, yaw, -0.055f, 0.50f, 0.13f, 0.028f, 0.55f, 1.0f, 0.76f, cam_pos);
        mpfx_glow(px, py, pz, yaw,  0.055f, 0.50f, 0.13f, 0.028f, 0.55f, 1.0f, 0.76f, cam_pos);
        mpfx_glow(px, py, pz, yaw, -0.085f, 0.66f, 0.00f, 0.048f, 0.98f, 0.54f, 0.76f, cam_pos);
        mpfx_glow(px, py, pz, yaw,  0.085f, 0.66f, 0.00f, 0.048f, 1.00f, 0.86f, 0.34f, cam_pos);
    }
}

/* Rem the tabby cat: self-contained trotting companion (no game.h changes required!) */
static void mpfx_draw_rem_companion(const GameState *gs) {
    static struct {
        int inited;
        float x, y, z, yaw;
        float walk_phase, last_t;
    } s_rem = {0};

    /* Follow Robert or Walker if active, else any living player */
    const Player *leader = NULL;
    for (int pref = 0; pref < 3 && !leader; pref++) {
        for (int i = 0; i < MAX_PLAYERS; i++) {
            const Player *p = &gs->players[i];
            if ((!p->active && !p->is_ai) || p->revive_state) continue;
            if ((pref == 0 && p->id == CHAR_ROBERT) ||
                (pref == 1 && p->id == CHAR_WALKER) ||
                (pref == 2)) {
                leader = p;
                break;
            }
        }
    }
    if (!leader) return;

    float gx, gy, gz;
    mpfx_l2w(leader->pos.x, leader->pos.y, leader->pos.z, leader->yaw,
             -1.08f, 0.0f, -0.58f, &gx, &gy, &gz);

    if (!s_rem.inited) {
        s_rem.inited = 1;
        s_rem.x = gx; s_rem.y = gy; s_rem.z = gz;
        s_rem.yaw = leader->yaw;
        s_rem.last_t = gs->time;
    }

    float dt = gs->time - s_rem.last_t;
    s_rem.last_t = gs->time;
    if (dt < 0.0f || dt > 0.5f) dt = 0.016f;

    float dx = gx - s_rem.x, dz = gz - s_rem.z;
    float dist = sqrtf(dx * dx + dz * dz);
    float moving = 0.0f;

    if (dist > 12.0f) {
        s_rem.x = gx; s_rem.z = gz;
    } else if (dist > 0.18f) {
        float step = 5.4f * dt;
        if (step > dist) step = dist;
        s_rem.x += (dx / dist) * step;
        s_rem.z += (dz / dist) * step;
        float tyaw = atan2f(dx, dz);
        float diff = atan2f(sinf(tyaw - s_rem.yaw), cosf(tyaw - s_rem.yaw));
        s_rem.yaw += diff * mpfx_clamp01(dt * 8.0f);
        s_rem.walk_phase += dt * 13.0f;
        moving = 1.0f;
    } else {
        float diff = atan2f(sinf(leader->yaw - s_rem.yaw), cosf(leader->yaw - s_rem.yaw));
        s_rem.yaw += diff * mpfx_clamp01(dt * 3.0f);
    }
    s_rem.y = gy;

    float px = s_rem.x, py = s_rem.y + (moving ? fabsf(sinf(s_rem.walk_phase)) * 0.04f : 0.0f), pz = s_rem.z, yaw = s_rem.yaw;
    float swing = moving ? sinf(s_rem.walk_phase) * 0.10f : 0.0f;
    Vec3 cam_pos = gs->cam_pos;

    mpfx_shadow(s_rem.x, s_rem.y, s_rem.z, 0.36f);

    /* Sleek gray-brown mackerel tabby torso + charcoal stripes */
    mpfx_ellipsoid(px, py, pz, yaw, 0, 0.27f, 0.00f, 0.135f, 0.120f, 0.27f, 8, 5, 0.44f, 0.40f, 0.35f, 1.0f, 1, cam_pos);
    mpfx_ellipsoid(px, py, pz, yaw, 0, 0.34f,  0.10f, 0.115f, 0.055f, 0.032f, 6, 3, 0.15f, 0.13f, 0.12f, 1.0f, 1, cam_pos);
    mpfx_ellipsoid(px, py, pz, yaw, 0, 0.35f,  0.00f, 0.122f, 0.055f, 0.034f, 6, 3, 0.15f, 0.13f, 0.12f, 1.0f, 1, cam_pos);
    mpfx_ellipsoid(px, py, pz, yaw, 0, 0.34f, -0.10f, 0.115f, 0.055f, 0.032f, 6, 3, 0.15f, 0.13f, 0.12f, 1.0f, 1, cam_pos);
    /* Slender paws */
    mpfx_ellipsoid(px, py, pz, yaw, -0.08f, 0.10f,  0.16f + swing, 0.042f, 0.105f, 0.044f, 5, 4, 0.42f, 0.38f, 0.33f, 1.0f, 1, cam_pos);
    mpfx_ellipsoid(px, py, pz, yaw,  0.08f, 0.10f,  0.16f - swing, 0.042f, 0.105f, 0.044f, 5, 4, 0.42f, 0.38f, 0.33f, 1.0f, 1, cam_pos);
    mpfx_ellipsoid(px, py, pz, yaw, -0.08f, 0.10f, -0.16f - swing, 0.042f, 0.105f, 0.044f, 5, 4, 0.42f, 0.38f, 0.33f, 1.0f, 1, cam_pos);
    mpfx_ellipsoid(px, py, pz, yaw,  0.08f, 0.10f, -0.16f + swing, 0.042f, 0.105f, 0.044f, 5, 4, 0.42f, 0.38f, 0.33f, 1.0f, 1, cam_pos);
    /* Head, cream chin/muzzle, dark-outlined pink nose, forehead stripes */
    mpfx_ellipsoid(px, py, pz, yaw, 0, 0.45f, 0.25f, 0.135f, 0.118f, 0.130f, 8, 5, 0.46f, 0.42f, 0.37f, 1.0f, 1, cam_pos);
    mpfx_ellipsoid(px, py, pz, yaw, 0, 0.415f, 0.355f, 0.068f, 0.044f, 0.048f, 6, 4, 0.85f, 0.80f, 0.72f, 1.0f, 1, cam_pos);
    mpfx_ellipsoid(px, py, pz, yaw, 0, 0.435f, 0.398f, 0.025f, 0.018f, 0.016f, 5, 3, 0.82f, 0.48f, 0.46f, 1.0f, 1, cam_pos);
    mpfx_ellipsoid(px, py, pz, yaw, -0.032f, 0.53f, 0.325f, 0.015f, 0.038f, 0.022f, 4, 3, 0.15f, 0.13f, 0.12f, 1.0f, 1, cam_pos);
    mpfx_ellipsoid(px, py, pz, yaw,  0.032f, 0.53f, 0.325f, 0.015f, 0.038f, 0.022f, 4, 3, 0.15f, 0.13f, 0.12f, 1.0f, 1, cam_pos);
    /* Wide pale yellow-green glowing tabby eyes */
    mpfx_ellipsoid(px, py, pz, yaw, -0.056f, 0.468f, 0.352f, 0.030f, 0.028f, 0.018f, 5, 3, 0.74f, 0.86f, 0.46f, 1.0f, 0, cam_pos);
    mpfx_ellipsoid(px, py, pz, yaw,  0.056f, 0.468f, 0.352f, 0.030f, 0.028f, 0.018f, 5, 3, 0.74f, 0.86f, 0.46f, 1.0f, 0, cam_pos);
    mpfx_ellipsoid(px, py, pz, yaw, -0.056f, 0.468f, 0.368f, 0.012f, 0.022f, 0.010f, 4, 3, 0.08f, 0.08f, 0.08f, 1.0f, 0, cam_pos);
    mpfx_ellipsoid(px, py, pz, yaw,  0.056f, 0.468f, 0.368f, 0.012f, 0.022f, 0.010f, 4, 3, 0.08f, 0.08f, 0.08f, 1.0f, 0, cam_pos);
    /* Tall pointed upright ears + pale inner ear */
    mpfx_frustum(px, py, pz, yaw, -0.088f, 0.525f, 0.235f, 0.052f, 0.008f, 0.125f, 5, 0.42f, 0.38f, 0.34f, 1.0f, cam_pos);
    mpfx_frustum(px, py, pz, yaw,  0.088f, 0.525f, 0.235f, 0.052f, 0.008f, 0.125f, 5, 0.42f, 0.38f, 0.34f, 1.0f, cam_pos);
    mpfx_frustum(px, py, pz, yaw, -0.088f, 0.535f, 0.262f, 0.028f, 0.005f, 0.085f, 4, 0.80f, 0.62f, 0.58f, 1.0f, cam_pos);
    mpfx_frustum(px, py, pz, yaw,  0.088f, 0.535f, 0.262f, 0.028f, 0.005f, 0.085f, 4, 0.80f, 0.62f, 0.58f, 1.0f, cam_pos);
    /* Tall ringed question-mark tail with black tip */
    float sway = sinf(gs->time * 3.8f) * 0.06f;
    static const float tail_pts[6][2] = {
        {0.31f, -0.25f}, {0.40f, -0.32f}, {0.51f, -0.35f},
        {0.62f, -0.34f}, {0.72f, -0.28f}, {0.74f, -0.20f}
    };
    for (int s = 0; s < 6; s++) {
        int dark = (s % 2 == 1) || (s == 5);
        float cr = dark ? 0.13f : 0.46f;
        float cg = dark ? 0.12f : 0.42f;
        float cb = dark ? 0.11f : 0.36f;
        float rad = (s == 5) ? 0.036f : 0.034f;
        mpfx_ellipsoid(px, py, pz, yaw, sway * ((float)s / 5.0f),
                       tail_pts[s][0], tail_pts[s][1], rad, 0.052f, rad,
                       5, 4, cr, cg, cb, 1.0f, 1, cam_pos);
    }
}

static void mpfx_draw_critter(const Critter *c, Vec3 cam_pos) {
    if (!c->active) return;
    float hop = fabsf(sinf(c->hop_phase)) * 0.22f;
    float r = c->hit_flash > 0 ? 1.0f : 0.78f;
    float g = c->hit_flash > 0 ? 0.92f : 0.16f;
    float b = c->hit_flash > 0 ? 0.72f : 0.18f;
    mpfx_shadow(c->pos.x, c->pos.y, c->pos.z, 0.44f);
    mpfx_ellipsoid(c->pos.x, c->pos.y + hop, c->pos.z, 0.0f, 0, 0.32f, 0,
                   0.31f, 0.28f, 0.31f, 8, 6, r, g, b, 1.0f, 1, cam_pos);
    mpfx_frustum(c->pos.x, c->pos.y + hop, c->pos.z, 0.0f, 0, 0.56f, 0,
                 0.15f, 0.0f, 0.22f, 6, 1.0f, 0.58f, 0.18f, 1.0f, cam_pos);
}

/* Tier 1 Moss Pool perimeter: curved mossy banks, glowing crystals, waterfall & fireflies */
static void mpfx_draw_environment(const GameState *gs) {
    if (gs->current_region != REGION_MOSS_POOL) return;
    Vec3 cam_pos = gs->cam_pos;
    float t = gs->time;

    /* Curved mossy pool bank mounds around the outer edge (keeps center clear) */
    for (int i = 0; i < 14; i++) {
        float ang = (float)i / 14.0f * 2.0f * M_PI;
        float rad = MPFX_ARENA_R + 1.4f + 0.8f * sinf(i * 2.3f);
        float rx = 2.0f + 0.7f * cosf(i * 1.7f);
        float ry = 0.75f + 0.55f * (0.5f + 0.5f * sinf(i * 3.1f));
        float rz = 1.6f + 0.5f * sinf(i * 1.3f);
        float mx = cosf(ang) * rad, mz = sinf(ang) * rad;
        mpfx_ellipsoid(mx, -0.20f, mz, -ang, 0, 0, 0, rx, ry, rz, 6, 3,
                       0.14f, 0.34f, 0.24f, 1.0f, 1, cam_pos);
        /* Occasional cliffside glowing crystal spire */
        if (i % 2 == 0) {
            int pink = (i % 4 == 0);
            float cr = pink ? 0.92f : 0.22f;
            float cg = pink ? 0.42f : 0.92f;
            float cb = pink ? 0.86f : 0.96f;
            float ch = 1.15f + 0.45f * sinf(i * 1.9f);
            mpfx_frustum(mx, ry * 0.45f, mz, ang, 0, 0, 0, 0.30f, 0.04f, ch, 5,
                         cr, cg, cb, 0.92f, cam_pos);
            mpfx_glow(mx, ry * 0.45f + ch * 0.65f, mz, 0.0f, 0, 0, 0,
                      0.26f, cr, cg, cb, cam_pos);
        }
    }

    /* Distant north cliff waterfall ribbons + rising mist puffs */
    float wz = -MPFX_ARENA_R - 2.4f;
    for (int w = -1; w <= 1; w++) {
        float shimmer = 0.32f + 0.14f * sinf(t * 4.2f + w * 1.5f);
        mpfx_box_rot((float)w * 1.15f, 3.0f, wz, 0.0f, 0, 0, 0,
                     0.52f, 3.2f, 0.16f, 0.42f, 0.86f, 0.96f, shimmer, cam_pos);
    }
    for (int m = 0; m < 5; m++) {
        float mp = fmodf(t * 0.85f + (float)m * 0.62f, 2.2f);
        mpfx_ellipsoid((float)(m - 2) * 0.85f + sinf(t + m) * 0.25f,
                       0.25f + mp * 0.65f, wz + 0.85f, 0.0f,
                       0, 0, 0, 0.95f, 0.48f, 0.55f, 6, 3,
                       0.58f, 0.90f, 0.95f, 0.16f * (1.0f - mp / 2.2f), 0, cam_pos);
    }

    /* Drifting golden-green fireflies */
    for (int f = 0; f < 16; f++) {
        float fa = (float)f * 0.85f + t * (0.18f + 0.03f * (f % 4));
        float fr = 4.2f + (float)(f % 5) * 2.1f;
        float fx = cosf(fa) * fr;
        float fz = sinf(fa) * fr;
        float fy = 1.05f + 0.75f * sinf(t * 1.7f + (float)f * 1.3f);
        mpfx_ellipsoid(fx, fy, fz, 0.0f, 0, 0, 0, 0.055f, 0.055f, 0.055f, 4, 2,
                       0.98f, 0.92f, 0.45f, 0.88f, 0, cam_pos);
        mpfx_ellipsoid(fx, fy, fz, 0.0f, 0, 0, 0, 0.16f, 0.16f, 0.16f, 4, 2,
                       0.64f, 1.00f, 0.55f, 0.18f, 0, cam_pos);
    }
}

/* Draws mushroom pads, all 4 player slots, critters, bolts, and particles */
static void mpfx_draw_scene_actors(const GameState *gs) {
    for (int i = 0; i < MAX_MUSHROOM_PADS; i++) {
        if (!gs->pads[i].active) continue;
        float s = 1.0f + 0.06f * sinf(gs->pads[i].pulse);
        Vec3 mp = gs->pads[i].pos;
        mpfx_shadow(mp.x, mp.y, mp.z, 0.72f * s);
        mpfx_frustum(mp.x, mp.y, mp.z, 0.0f, 0, 0, 0, 0.22f, 0.16f, 0.26f, 8,
                     0.62f, 0.80f, 0.76f, 1.0f, gs->cam_pos);
        mpfx_ellipsoid(mp.x, mp.y, mp.z, 0.0f, 0, 0.26f, 0,
                       0.62f * s, 0.22f, 0.62f * s, 10, 5,
                       0.22f, 0.96f, 0.68f, 0.95f, 0, gs->cam_pos);
    }

    for (int i = 0; i < MAX_PLAYERS; i++) mpfx_draw_player(&gs->players[i], gs->time, gs->cam_pos);
    for (int i = 0; i < MAX_CRITTERS; i++) mpfx_draw_critter(&gs->critters[i], gs->cam_pos);

    for (int i = 0; i < MAX_BOLTS; i++) {
        if (!gs->bolts[i].active) continue;
        Vec3 bp = gs->bolts[i].pos;
        mpfx_glow(bp.x, bp.y, bp.z, 0.0f, 0, 0, 0, 0.14f, 1.0f, 0.88f, 0.30f, gs->cam_pos);
    }

    for (int i = 0; i < MAX_PARTICLES; i++) {
        const Particle *pt = &gs->particles[i];
        if (!pt->active) continue;
        mpfx_ellipsoid(pt->pos.x, pt->pos.y, pt->pos.z, 0.0f, 0, 0, 0,
                       pt->size * 0.6f, pt->size * 0.6f, pt->size * 0.6f,
                       5, 3, pt->r, pt->g, pt->b, pt->a, 0, gs->cam_pos);
    }
}

#endif /* MIDNIGHT_PARTY_FX_H */
