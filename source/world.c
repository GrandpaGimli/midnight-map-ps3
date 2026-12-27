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

static void draw_box(float cx, float cy, float cz, float wx, float wy, float wz,
                     float r, float g, float b, float a) {
    float x0 = cx - wx * 0.5f, x1 = cx + wx * 0.5f;
    float y0 = cy - wy * 0.5f, y1 = cy + wy * 0.5f;
    float z0 = cz - wz * 0.5f, z1 = cz + wz * 0.5f;

    draw_quad_col(x0, y1, z0, x1, y1, z0, x1, y1, z1, x0, y1, z1,
                  clampf(r * 1.18f, 0, 1), clampf(g * 1.18f, 0, 1), clampf(b * 1.18f, 0, 1), a);
    draw_quad_col(x0, y0, z1, x1, y0, z1, x1, y1, z1, x0, y1, z1, r, g, b, a);
    draw_quad_col(x1, y0, z0, x0, y0, z0, x0, y1, z0, x1, y1, z0, r * 0.72f, g * 0.72f, b * 0.72f, a);
    draw_quad_col(x0, y0, z0, x0, y0, z1, x0, y1, z1, x0, y1, z0, r * 0.85f, g * 0.85f, b * 0.85f, a);
    draw_quad_col(x1, y0, z1, x1, y0, z0, x1, y1, z0, x1, y1, z1, r * 0.80f, g * 0.80f, b * 0.80f, a);
    draw_quad_col(x0, y0, z1, x0, y0, z0, x1, y0, z0, x1, y0, z1, r * 0.55f, g * 0.55f, b * 0.55f, a);
}

static void draw_disc(float cx, float y, float cz, float rx, float rz, int segs,
                      float r, float g, float b, float a) {
    tiny3d_SetPolygon(TINY3D_TRIANGLES);
    for (int i = 0; i < segs; i++) {
        float a0 = (float)i / segs * 2.0f * M_PI;
        float a1 = (float)(i + 1) / segs * 2.0f * M_PI;
        v_pt(cx, y, cz, r, g, b, a);
        v_pt(cx + cosf(a0) * rx, y, cz + sinf(a0) * rz, r * 0.90f, g * 0.90f, b * 0.90f, a);
        v_pt(cx + cosf(a1) * rx, y, cz + sinf(a1) * rz, r * 0.90f, g * 0.90f, b * 0.90f, a);
    }
    tiny3d_End();
}

static void draw_cylinder(float cx, float y0, float cz, float radius_b, float radius_t,
                          float h, int segs, float r, float g, float b, float a) {
    float y1 = y0 + h;
    tiny3d_SetPolygon(TINY3D_QUADS);
    for (int i = 0; i < segs; i++) {
        float a0 = (float)i / segs * 2.0f * M_PI;
        float a1 = (float)(i + 1) / segs * 2.0f * M_PI;
        float shade = 0.78f + 0.22f * sinf(a0 + 0.7f);
        float c0 = cosf(a0), s0 = sinf(a0), c1 = cosf(a1), s1 = sinf(a1);
        v_pt(cx + c0 * radius_b, y0, cz + s0 * radius_b, r * shade * 0.85f, g * shade * 0.85f, b * shade * 0.85f, a);
        v_pt(cx + c1 * radius_b, y0, cz + s1 * radius_b, r * shade * 0.85f, g * shade * 0.85f, b * shade * 0.85f, a);
        v_pt(cx + c1 * radius_t, y1, cz + s1 * radius_t, clampf(r * shade * 1.1f, 0, 1), clampf(g * shade * 1.1f, 0, 1), clampf(b * shade * 1.1f, 0, 1), a);
        v_pt(cx + c0 * radius_t, y1, cz + s0 * radius_t, clampf(r * shade * 1.1f, 0, 1), clampf(g * shade * 1.1f, 0, 1), clampf(b * shade * 1.1f, 0, 1), a);
    }
    tiny3d_End();
    draw_disc(cx, y1, cz, radius_t, radius_t, segs, clampf(r * 1.15f, 0, 1), clampf(g * 1.15f, 0, 1), clampf(b * 1.15f, 0, 1), a);
}

