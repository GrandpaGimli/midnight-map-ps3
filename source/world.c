#include "game.h"
#include <math.h>
#include <tiny3d.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

static float clampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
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

    /* Top */
    draw_quad_col(x0, y1, z0, x1, y1, z0, x1, y1, z1, x0, y1, z1,
                  clampf(r * 1.24f, 0, 1), clampf(g * 1.24f, 0, 1), clampf(b * 1.24f, 0, 1), a);
    /* Front */
    draw_quad_grad(x0, y0, z1, r*0.80f, g*0.80f, b*0.85f,
                   x1, y0, z1, r*0.80f, g*0.80f, b*0.85f,
                   x1, y1, z1, r*1.08f, g*1.08f, b*1.08f,
                   x0, y1, z1, r*1.08f, g*1.08f, b*1.08f, a);
    /* Back */
    draw_quad_col(x1, y0, z0, x0, y0, z0, x0, y1, z0, x1, y1, z0,
                  r * 0.65f, g * 0.68f, b * 0.74f, a);
    /* Left */
    draw_quad_col(x0, y0, z0, x0, y0, z1, x0, y1, z1, x0, y1, z0,
                  r * 0.78f, g * 0.80f, b * 0.86f, a);
    /* Right */
    draw_quad_col(x1, y0, z1, x1, y0, z0, x1, y1, z0, x1, y1, z1,
                  r * 0.90f, g * 0.88f, b * 0.82f, a);
    /* Bottom */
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
    float h = 1.6f * scale;
    /* Stem */
    draw_box(x + sway * 0.3f, h * 0.5f, z, 0.22f * scale, h, 0.22f * scale, 0.14f, 0.44f, 0.24f, 1.0f);
    /* Glowing core */
    draw_box(x + sway, h + 0.35f * scale, z, 0.75f * scale, 0.75f * scale, 0.75f * scale, r, g, b, 1.0f);
    draw_box(x + sway, h + 0.70f * scale, z, 0.45f * scale, 0.45f * scale, 0.45f * scale,
             clampf(r + 0.25f, 0, 1), clampf(g + 0.25f, 0, 1), clampf(b + 0.25f, 0, 1), 1.0f);
    /* Soft ground glow pool */
    draw_disc(x, 0.04f, z, 1.8f * scale, 12, r, g, b, 0.24f + 0.06f * sinf(t * 3.0f + x));
}

