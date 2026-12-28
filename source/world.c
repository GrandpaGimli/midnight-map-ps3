#include "game.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <tiny3d.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

static int s_region = REGION_MOSS_POOL;

typedef struct {
    float x, y, z;
    int dest_region;
    float sx, sy, sz;
    const char *label;
} PortalDef;

static const char *REGION_NAMES[NUM_REGIONS] = {
    "WHISPERING MOSS POOL",
    "CHIMING STREAMS",
    "CRYSTAL FLOWER FOREST",
    "SEA TURTLE COAST",
    "FRONTIER FARMSTEAD"
};

static const PortalDef PORTALS[NUM_REGIONS][4] = {
    /* 0: Moss Pool (hub) */
    {
        {  0.0f, 3.6f, -24.5f, REGION_CHIMING_STREAMS,   0.0f, 0.2f,  19.0f, "CHIMING STREAMS" },
        { 26.5f, 0.0f,   0.0f, REGION_CRYSTAL_FOREST,  -19.5f, 0.2f,   0.0f, "CRYSTAL FOREST"  },
        {-26.5f, 0.0f,   0.0f, REGION_TURTLE_COAST,     19.5f, 0.2f,   0.0f, "TURTLE COAST"    },
        {  0.0f, 0.0f,  26.5f, REGION_FARMSTEAD,         0.0f, 0.2f, -19.5f, "FARMSTEAD"       }
    },
    /* 1: Chiming Streams */
    {
        {  0.0f, 0.0f,  26.5f, REGION_MOSS_POOL,         0.0f, 0.2f, -10.5f, "MOSS POOL"       },
        { 26.5f, 0.0f,   0.0f, REGION_CRYSTAL_FOREST,  -19.5f, 0.2f,   0.0f, "CRYSTAL FOREST"  },
        {-26.5f, 0.0f,   0.0f, REGION_TURTLE_COAST,     19.5f, 0.2f,   0.0f, "TURTLE COAST"    },
        {  0.0f, 0.0f, -26.5f, REGION_FARMSTEAD,         0.0f, 0.2f,  19.5f, "FARMSTEAD"       }
    },
    /* 2: Crystal Flower Forest */
    {
        {-26.5f, 0.0f,   0.0f, REGION_MOSS_POOL,        19.5f, 0.2f,   0.0f, "MOSS POOL"       },
        {  0.0f, 0.0f, -26.5f, REGION_CHIMING_STREAMS,   0.0f, 0.2f,  19.0f, "CHIMING STREAMS" },
        { 26.5f, 0.0f,   0.0f, REGION_TURTLE_COAST,    -19.5f, 0.2f,   0.0f, "TURTLE COAST"    },
        {  0.0f, 0.0f,  26.5f, REGION_FARMSTEAD,         0.0f, 0.2f, -19.5f, "FARMSTEAD"       }
    },
    /* 3: Sea Turtle Coast */
    {
        { 26.5f, 0.0f,   0.0f, REGION_MOSS_POOL,       -19.5f, 0.2f,   0.0f, "MOSS POOL"       },
        {  0.0f, 0.0f, -26.5f, REGION_CHIMING_STREAMS,   0.0f, 0.2f,  19.0f, "CHIMING STREAMS" },
        {-26.5f, 0.0f,   0.0f, REGION_CRYSTAL_FOREST,   19.5f, 0.2f,   0.0f, "CRYSTAL FOREST"  },
        {  0.0f, 0.55f, 24.0f, REGION_FARMSTEAD,         0.0f, 0.2f, -19.5f, "FARMSTEAD"       }
    },
    /* 4: Frontier Farmstead */
    {
        {  0.0f, 0.0f, -26.5f, REGION_MOSS_POOL,         0.0f, 0.2f,  18.5f, "MOSS POOL"       },
        { 26.5f, 0.0f,   0.0f, REGION_CRYSTAL_FOREST,  -19.5f, 0.2f,   0.0f, "CRYSTAL FOREST"  },
        {-26.5f, 0.0f,   0.0f, REGION_TURTLE_COAST,     19.5f, 0.2f,   0.0f, "TURTLE COAST"    },
        {  0.0f, 0.0f,  26.5f, REGION_CHIMING_STREAMS,   0.0f, 0.2f, -19.5f, "CHIMING STREAMS" }
    }
};

static float clampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static int near_cam(const GameState *gs, float x, float z, float max_d) {
    float dx = x - gs->cam_target.x;
    float dz = z - gs->cam_target.z;
    return (dx * dx + dz * dz) <= (max_d * max_d);
}