static void draw_crystal_flower(float x, float y, float z, float scale, float t,
                                float pr, float pg, float pb) {
    float sway = sinf(t * 1.7f + x * 0.6f) * 0.12f;
    draw_cylinder(x, y, z, 0.14f * scale, 0.08f * scale, 2.0f * scale, 6, 0.18f, 0.48f, 0.24f, 1.0f);

    float hy = y + 2.05f * scale;
    int petals = 6;
    tiny3d_SetPolygon(TINY3D_TRIANGLES);
    for (int i = 0; i < petals; i++) {
        float ang = (float)i / petals * 2.0f * M_PI + t * 0.25f;
        float ca = cosf(ang), sa = sinf(ang);
        float px = -sa, pz = ca;
        float out = 1.05f * scale;
        float lift = 0.65f * scale;
        v_pt(x + sway * 0.4f, hy - 0.15f * scale, z, pr * 0.6f, pg * 0.6f, pb * 0.6f, 1.0f);
        v_pt(x + ca * out + px * 0.36f * scale + sway, hy + lift, z + sa * out + pz * 0.36f * scale, pr, pg, pb, 1.0f);
        v_pt(x + ca * out - px * 0.36f * scale + sway, hy + lift, z + sa * out - pz * 0.36f * scale,
             clampf(pr + 0.18f, 0, 1), clampf(pg + 0.14f, 0, 1), clampf(pb + 0.18f, 0, 1), 1.0f);
    }
    tiny3d_End();

    float pulse = 0.85f + 0.15f * sinf(t * 3.8f + z);
    draw_cylinder(x + sway * 0.6f, hy - 0.05f * scale, z, 0.28f * scale, 0.12f * scale, 0.45f * scale,
                  6, 1.0f * pulse, 0.88f * pulse, 0.32f * pulse, 1.0f);
}

static void draw_glow_halo(float x, float y, float z, float size,
                           float r, float g, float b, float alpha) {
    tiny3d_BlendFunc(
        1,
        TINY3D_BLEND_FUNC_SRC_RGB_SRC_ALPHA | TINY3D_BLEND_FUNC_SRC_ALPHA_SRC_ALPHA,
        TINY3D_BLEND_FUNC_DST_RGB_ONE | TINY3D_BLEND_FUNC_DST_ALPHA_ONE_MINUS_SRC_ALPHA,
        TINY3D_BLEND_RGB_FUNC_ADD | TINY3D_BLEND_ALPHA_FUNC_ADD
    );
    tiny3d_SetPolygon(TINY3D_TRIANGLES);
    int segs = 10;
    for (int i = 0; i < segs; i++) {
        float a0 = (float)i / segs * 2.0f * M_PI;
        float a1 = (float)(i + 1) / segs * 2.0f * M_PI;
        v_pt(x, y, z, r, g, b, alpha);
        v_pt(x + cosf(a0) * size, y + sinf(a0) * size * 0.9f, z, r * 0.25f, g * 0.25f, b * 0.25f, 0.0f);
        v_pt(x + cosf(a1) * size, y + sinf(a1) * size * 0.9f, z, r * 0.25f, g * 0.25f, b * 0.25f, 0.0f);
    }
    tiny3d_End();
    tiny3d_BlendFunc(
        1,
        TINY3D_BLEND_FUNC_SRC_RGB_SRC_ALPHA | TINY3D_BLEND_FUNC_SRC_ALPHA_SRC_ALPHA,
        TINY3D_BLEND_FUNC_DST_RGB_ONE_MINUS_SRC_ALPHA | TINY3D_BLEND_FUNC_DST_ALPHA_ONE_MINUS_SRC_ALPHA,
        TINY3D_BLEND_RGB_FUNC_ADD | TINY3D_BLEND_ALPHA_FUNC_ADD
    );
}

void world_get_switch_pos(Vec3 *out) {
    out->x = 5.4f; out->y = 0.08f; out->z = 1.6f;
}

void world_get_door_pos(Vec3 *out) {
    out->x = -7.2f; out->y = 3.2f; out->z = -5.6f;
}

static int inside_pond(float x, float z) {
    float dx = (x + 0.3f) / 6.2f;
    float dz = (z - 7.1f) / 3.4f;
    return (dx * dx + dz * dz) < 1.0f;
}

static int on_stepping_island(float x, float z) {
    float dx = (x + 1.8f) / 1.95f;
    float dz = (z - 6.7f) / 1.65f;
    return (dx * dx + dz * dz) < 1.0f;
}