void world_draw(const GameState *gs) {
    float t = gs->time;

    /* 1. Painted Midnight-Teal Sky Backdrop */
    draw_quad_grad(-38, -2, -26, 0.06f, 0.22f, 0.26f,
                    38, -2, -26, 0.06f, 0.22f, 0.26f,
                    38, 28, -26, 0.02f, 0.08f, 0.13f,
                   -38, 28, -26, 0.02f, 0.08f, 0.13f, 1.0f);

    /* Distant forest silhouettes */
    for (int i = -6; i <= 6; i++) {
        float tx = i * 4.4f;
        float th = 9.0f + (float)((i * 7) & 3) * 1.8f;
        draw_box(tx, th * 0.5f - 1.0f, -20.0f - (i & 1) * 2.0f, 1.2f, th, 0.8f,
                 0.04f, 0.14f, 0.16f, 1.0f);
        draw_box(tx, th - 0.5f, -20.0f - (i & 1) * 2.0f, 3.8f, 4.2f, 1.2f,
                 0.05f, 0.18f, 0.19f, 1.0f);
    }

    /* Distant Crooked Tower with 3 pulsing amber windows */
    draw_box(-8.5f, 7.0f, -18.5f, 4.2f, 14.0f, 4.2f, 0.10f, 0.16f, 0.20f, 1.0f);
    draw_box(-8.5f, 14.5f, -18.5f, 5.2f, 1.8f, 5.2f, 0.08f, 0.12f, 0.16f, 1.0f);
    float pulse = 0.80f + 0.20f * sinf(t * 2.8f);
    draw_box(-8.5f, 10.5f, -16.3f, 1.0f, 1.4f, 0.2f, 1.0f * pulse, 0.72f * pulse, 0.20f, 1.0f);
    draw_box(-9.4f,  7.4f, -16.3f, 0.8f, 1.1f, 0.2f, 1.0f * pulse, 0.68f * pulse, 0.18f, 1.0f);
    draw_box(-7.6f,  7.4f, -16.3f, 0.8f, 1.1f, 0.2f, 1.0f * pulse, 0.68f * pulse, 0.18f, 1.0f);

    /* 2. Mossy Arena Ground (layered rich patches) */
    draw_box(0.0f, -0.6f, 0.0f, 26.0f, 1.2f, 18.0f, 0.15f, 0.34f, 0.17f, 1.0f);
    draw_disc(0.0f, 0.01f, -0.5f, 10.5f, 18, 0.19f, 0.42f, 0.20f, 1.0f);
    draw_disc(-4.2f, 0.02f, -2.5f, 4.0f, 12, 0.23f, 0.48f, 0.22f, 1.0f);
    draw_disc(4.8f, 0.02f, -1.8f, 3.6f, 12, 0.22f, 0.46f, 0.21f, 1.0f);

    /* 3. Shimmering Foreground Pond & Stepping-Stone Island */
    float wy = 0.04f + 0.03f * sinf(t * 2.2f);
    draw_disc(0.0f, wy, 4.6f, 4.6f, 18, 0.08f, 0.44f, 0.58f, 0.92f);
    draw_disc(0.0f, wy + 0.02f, 4.6f, 3.4f, 16, 0.14f, 0.62f, 0.76f, 0.65f);
    draw_disc(0.0f, 0.16f, 4.6f, 1.5f, 12, 0.36f, 0.39f, 0.40f, 1.0f);
    draw_box(0.0f, 0.70f, 4.6f, 0.9f, 1.0f, 0.9f, 0.42f, 0.46f, 0.48f, 1.0f);
    draw_box(0.0f, 1.38f + 0.1f * sinf(t * 3.5f), 4.6f, 0.45f, 0.45f, 0.45f, 0.30f, 0.95f, 0.85f, 1.0f);

    /* 4. 11-Step Curved Stone Staircase & Ancient Doorway */
    for (int i = 0; i < 11; i++) {
        float ang = (float)i * 0.14f;
        float sx = -3.8f + (float)i * 0.52f;
        float sy = 0.25f + (float)i * 0.34f;
        float sz = -4.0f - sinf(ang) * 2.4f;
        draw_box(sx, sy, sz, 2.2f, 0.36f, 1.3f, 0.34f, 0.37f, 0.39f, 1.0f);
    }
    /* Upper Ledge & Glowing Doorway */
    draw_box(2.0f, 3.7f, -7.2f, 6.4f, 0.6f, 4.2f, 0.20f, 0.38f, 0.22f, 1.0f);
    draw_box(0.2f, 5.8f, -8.2f, 0.9f, 3.8f, 0.9f, 0.30f, 0.33f, 0.36f, 1.0f);
    draw_box(3.8f, 5.8f, -8.2f, 0.9f, 3.8f, 0.9f, 0.30f, 0.33f, 0.36f, 1.0f);
    draw_box(2.0f, 7.6f, -8.2f, 4.8f, 0.9f, 1.1f, 0.28f, 0.31f, 0.34f, 1.0f);
    draw_box(2.0f, 5.7f, -8.2f, 2.7f, 3.2f, 0.2f, 0.18f, 0.88f, 0.72f, 0.82f + 0.15f * sinf(t * 3.0f));

    /* 5. Right-Side Tunnel Arch */
    draw_box(9.2f, 1.8f, 0.0f, 2.8f, 3.6f, 4.2f, 0.28f, 0.31f, 0.32f, 1.0f);
    draw_box(9.0f, 1.1f, 0.0f, 2.9f, 2.0f, 2.2f, 0.04f, 0.06f, 0.08f, 1.0f);

    /* 6. Five Swaying Crystal Flowers (Purple & Gold Glow) */
    draw_crystal_flower(-7.8f, -3.5f, 1.25f, t, 0.82f, 0.30f, 1.00f);
    draw_crystal_flower(-5.5f,  2.8f, 0.95f, t, 1.00f, 0.78f, 0.24f);
    draw_crystal_flower( 6.8f, -3.8f, 1.20f, t, 0.78f, 0.28f, 1.00f);
    draw_crystal_flower( 6.2f,  3.2f, 1.00f, t, 1.00f, 0.76f, 0.22f);
    draw_crystal_flower(-1.2f, -5.8f, 1.10f, t, 0.30f, 0.95f, 0.76f);

    /* 7. Rising Fireflies */
    for (int i = 0; i < 14; i++) {
        float fx = sinf(t * 0.45f + i * 1.9f) * 9.5f;
        float fy = 1.2f + fmodf(t * 0.6f + i * 0.9f, 5.5f);
        float fz = cosf(t * 0.35f + i * 2.3f) * 6.5f;
        draw_box(fx, fy, fz, 0.16f, 0.16f, 0.16f, 1.0f, 0.92f, 0.42f, 0.9f);
    }
}