static void v_pt(float x, float y, float z, float r, float g, float b, float a) {
    tiny3d_VertexPos(x, y, z);
    tiny3d_VertexFcolor(r, g, b, a);
}

static void draw_quad_col(
    float x0, float y0, float z0, float x1, float y1, float z1,
    float x2, float y2, float z2, float x3, float y3, float z3,
    float r, float g, float b, float a
) {
    tiny3d_SetPolygon(TINY3D_QUADS);
    v_pt(x0, y0, z0, r, g, b, a);
    v_pt(x1, y1, z1, r, g, b, a);
    v_pt(x2, y2, z2, r, g, b, a);
    v_pt(x3, y3, z3, r, g, b, a);
    tiny3d_End();
}

static void draw_quad_grad(
    float x0, float y0, float z0, float r0, float g0, float b0,
    float x1, float y1, float z1, float r1, float g1, float b1,
    float x2, float y2, float z2, float r2, float g2, float b2,
    float x3, float y3, float z3, float r3, float g3, float b3,
    float a
) {
    tiny3d_SetPolygon(TINY3D_QUADS);
    v_pt(x0, y0, z0, r0, g0, b0, a);
    v_pt(x1, y1, z1, r1, g1, b1, a);
    v_pt(x2, y2, z2, r2, g2, b2, a);
    v_pt(x3, y3, z3, r3, g3, b3, a);
    tiny3d_End();
}

static void draw_box(float cx, float cy, float cz, float wx, float wy, float wz,
                     float r, float g, float b, float a) {
    float x0 = cx - wx * 0.5f, x1 = cx + wx * 0.5f;
    float y0 = cy - wy * 0.5f, y1 = cy + wy * 0.5f;
    float z0 = cz - wz * 0.5f, z1 = cz + wz * 0.5f;

    draw_quad_col(x0, y1, z0, x1, y1, z0, x1, y1, z1, x0, y1, z1,
                  clampf(r * 1.22f, 0, 1), clampf(g * 1.22f, 0, 1), clampf(b * 1.22f, 0, 1), a);
    draw_quad_grad(x0, y0, z1, r * 0.80f, g * 0.80f, b * 0.85f,
                   x1, y0, z1, r * 0.80f, g * 0.80f, b * 0.85f,
                   x1, y1, z1, clampf(r * 1.06f, 0, 1), clampf(g * 1.06f, 0, 1), clampf(b * 1.06f, 0, 1),
                   x0, y1, z1, clampf(r * 1.06f, 0, 1), clampf(g * 1.06f, 0, 1), clampf(b * 1.06f, 0, 1), a);
    draw_quad_col(x1, y0, z0, x0, y0, z0, x0, y1, z0, x1, y1, z0,
                  r * 0.65f, g * 0.68f, b * 0.74f, a);
    draw_quad_col(x0, y0, z0, x0, y0, z1, x0, y1, z1, x0, y1, z0,
                  r * 0.78f, g * 0.80f, b * 0.86f, a);
    draw_quad_col(x1, y0, z1, x1, y0, z0, x1, y1, z0, x1, y1, z1,
                  r * 0.90f, g * 0.88f, b * 0.82f, a);
    draw_quad_col(x0, y0, z1, x0, y0, z0, x1, y0, z0, x1, y0, z1,
                  r * 0.45f, g * 0.45f, b * 0.50f, a);
}

static void draw_disc(float cx, float cy, float cz, float rad, int segs,
                      float r, float g, float b, float a) {
    tiny3d_SetPolygon(TINY3D_TRIANGLES);
    for (int i = 0; i < segs; i++) {
        float a0 = (float)i * (2.0f * M_PI / segs);
        float a1 = (float)(i + 1) * (2.0f * M_PI / segs);
        v_pt(cx, cy, cz, r, g, b, a);
        v_pt(cx + cosf(a0) * rad, cy, cz + sinf(a0) * rad, r, g, b, a);
        v_pt(cx + cosf(a1) * rad, cy, cz + sinf(a1) * rad, r, g, b, a);
    }
    tiny3d_End();
}