float world_ground_height(float x, float z, int *on_water, int *on_stairs) {
    if (on_water)  *on_water = 0;
    if (on_stairs) *on_stairs = 0;

    if (x >= -10.5f && x <= -3.2f && z >= -7.8f && z <= -1.2f) return 3.2f;
    if (x >= 4.2f && x <= 10.6f && z >= -7.8f && z <= -2.8f) return 2.6f;

    if (z >= -5.6f && z <= -0.2f && x >= -3.8f && x <= 1.8f) {
        float t = clampf(((-z) - 0.5f) / 4.4f, 0.0f, 1.0f);
        float center_x = 1.2f - t * 4.5f - sinf(t * M_PI) * 0.65f;
        if (fabsf(x - center_x) < 1.35f) {
            if (on_stairs) *on_stairs = 1;
            return t * 3.2f;
        }
    }

    if (on_stepping_island(x, z)) return 0.05f;
    if (x >= 2.2f && x <= 5.0f && z >= 5.1f && z <= 7.4f) return -0.05f;
    if (inside_pond(x, z)) {
        if (on_water) *on_water = 1;
        return -0.95f;
    }

    return clampf((-z - 1.5f) * 0.04f, 0.0f, 0.35f);
}

int world_is_walkable(float x, float z, float y) {
    (void)y;
    if (x < -10.0f || x > 10.0f || z < -7.2f || z > 9.4f) return 0;
    return 1;
}

void world_resolve_bounds(Vec3 *pos, int *fell_in_pond) {
    if (fell_in_pond) *fell_in_pond = 0;
    pos->x = clampf(pos->x, -9.8f, 9.8f);
    pos->z = clampf(pos->z, -6.9f, 9.1f);
    if (inside_pond(pos->x, pos->z) && !on_stepping_island(pos->x, pos->z) && pos->y < -0.55f) {
        if (fell_in_pond) *fell_in_pond = 1;
    }
}