/* Helpers used by main.c */
void draw_box_c(float cx, float cy, float cz, float wx, float wy, float wz,
                float r, float g, float b, float a) {
    draw_box(cx, cy, cz, wx, wy, wz, r, g, b, a);
}

void draw_player(const Player *p, float t) {
    if (!p->active) return;
    float bob = sinf(t * 6.0f + p->id) * 0.06f;
    float x = p->pos.x, y = p->pos.y, z = p->pos.z;

    /* Grounded oval shadow & glowing player ring */
    draw_disc(x, 0.05f, z, 0.85f, 12, 0.0f, 0.0f, 0.0f, 0.40f);
    if (p->id == 0) {
        draw_ring(x, 0.06f, z, 0.72f, 1.05f, 16, 0.20f, 0.88f, 1.00f, 0.90f);
        /* Walker: blue jacket + brown hat */
        draw_box(x, y + 0.65f + bob, z, 0.72f, 0.90f, 0.56f, 0.18f, 0.50f, 0.94f, 1.0f);
        draw_box(x, y + 1.38f + bob, z, 0.56f, 0.54f, 0.56f, 0.96f, 0.80f, 0.66f, 1.0f);
        draw_box(x, y + 1.72f + bob, z, 0.82f, 0.16f, 0.82f, 0.44f, 0.26f, 0.12f, 1.0f);
        draw_box(x, y + 1.92f + bob, z, 0.48f, 0.30f, 0.48f, 0.44f, 0.26f, 0.12f, 1.0f);
    } else if (p->id == 1) {
        draw_ring(x, 0.06f, z, 0.72f, 1.05f, 16, 1.00f, 0.82f, 0.22f, 0.90f);
        /* Robert: green tunic + glowing lantern */
        draw_box(x, y + 0.65f + bob, z, 0.72f, 0.90f, 0.56f, 0.20f, 0.70f, 0.32f, 1.0f);
        draw_box(x, y + 1.38f + bob, z, 0.56f, 0.54f, 0.56f, 0.96f, 0.80f, 0.66f, 1.0f);
        draw_box(x + 0.58f, y + 0.95f + bob, z + 0.25f, 0.34f, 0.44f, 0.34f, 1.00f, 0.88f, 0.32f, 1.0f);
        draw_disc(x + 0.58f, 0.07f, z + 0.25f, 1.6f, 12, 1.0f, 0.80f, 0.25f, 0.25f);
    } else if (p->id == 2) {
        draw_ring(x, 0.06f, z, 0.65f, 0.95f, 16, 1.00f, 0.40f, 0.72f, 0.90f);
        /* Buttercup: black dog */
        draw_box(x, y + 0.42f + bob, z, 0.58f, 0.48f, 0.95f, 0.10f, 0.10f, 0.12f, 1.0f);
        draw_box(x, y + 0.76f + bob, z + 0.48f, 0.44f, 0.40f, 0.44f, 0.12f, 0.12f, 0.14f, 1.0f);
    } else {
        draw_ring(x, 0.06f, z, 0.82f, 1.18f, 16, 0.24f, 0.95f, 0.48f, 0.90f);
        /* Bramble: Moss Guardian */
        draw_box(x, y + 0.95f + bob, z, 1.15f, 1.35f, 0.85f, 0.24f, 0.48f, 0.22f, 1.0f);
        draw_box(x, y + 1.85f + bob, z, 0.75f, 0.65f, 0.65f, 0.30f, 0.58f, 0.26f, 1.0f);
        draw_box(x - 0.18f, y + 1.90f + bob, z + 0.34f, 0.14f, 0.12f, 0.06f, 0.32f, 1.0f, 0.65f, 1.0f);
        draw_box(x + 0.18f, y + 1.90f + bob, z + 0.34f, 0.14f, 0.12f, 0.06f, 0.32f, 1.0f, 0.65f, 1.0f);
    }
}