static void draw_ring(float cx, float cy, float cz, float rin, float rout, int segs,
                      float r, float g, float b, float a) {
    tiny3d_SetPolygon(TINY3D_QUADS);
    for (int i = 0; i < segs; i++) {
        float a0 = (float)i * (2.0f * M_PI / segs);
        float a1 = (float)(i + 1) * (2.0f * M_PI / segs);
        float c0 = cosf(a0), s0 = sinf(a0);
        float c1 = cosf(a1), s1 = sinf(a1);
        v_pt(cx + c0 * rin,  cy, cz + s0 * rin,  r, g, b, a);
        v_pt(cx + c0 * rout, cy, cz + s0 * rout, r, g, b, a * 0.25f);
        v_pt(cx + c1 * rout, cy, cz + s1 * rout, r, g, b, a * 0.25f);
        v_pt(cx + c1 * rin,  cy, cz + s1 * rin,  r, g, b, a);
    }
    tiny3d_End();
}

static void draw_crystal_flower(float x, float z, float scale, float t, float r, float g, float b) {
    float sway = sinf(t * 2.1f + x * 0.7f + z * 0.5f) * 0.14f;
    float h = 1.65f * scale;
    draw_box(x + sway * 0.3f, h * 0.5f, z, 0.22f * scale, h, 0.22f * scale, 0.14f, 0.44f, 0.24f, 1.0f);
    draw_box(x + sway, h + 0.35f * scale, z, 0.78f * scale, 0.78f * scale, 0.78f * scale, r, g, b, 1.0f);
    draw_box(x + sway, h + 0.72f * scale, z, 0.46f * scale, 0.46f * scale, 0.46f * scale,
             clampf(r + 0.25f, 0, 1), clampf(g + 0.25f, 0, 1), clampf(b + 0.25f, 0, 1), 1.0f);
    draw_disc(x, 0.04f, z, 1.85f * scale, 12, r, g, b, 0.22f + 0.06f * sinf(t * 3.0f + x));
}

static void draw_tree(float x, float z, float h, float cr, float cg, float cb) {
    draw_box(x, h * 0.36f, z, 0.72f, h * 0.72f, 0.72f, 0.28f, 0.19f, 0.13f, 1.0f);
    draw_box(x, h * 0.78f, z, 3.0f, 1.9f, 3.0f, cr, cg, cb, 1.0f);
    draw_box(x, h * 1.02f, z, 2.0f, 1.4f, 2.0f, clampf(cr * 1.25f, 0, 1), clampf(cg * 1.25f, 0, 1), clampf(cb * 1.20f, 0, 1), 1.0f);
}

static void draw_portal_arch(const PortalDef *p, float t, int idx, int unlocked) {
    float pulse = 0.76f + 0.24f * sinf(t * 3.2f + (float)idx * 1.4f);
    float gr = unlocked ? 0.22f : 0.96f;
    float gg = unlocked ? 0.94f : 0.76f;
    float gb = unlocked ? 0.78f : 0.30f;

    /* Bright ground beacon ring so exits are unmistakable */
    draw_ring(p->x, p->y + 0.06f, p->z, 1.2f, 2.5f, 16, gr, gg, gb, 0.65f * pulse);
    draw_disc(p->x, p->y + 0.04f, p->z, 1.65f, 14, gr, gg, gb, 0.28f * pulse);

    if (fabsf(p->x) > fabsf(p->z)) {
        /* East / West arch */
        draw_box(p->x, p->y + 2.0f, p->z - 1.85f, 0.9f, 4.0f, 0.8f, 0.32f, 0.35f, 0.38f, 1.0f);
        draw_box(p->x, p->y + 2.0f, p->z + 1.85f, 0.9f, 4.0f, 0.8f, 0.32f, 0.35f, 0.38f, 1.0f);
        draw_box(p->x, p->y + 4.1f, p->z, 1.1f, 0.85f, 4.6f, 0.28f, 0.31f, 0.35f, 1.0f);
        draw_box(p->x, p->y + 2.0f, p->z, 0.18f, 3.4f, 2.9f, gr, gg, gb, 0.58f * pulse);
    } else {
        /* North / South arch */
        draw_box(p->x - 1.85f, p->y + 2.0f, p->z, 0.8f, 4.0f, 0.9f, 0.32f, 0.35f, 0.38f, 1.0f);
        draw_box(p->x + 1.85f, p->y + 2.0f, p->z, 0.8f, 4.0f, 0.9f, 0.32f, 0.35f, 0.38f, 1.0f);
        draw_box(p->x, p->y + 4.1f, p->z, 4.6f, 0.85f, 1.1f, 0.28f, 0.31f, 0.35f, 1.0f);
        draw_box(p->x, p->y + 2.0f, p->z, 2.9f, 3.4f, 0.18f, gr, gg, gb, 0.58f * pulse);
    }
    /* Floating portal crystal spire above arch */
    draw_box(p->x, p->y + 5.1f + 0.18f * sinf(t * 2.8f + idx), p->z, 0.55f, 0.72f, 0.55f, gr, gg, gb, 0.92f);
}