void world_draw(const GameState *gs) {
    float t = gs->time;

    tiny3d_SetPolygon(TINY3D_QUADS);
    v_pt(-32.0f, -6.0f, -20.0f, 0.07f, 0.23f, 0.30f, 1.0f);
    v_pt( 32.0f, -6.0f, -20.0f, 0.07f, 0.23f, 0.30f, 1.0f);
    v_pt( 32.0f, 22.0f, -20.0f, 0.03f, 0.11f, 0.19f, 1.0f);
    v_pt(-32.0f, 22.0f, -20.0f, 0.03f, 0.11f, 0.19f, 1.0f);
    tiny3d_End();

    draw_box(-11.5f, 4.8f, -15.5f, 4.2f, 11.5f, 1.2f, 0.08f, 0.19f, 0.22f, 1.0f);
    draw_box(  9.2f, 5.2f, -16.0f, 4.8f, 12.2f, 1.2f, 0.08f, 0.18f, 0.21f, 1.0f);
    draw_box( -2.2f, 6.2f, -17.5f, 2.2f, 13.0f, 1.0f, 0.07f, 0.16f, 0.20f, 1.0f);
    draw_box(  4.5f, 5.5f, -17.0f, 2.0f, 11.8f, 1.0f, 0.07f, 0.16f, 0.20f, 1.0f);

    tiny3d_SetPolygon(TINY3D_QUADS);
    v_pt(-2.0f, 0.5f, -16.2f, 0.09f, 0.19f, 0.21f, 1.0f);
    v_pt( 1.9f, 0.5f, -16.2f, 0.09f, 0.19f, 0.21f, 1.0f);
    v_pt( 2.8f, 11.2f, -16.2f, 0.07f, 0.15f, 0.18f, 1.0f);
    v_pt(-1.1f, 11.6f, -16.2f, 0.07f, 0.15f, 0.18f, 1.0f);
    tiny3d_End();

    float win_glow = 0.85f + 0.15f * sinf(t * 2.1f);
    draw_quad_col(-0.1f, 7.6f, -16.0f, 0.55f, 7.6f, -16.0f, 0.55f, 8.6f, -16.0f, -0.1f, 8.6f, -16.0f,
                  1.0f * win_glow, 0.68f * win_glow, 0.24f, 1.0f);
    draw_quad_col( 0.9f, 7.2f, -16.0f, 1.45f, 7.2f, -16.0f, 1.45f, 8.0f, -16.0f,  0.9f, 8.0f, -16.0f,
                  1.0f * win_glow, 0.58f * win_glow, 0.20f, 1.0f);
    draw_quad_col( 0.3f, 5.2f, -16.0f, 0.95f, 5.2f, -16.0f, 0.95f, 6.2f, -16.0f,  0.3f, 6.2f, -16.0f,
                  0.95f * win_glow, 0.62f * win_glow, 0.22f, 1.0f);

    draw_box(0.0f, -0.9f, 0.0f, 22.0f, 1.8f, 18.0f, 0.26f, 0.39f, 0.19f, 1.0f);
    draw_quad_col(-10.8f, 0.02f, -7.8f, 10.8f, 0.02f, -7.8f,
                  10.8f, 0.02f,  4.8f, -10.8f, 0.02f,  4.8f,
                  0.31f, 0.49f, 0.22f, 1.0f);
    draw_disc(0.6f, 0.04f, 0.8f, 4.8f, 3.0f, 16, 0.42f, 0.58f, 0.25f, 1.0f);

    float wave = 0.04f * sinf(t * 2.2f);
    draw_disc(-0.3f, -0.58f + wave, 7.1f, 6.3f, 3.5f, 20, 0.06f, 0.28f, 0.46f, 0.92f);
    draw_disc(-0.3f, -0.56f + wave, 7.1f, 4.6f, 2.5f, 16, 0.11f, 0.43f, 0.64f, 0.55f);
    draw_cylinder(-1.8f, -1.1f, 6.7f, 2.05f, 1.85f, 1.15f, 12, 0.29f, 0.44f, 0.24f, 1.0f);
    draw_cylinder(-1.8f, -0.02f, 6.7f, 1.45f, 1.40f, 0.08f, 10, 0.40f, 0.55f, 0.29f, 1.0f);
    draw_cylinder(3.6f, -1.0f, 6.3f, 1.4f, 1.35f, 0.95f, 10, 0.24f, 0.31f, 0.34f, 1.0f);
    draw_cylinder(3.6f, -0.05f, 6.3f, 0.48f, 0.32f, 1.25f, 8, 0.72f, 0.80f, 0.86f, 1.0f);
    draw_cylinder(3.6f,  1.20f, 6.3f, 0.40f, 0.14f, 0.48f, 8, 0.88f, 0.96f, 1.0f, 1.0f);
    draw_box(-5.2f, -0.15f, 4.6f, 3.2f, 0.7f, 1.2f, 0.22f, 0.29f, 0.27f, 1.0f);
    draw_box( 5.8f, -0.15f, 4.8f, 2.8f, 0.7f, 1.2f, 0.22f, 0.29f, 0.27f, 1.0f);

    draw_box(-6.9f, 1.55f, -4.6f, 7.6f, 3.2f, 6.6f, 0.20f, 0.24f, 0.21f, 1.0f);
    draw_box(-6.9f, 3.12f, -4.6f, 7.9f, 0.32f, 6.9f, 0.36f, 0.56f, 0.23f, 1.0f);
    draw_box(-5.0f, 1.0f, -1.65f, 2.8f, 1.8f, 0.4f, 0.04f, 0.07f, 0.08f, 1.0f);

    Vec3 dp;
    world_get_door_pos(&dp);
    draw_box(dp.x, dp.y + 1.15f, dp.z - 0.6f, 2.2f, 2.3f, 0.55f, 0.26f, 0.30f, 0.32f, 1.0f);
    if (gs->door_unlocked) {
        draw_quad_col(dp.x - 0.75f, dp.y + 0.1f, dp.z - 0.28f, dp.x + 0.75f, dp.y + 0.1f, dp.z - 0.28f,
                      dp.x + 0.75f, dp.y + 1.95f, dp.z - 0.28f, dp.x - 0.75f, dp.y + 1.95f, dp.z - 0.28f,
                      0.45f, 0.96f, 0.85f, 1.0f);
    } else {
        draw_quad_col(dp.x - 0.75f, dp.y + 0.1f, dp.z - 0.28f, dp.x + 0.75f, dp.y + 0.1f, dp.z - 0.28f,
                      dp.x + 0.75f, dp.y + 1.95f, dp.z - 0.28f, dp.x - 0.75f, dp.y + 1.95f, dp.z - 0.28f,
                      0.14f, 0.32f, 0.26f, 1.0f);
    }

    int steps = 11;
    for (int i = 0; i < steps; i++) {
        float st = (float)i / (steps - 1);
        float sz = -0.7f - st * 4.2f;
        float sx = 1.2f - st * 4.5f - sinf(st * M_PI) * 0.65f;
        float sy = st * 3.1f + 0.15f;
        draw_box(sx, sy - 0.16f, sz, 2.35f, 0.36f, 0.75f,
                 0.27f + st * 0.06f, 0.30f + st * 0.05f, 0.28f + st * 0.04f, 1.0f);
    }

    draw_box(7.3f, 1.25f, -5.2f, 6.4f, 2.6f, 5.2f, 0.22f, 0.28f, 0.30f, 1.0f);
    draw_box(7.3f, 2.58f, -5.2f, 6.6f, 0.26f, 5.4f, 0.32f, 0.48f, 0.25f, 1.0f);
    draw_cylinder(5.5f, 0.0f, -2.5f, 2.0f, 2.0f, 0.5f, 12, 0.24f, 0.42f, 0.52f, 1.0f);
    draw_quad_col(3.9f, 0.0f, -2.35f, 7.1f, 0.0f, -2.35f, 7.1f, 2.4f, -2.35f, 3.9f, 2.4f, -2.35f,
                  0.04f, 0.09f, 0.14f, 1.0f);
    draw_box(3.8f, 1.2f, -2.1f, 0.45f, 2.6f, 0.9f, 0.28f, 0.38f, 0.44f, 1.0f);
    draw_box(7.2f, 1.2f, -2.1f, 0.45f, 2.6f, 0.9f, 0.28f, 0.38f, 0.44f, 1.0f);
    draw_box(5.5f, 2.5f, -2.1f, 3.8f, 0.5f, 0.9f, 0.28f, 0.38f, 0.44f, 1.0f);

    Vec3 sw;
    world_get_switch_pos(&sw);
    float sy_off = gs->switch_pressed ? -0.10f : 0.0f;
    draw_cylinder(sw.x, 0.0f, sw.z, 0.95f, 0.88f, 0.16f, 10, 0.22f, 0.25f, 0.27f, 1.0f);
    if (gs->switch_pressed) {
        draw_cylinder(sw.x, 0.12f + sy_off, sw.z, 0.68f, 0.68f, 0.14f, 10, 0.24f, 0.95f, 0.66f, 1.0f);
    } else {
        draw_cylinder(sw.x, 0.12f, sw.z, 0.68f, 0.68f, 0.16f, 10, 0.98f, 0.68f, 0.18f, 1.0f);
    }

    draw_crystal_flower(-8.5f, 3.25f, -4.4f, 1.15f, t, 0.64f, 0.28f, 0.96f);
    draw_crystal_flower(-4.6f, 3.25f, -6.2f, 0.95f, t + 1.2f, 0.56f, 0.36f, 0.98f);
    draw_crystal_flower( 6.6f, 2.68f, -5.2f, 1.10f, t + 2.4f, 0.66f, 0.24f, 0.95f);
    draw_crystal_flower( 8.8f, 2.68f, -4.1f, 0.82f, t + 0.7f, 0.98f, 0.76f, 0.25f);
    draw_crystal_flower(-4.1f, 0.05f, -1.0f, 0.78f, t + 3.1f, 0.42f, 0.44f, 0.98f);

    draw_glow_halo(-8.5f, 5.5f, -4.3f, 2.3f, 0.65f, 0.30f, 1.0f, 0.42f);
    draw_glow_halo( 6.6f, 4.9f, -5.0f, 2.1f, 0.68f, 0.26f, 1.0f, 0.38f);
    draw_glow_halo( 8.8f, 4.3f, -4.0f, 1.5f, 1.0f, 0.82f, 0.30f, 0.36f);
    draw_glow_halo( 3.6f, 1.45f, 6.3f, 1.35f, 0.58f, 0.88f, 1.0f, 0.48f);
    draw_glow_halo(dp.x, dp.y + 1.2f, dp.z, gs->door_unlocked ? 2.5f : 1.1f,
                   gs->door_unlocked ? 0.35f : 0.25f, 0.98f, 0.85f,
                   gs->door_unlocked ? 0.55f : 0.25f);
    if (gs->switch_pressed) {
        draw_glow_halo(sw.x, 0.45f, sw.z, 1.3f, 0.25f, 1.0f, 0.68f, 0.42f);
    } else {
        draw_glow_halo(sw.x, 0.45f, sw.z, 1.0f, 1.0f, 0.72f, 0.20f, 0.30f);
    }
}