void draw_critter(const Critter *c) {
    if (!c->active) return;
    draw_disc(c->pos.x, 0.05f, c->pos.z, 0.55f, 10, 0.0f, 0.0f, 0.0f, 0.42f);
    draw_box(c->pos.x, c->pos.y + 0.45f, c->pos.z, 0.72f, 0.68f, 0.72f, 0.94f, 0.26f, 0.22f, 1.0f);
    draw_box(c->pos.x - 0.16f, c->pos.y + 0.56f, c->pos.z + 0.37f, 0.14f, 0.14f, 0.06f, 1.0f, 0.96f, 0.40f, 1.0f);
    draw_box(c->pos.x + 0.16f, c->pos.y + 0.56f, c->pos.z + 0.37f, 0.14f, 0.14f, 0.06f, 1.0f, 0.96f, 0.40f, 1.0f);
}


float world_ground_height(float x, float z, int *on_water, int *on_stairs) {
    if (on_water) *on_water = 0;
    if (on_stairs) *on_stairs = 0;

    /* Upper mossy ledge by the glowing doorway */
    if (x >= -1.2f && x <= 5.2f && z >= -9.3f && z <= -5.1f) {
        return 4.0f;
    }
    /* 11-step curved stone staircase ramp */
    if (x >= -4.9f && x <= 1.5f && z >= -6.6f && z <= -1.6f) {
        if (on_stairs) *on_stairs = 1;
        float t = clampf((x + 4.9f) / 6.4f, 0.0f, 1.0f);
        return 0.25f + t * 3.45f;
    }
    /* Center stepping-stone island in the foreground pond */
    float dx = x, dz = z - 4.6f;
    float d2 = dx * dx + dz * dz;
    if (d2 <= 1.5f * 1.5f) {
        return 0.20f;
    }
    if (d2 <= 4.6f * 4.6f) {
        if (on_water) *on_water = 1;
        return -0.25f;
    }
    return 0.0f;
}

void world_resolve_bounds(Vec3 *pos, int *fell_in_pond) {
    float max_x = 11.5f - 0.5f;
    float min_z = -8.2f + 0.5f;
    float max_z =  8.2f - 0.5f;
    if (pos->x < -max_x) pos->x = -max_x;
    if (pos->x >  max_x) pos->x =  max_x;
    if (pos->z <  min_z) pos->z =  min_z;
    if (pos->z >  max_z) pos->z =  max_z;

    if (fell_in_pond) {
        float dx = pos->x, dz = pos->z - 4.6f;
        float d2 = dx * dx + dz * dz;
        *fell_in_pond = (d2 > 1.5f * 1.5f && d2 <= 4.6f * 4.6f && pos->y <= 0.02f) ? 1 : 0;
    }
}

void world_get_switch_pos(Vec3 *out) {
    if (out) *out = (Vec3){ -5.5f, 0.0f, 2.8f };
}

void world_get_door_pos(Vec3 *out) {
    if (out) *out = (Vec3){ 2.0f, 4.0f, -7.6f };
}