static void draw_switch_pad(const GameState *gs, float x, float y, float z) {
    float r = gs->switch_pressed ? 0.22f : 1.00f;
    float g = gs->switch_pressed ? 0.96f : 0.78f;
    float b = gs->switch_pressed ? 0.56f : 0.20f;
    float h = gs->switch_pressed ? 0.10f : 0.26f;
    draw_disc(x, y + 0.04f, z, 1.6f, 14, r, g, b, 0.30f);
    draw_box(x, y + h * 0.5f, z, 1.5f, h, 1.5f, r, g, b, 1.0f);
}

void world_set_region(int region) {
    if (region < 0) region = 0;
    if (region >= NUM_REGIONS) region = NUM_REGIONS - 1;
    s_region = region;
}

const char *world_region_name(int region) {
    if (region < 0 || region >= NUM_REGIONS) return REGION_NAMES[0];
    return REGION_NAMES[region];
}

void world_get_region_spawn(int region, Vec3 *out) {
    if (!out) return;
    if (region == REGION_MOSS_POOL)      *out = (Vec3){ 0.0f, 0.2f, -3.5f };
    else if (region == REGION_TURTLE_COAST) *out = (Vec3){ 0.0f, 0.2f, 3.0f };
    else                                 *out = (Vec3){ 0.0f, 0.2f, 0.0f };
}

int world_check_portal(Vec3 pos, int *dest_region, Vec3 *dest_spawn,
                       char *prompt_out, int prompt_sz) {
    if (prompt_out && prompt_sz > 0) prompt_out[0] = '\0';
    for (int i = 0; i < 4; i++) {
        const PortalDef *p = &PORTALS[s_region][i];
        float dx = pos.x - p->x;
        float dz = pos.z - p->z;
        float d2 = dx * dx + dz * dz;
        if (d2 <= 4.2f * 4.2f && prompt_out && prompt_sz > 0) {
            snprintf(prompt_out, (size_t)prompt_sz, "PORTAL: %s", p->label);
        }
        if (d2 <= 2.3f * 2.3f && fabsf(pos.y - p->y) < 2.2f) {
            if (dest_region) *dest_region = p->dest_region;
            if (dest_spawn) *dest_spawn = (Vec3){ p->sx, p->sy, p->sz };
            return 1;
        }
    }
    return 0;
}

void world_get_switch_pos(Vec3 *out) {
    if (!out) return;
    if (s_region == REGION_MOSS_POOL) *out = (Vec3){ -7.5f, 0.0f, -4.0f };
    else                              *out = (Vec3){ -6.0f, 0.0f, -4.0f };
}

void world_get_door_pos(Vec3 *out) {
    if (!out) return;
    const PortalDef *p = &PORTALS[s_region][0];
    *out = (Vec3){ p->x, p->y, p->z };
}

float world_ground_height(float x, float z, int *on_water, int *on_stairs) {
    if (on_water) *on_water = 0;
    if (on_stairs) *on_stairs = 0;

    if (s_region == REGION_MOSS_POOL) {
        /* Upper doorway terrace */
        if (x >= -5.2f && x <= 5.2f && z >= -28.0f && z <= -21.0f) return 3.6f;
        /* Wide stone staircase ramp leading up to the north terrace */
        if (x >= -2.8f && x <= 2.8f && z >= -21.0f && z <= -14.0f) {
            if (on_stairs) *on_stairs = 1;
            float t = clampf((-14.0f - z) / 7.0f, 0.0f, 1.0f);
            return t * 3.6f;
        }
        /* Stone bridges crossing foreground pond */
        float dx = x, dz = z - 7.5f;
        float d2 = dx * dx + dz * dz;
        if (d2 <= 2.2f * 2.2f) return 0.25f;
        if (d2 <= 6.2f * 6.2f) {
            if (fabsf(x) <= 1.55f || fabsf(dz) <= 1.35f) return 0.20f;
            if (on_water) *on_water = 1;
            return -0.25f;
        }
        return 0.0f;
    }

    if (s_region == REGION_CHIMING_STREAMS) {
        /* Central chime dais */
        if (x * x + z * z <= 4.4f * 4.4f) return 0.30f;
        /* Twin rivers at x = +-11 with wide wooden bridges at z = -14, 0, +14 */
        if (fabsf(x - 11.0f) < 2.2f || fabsf(x + 11.0f) < 2.2f) {
            if (fabsf(z) < 2.4f || fabsf(z - 14.0f) < 2.4f || fabsf(z + 14.0f) < 2.4f) {
                return 0.22f;
            }
            if (on_water) *on_water = 1;
            return -0.25f;
        }
        return 0.0f;
    }

    if (s_region == REGION_CRYSTAL_FOREST) {
        if (x * x + (z + 4.0f) * (z + 4.0f) <= 4.2f * 4.2f) return 0.20f;
        return 0.0f;
    }

    if (s_region == REGION_TURTLE_COAST) {
        /* Ocean past z = 14 with wide wooden pier down the middle */
        if (z > 14.0f) {
            if (fabsf(x) <= 2.8f && z <= 27.5f) return 0.55f;
            if (on_water) *on_water = 1;
            return -0.35f;
        }
        return 0.0f;
    }

    /* REGION_FARMSTEAD */
    {
        float dx = x - 16.0f, dz = z - 12.0f;
        if (dx * dx + dz * dz <= 4.2f * 4.2f) {
            if (on_water) *on_water = 1;
            return -0.25f;
        }
        return 0.0f;
    }
}

int world_is_walkable(float x, float z, float y) {
    (void)y;
    int on_water = 0;
    world_ground_height(x, z, &on_water, NULL);
    return !on_water && fabsf(x) <= WORLD_HALF_SIZE && fabsf(z) <= WORLD_HALF_SIZE;
}

void world_resolve_bounds(Vec3 *pos, int *fell_in_pond) {
    float lim = WORLD_HALF_SIZE - 0.6f;
    if (pos->x < -lim) pos->x = -lim;
    if (pos->x >  lim) pos->x =  lim;
    if (pos->z < -lim) pos->z = -lim;
    if (pos->z >  lim) pos->z =  lim;

    if (fell_in_pond) {
        int on_water = 0;
        world_ground_height(pos->x, pos->z, &on_water, NULL);
        *fell_in_pond = (on_water && pos->y <= 0.02f) ? 1 : 0;
    }
}

void world_draw(const GameState *gs) {
    float t = gs->time;

    /* 1. Wide sky backdrop anchored behind the north horizon */
    float sky_b0 = 0.24f, sky_b1 = 0.13f;
    float sky_g0 = 0.22f, sky_g1 = 0.08f;
    float sky_r0 = 0.05f, sky_r1 = 0.02f;
    if (s_region == REGION_TURTLE_COAST) { sky_r0 = 0.06f; sky_g0 = 0.28f; sky_b0 = 0.42f; }
    else if (s_region == REGION_FARMSTEAD) { sky_r0 = 0.24f; sky_g0 = 0.19f; sky_b0 = 0.16f; }
    else if (s_region == REGION_CRYSTAL_FOREST) { sky_r0 = 0.12f; sky_g0 = 0.08f; sky_b0 = 0.28f; }

    draw_quad_grad(-76, -4, -40, sky_r0, sky_g0, sky_b0,
                    76, -4, -40, sky_r0, sky_g0, sky_b0,
                    76, 36, -40, sky_r1, sky_g1, sky_b1,
                   -76, 36, -40, sky_r1, sky_g1, sky_b1, 1.0f);

    /* 2. Massive 64x64 Region Floor + Crossroad Trails to all 4 portals */
    float gr = 0.15f, gg = 0.34f, gb = 0.18f;
    float pr = 0.36f, pg = 0.32f, pb = 0.24f;
    if (s_region == REGION_CHIMING_STREAMS)     { gr = 0.12f; gg = 0.38f; gb = 0.30f; }
    else if (s_region == REGION_CRYSTAL_FOREST) { gr = 0.13f; gg = 0.24f; gb = 0.28f; pr = 0.26f; pg = 0.28f; pb = 0.36f; }
    else if (s_region == REGION_TURTLE_COAST)   { gr = 0.64f; gg = 0.56f; gb = 0.36f; pr = 0.50f; pg = 0.44f; pb = 0.30f; }
    else if (s_region == REGION_FARMSTEAD)      { gr = 0.24f; gg = 0.38f; gb = 0.16f; pr = 0.44f; pg = 0.34f; pb = 0.20f; }

    draw_box(0.0f, -0.6f, 0.0f, 64.0f, 1.2f, 64.0f, gr, gg, gb, 1.0f);
    /* Dirt/stone crossroad trails pointing straight toward all 4 exits */
    draw_box(0.0f, 0.01f, 0.0f, 54.0f, 0.04f, 3.2f, pr, pg, pb, 0.90f);
    draw_box(0.0f, 0.01f, 0.0f, 3.2f, 0.04f, 54.0f, pr, pg, pb, 0.90f);

    /* 3. Region-Specific Landmarks & Terrain */
    if (s_region == REGION_MOSS_POOL) {
        /* Shimmering pond + bridges + center shrine */
        float wy = 0.04f + 0.03f * sinf(t * 2.2f);
        draw_disc(0.0f, wy, 7.5f, 6.2f, 20, 0.08f, 0.44f, 0.60f, 0.92f);
        draw_disc(0.0f, wy + 0.02f, 7.5f, 4.4f, 16, 0.14f, 0.64f, 0.78f, 0.62f);
        draw_box(0.0f, 0.10f, 7.5f, 3.1f, 0.22f, 12.6f, 0.38f, 0.41f, 0.43f, 1.0f);
        draw_box(0.0f, 0.10f, 7.5f, 12.6f, 0.22f, 2.7f, 0.38f, 0.41f, 0.43f, 1.0f);
        draw_disc(0.0f, 0.22f, 7.5f, 2.2f, 14, 0.40f, 0.44f, 0.46f, 1.0f);
        draw_box(0.0f, 0.95f, 7.5f, 0.9f, 1.2f, 0.9f, 0.42f, 0.46f, 0.48f, 1.0f);
        draw_box(0.0f, 1.85f + 0.12f * sinf(t * 3.5f), 7.5f, 0.50f, 0.50f, 0.50f, 0.30f, 0.95f, 0.85f, 1.0f);

        /* 11-step wide staircase + north terrace */
        for (int i = 0; i < 11; i++) {
            float sz = -14.3f - (float)i * 0.64f;
            float sy = 0.16f + (float)i * 0.32f;
            draw_box(0.0f, sy, sz, 5.4f, 0.36f, 0.72f, 0.36f, 0.39f, 0.42f, 1.0f);
        }
        draw_box(0.0f, 1.8f, -24.5f, 10.4f, 3.6f, 7.0f, 0.20f, 0.36f, 0.22f, 1.0f);

        /* Crooked Watchtower on far NW cliff */
        if (near_cam(gs, -20.0f, -18.0f, 44.0f)) {
            float p = 0.82f + 0.18f * sinf(t * 2.8f);
            draw_box(-20.0f, 7.0f, -18.0f, 4.6f, 14.0f, 4.6f, 0.14f, 0.20f, 0.25f, 1.0f);
            draw_box(-20.0f, 14.5f, -18.0f, 5.6f, 1.8f, 5.6f, 0.10f, 0.14f, 0.19f, 1.0f);
            draw_box(-20.0f, 10.5f, -15.6f, 1.1f, 1.5f, 0.2f, 1.0f * p, 0.74f * p, 0.20f, 1.0f);
            draw_box(-20.9f, 7.4f, -15.6f, 0.9f, 1.2f, 0.2f, 1.0f * p, 0.68f * p, 0.18f, 1.0f);
            draw_box(-19.1f, 7.4f, -15.6f, 0.9f, 1.2f, 0.2f, 1.0f * p, 0.68f * p, 0.18f, 1.0f);
        }

        /* Crystal flowers scattered through the large moss clearing */
        static const float fl[][3] = {
            {-9,-3,1.2f}, {-14,8,1.1f}, {9,-5,1.25f}, {13,9,1.0f}, {-6,-11,1.1f},
            {7,-12,1.1f}, {-18,16,1.3f}, {18,-14,1.2f}, {16,18,1.1f}, {-16,-12,1.1f}
        };
        for (int i = 0; i < 10; i++) {
            if (!near_cam(gs, fl[i][0], fl[i][1], 34.0f)) continue;
            if (i % 3 == 0)      draw_crystal_flower(fl[i][0], fl[i][1], fl[i][2], t, 0.84f, 0.30f, 1.00f);
            else if (i % 3 == 1) draw_crystal_flower(fl[i][0], fl[i][1], fl[i][2], t, 1.00f, 0.78f, 0.24f);
            else                 draw_crystal_flower(fl[i][0], fl[i][1], fl[i][2], t, 0.28f, 0.96f, 0.78f);
        }

        /* Perimeter forest trees */
        for (int i = -3; i <= 3; i++) {
            if (i == 0) continue;
            float tx = (float)i * 8.2f;
            if (near_cam(gs, tx, -27.5f, 36.0f)) draw_tree(tx, -27.5f, 6.2f + (float)((i + 5) % 3), 0.08f, 0.28f, 0.20f);
            if (near_cam(gs, tx,  27.5f, 36.0f)) draw_tree(tx,  27.5f, 5.8f + (float)((i + 7) % 3), 0.09f, 0.30f, 0.21f);
        }
    } else if (s_region == REGION_CHIMING_STREAMS) {
        /* Twin turquoise rivers */
        float wy = 0.05f + 0.02f * sinf(t * 2.5f);
        draw_box(-11.0f, wy, 0.0f, 4.4f, 0.10f, 62.0f, 0.10f, 0.56f, 0.74f, 0.92f);
        draw_box( 11.0f, wy, 0.0f, 4.4f, 0.10f, 62.0f, 0.10f, 0.56f, 0.74f, 0.92f);
        /* 6 wooden bridges crossing both rivers */
        static const float bzs[3] = { -14.0f, 0.0f, 14.0f };
        for (int b = 0; b < 3; b++) {
            draw_box(-11.0f, 0.14f, bzs[b], 5.4f, 0.18f, 4.8f, 0.44f, 0.30f, 0.17f, 1.0f);
            draw_box( 11.0f, 0.14f, bzs[b], 5.4f, 0.18f, 4.8f, 0.44f, 0.30f, 0.17f, 1.0f);
        }
        /* Central Chime Dais */
        draw_disc(0.0f, 0.28f, 0.0f, 4.4f, 18, 0.32f, 0.52f, 0.50f, 1.0f);
        for (int c = 0; c < 4; c++) {
            float a = (float)c * (M_PI * 0.5f) + 0.78f;
            float cx = cosf(a) * 3.2f, cz = sinf(a) * 3.2f;
            draw_box(cx, 1.8f, cz, 0.48f, 3.2f, 0.48f, 0.42f, 0.90f, 0.92f, 0.92f);
            draw_box(cx, 3.6f, cz, 0.65f, 0.42f, 0.65f, 1.0f, 0.86f, 0.32f, 1.0f);
        }
        for (int i = -2; i <= 2; i++) {
            if (near_cam(gs, -20.0f, i * 10.0f, 34.0f)) draw_crystal_flower(-20.0f, i * 10.0f, 1.25f, t, 0.26f, 0.92f, 0.96f);
            if (near_cam(gs,  20.0f, i * 10.0f, 34.0f)) draw_crystal_flower( 20.0f, i * 10.0f, 1.25f, t, 0.30f, 0.96f, 0.72f);
        }
    } else if (s_region == REGION_CRYSTAL_FOREST) {
        /* Central shrine platform */
        draw_disc(0.0f, 0.18f, -4.0f, 4.2f, 16, 0.26f, 0.24f, 0.44f, 1.0f);
        draw_box(0.0f, 2.2f, -4.0f, 1.3f, 4.0f, 1.3f, 0.78f, 0.32f, 1.0f, 0.94f);
        for (int i = 0; i < 16; i++) {
            float a = (float)i * (2.0f * M_PI / 16.0f);
            float rad = 12.0f + (float)(i % 3) * 5.2f;
            float fx = cosf(a) * rad, fz = sinf(a) * rad;
            if (!near_cam(gs, fx, fz, 34.0f)) continue;
            if (i % 2 == 0) draw_tree(fx, fz, 7.2f + (float)(i % 3), 0.22f, 0.12f, 0.38f);
            else            draw_crystal_flower(fx, fz, 1.5f, t, i % 4 == 1 ? 0.92f : 0.26f, i % 4 == 1 ? 0.36f : 0.94f, 0.96f);
        }
    } else if (s_region == REGION_TURTLE_COAST) {
        /* Turquoise ocean & wooden pier */
        float wy = 0.04f + 0.04f * sinf(t * 1.9f);
        draw_box(0.0f, wy, 23.0f, 64.0f, 0.10f, 18.0f, 0.08f, 0.50f, 0.74f, 0.92f);
        draw_box(0.0f, 0.30f, 20.5f, 5.6f, 0.50f, 14.0f, 0.46f, 0.32f, 0.18f, 1.0f);
        /* Giant Stone Sea Turtle Landmark on West Beach */
        if (near_cam(gs, -14.0f, -6.0f, 40.0f)) {
            draw_box(-14.0f, 1.3f, -6.0f, 5.8f, 2.2f, 7.2f, 0.24f, 0.48f, 0.42f, 1.0f);
            draw_box(-14.0f, 2.5f, -6.0f, 4.2f, 0.9f, 5.2f, 0.30f, 0.56f, 0.46f, 1.0f);
            draw_box(-14.0f, 1.1f, -1.6f, 1.8f, 1.4f, 2.0f, 0.34f, 0.54f, 0.44f, 1.0f);
        }
        /* Lighthouse on NE cliff */
        if (near_cam(gs, 18.0f, -16.0f, 44.0f)) {
            float lp = 0.75f + 0.25f * sinf(t * 4.0f);
            draw_box(18.0f, 4.5f, -16.0f, 3.2f, 9.0f, 3.2f, 0.86f, 0.86f, 0.84f, 1.0f);
            draw_box(18.0f, 9.8f, -16.0f, 2.2f, 1.6f, 2.2f, 1.0f * lp, 0.92f * lp, 0.38f, 1.0f);
        }
        for (int i = -2; i <= 2; i++) {
            float fx = (float)i * 9.5f;
            if (near_cam(gs, fx, -14.0f, 34.0f)) draw_crystal_flower(fx, -14.0f, 1.0f, t, 0.28f, 0.94f, 0.88f);
        }
    } else {
        /* Frontier Farmstead: warm barn, windmill, pasture pond & hay bales */
        draw_disc(16.0f, 0.04f, 12.0f, 4.2f, 16, 0.10f, 0.48f, 0.62f, 0.92f);
        if (near_cam(gs, -14.0f, -14.0f, 42.0f)) {
            /* Barn */
            draw_box(-14.0f, 3.0f, -14.0f, 8.6f, 6.0f, 6.8f, 0.62f, 0.18f, 0.16f, 1.0f);
            draw_box(-14.0f, 6.6f, -14.0f, 9.4f, 1.4f, 7.6f, 0.26f, 0.20f, 0.16f, 1.0f);
            draw_box(-14.0f, 2.0f, -10.5f, 2.8f, 3.8f, 0.2f, 0.92f, 0.78f, 0.34f, 1.0f);
        }
        if (near_cam(gs, 16.0f, -14.0f, 42.0f)) {
            /* Windmill */
            draw_box(16.0f, 4.8f, -14.0f, 2.4f, 9.6f, 2.4f, 0.44f, 0.34f, 0.22f, 1.0f);
            draw_box(16.0f, 9.2f, -12.6f, 6.6f * fabsf(cosf(t * 0.9f)) + 0.8f, 0.7f, 0.25f, 0.86f, 0.80f, 0.68f, 1.0f);
        }
        /* Hay bales & wooden fence segments */
        static const float hay[][2] = { {-8,8}, {-5,10}, {8,-6}, {12,-8}, {-18,12} };
        for (int i = 0; i < 5; i++) {
            if (near_cam(gs, hay[i][0], hay[i][1], 34.0f))
                draw_box(hay[i][0], 0.55f, hay[i][1], 1.7f, 1.1f, 1.1f, 0.82f, 0.66f, 0.24f, 1.0f);
        }
        for (int i = -2; i <= 2; i++) {
            float fx = (float)i * 9.0f;
            if (i != 0 && near_cam(gs, fx, 18.0f, 32.0f))
                draw_box(fx, 0.65f, 18.0f, 6.0f, 0.9f, 0.28f, 0.44f, 0.30f, 0.16f, 1.0f);
        }
    }

    /* 4. Floor Switch */
    Vec3 sw;
    world_get_switch_pos(&sw);
    if (near_cam(gs, sw.x, sw.z, 38.0f)) {
        draw_switch_pad(gs, sw.x, sw.y, sw.z);
    }

    /* 5. All 4 Active Travel Portals */
    for (int i = 0; i < 4; i++) {
        const PortalDef *p = &PORTALS[s_region][i];
        if (near_cam(gs, p->x, p->z, 46.0f)) {
            draw_portal_arch(p, t, i, (i == 0 && gs->door_unlocked) || i != 0);
        }
    }

    /* 6. Gentle drifting fireflies around camera */
    for (int i = 0; i < 16; i++) {
        float fx = gs->cam_target.x + sinf(t * 0.42f + (float)i * 1.9f) * 14.0f;
        float fy = 1.0f + fmodf(t * 0.55f + (float)i * 0.9f, 5.2f);
        float fz = gs->cam_target.z + cosf(t * 0.34f + (float)i * 2.3f) * 11.0f;
        draw_box(fx, fy, fz, 0.14f, 0.14f, 0.14f, 1.0f, 0.92f, 0.44f, 0.85f);
    }
}
