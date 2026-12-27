#include "game.h"
#include "font8x8.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <tiny3d.h>
#include <matrix.h>
#include <io/pad.h>
#include <sysutil/sysutil.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

static volatile int g_running = 1;
static GameState g_game;

static void sys_event_cb(u64 status, u64 param, void *userdata) {
    (void)param;
    (void)userdata;
    if (status == SYSUTIL_EXIT_GAME) g_running = 0;
}

static MATRIX mat_mul_rm(const MATRIX *a, const MATRIX *b) {
    MATRIX r;
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            r.data[i][j] = a->data[i][0]*b->data[0][j] + a->data[i][1]*b->data[1][j]
                         + a->data[i][2]*b->data[2][j] + a->data[i][3]*b->data[3][j];
    return r;
}

static MATRIX mat_persp_rm(float fov_deg, float aspect, float zn, float zf) {
    float f = 1.0f / tanf(fov_deg * 0.00872664626f);
    MATRIX p;
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            p.data[i][j] = 0.0f;
    p.data[0][0] = f / aspect;
    p.data[1][1] = -f;
    p.data[2][2] = zf / (zf - zn);
    p.data[2][3] = -(zn * zf) / (zf - zn);
    p.data[3][2] = 1.0f;
    return p;
}

static MATRIX mat_look_at(Vec3 eye, Vec3 center, Vec3 up) {
    float fx = center.x - eye.x, fy = center.y - eye.y, fz = center.z - eye.z;
    float fl = sqrtf(fx*fx + fy*fy + fz*fz) + 1e-6f;
    fx /= fl; fy /= fl; fz /= fl;
    float sx = fy*up.z - fz*up.y, sy = fz*up.x - fx*up.z, sz = fx*up.y - fy*up.x;
    float sl = sqrtf(sx*sx + sy*sy + sz*sz) + 1e-6f;
    sx /= sl; sy /= sl; sz /= sl;
    float ux = sy*fz - sz*fy, uy = sz*fx - sx*fz, uz = sx*fy - sy*fx;
    MATRIX m;
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            m.data[i][j] = 0.0f;
    m.data[0][0] = sx; m.data[0][1] = sy; m.data[0][2] = sz; m.data[0][3] = -(sx*eye.x + sy*eye.y + sz*eye.z);
    m.data[1][0] = ux; m.data[1][1] = uy; m.data[1][2] = uz; m.data[1][3] = -(ux*eye.x + uy*eye.y + uz*eye.z);
    m.data[2][0] = fx; m.data[2][1] = fy; m.data[2][2] = fz; m.data[2][3] = -(fx*eye.x + fy*eye.y + fz*eye.z);
    m.data[3][3] = 1.0f;
    return m;
}

static void vp(float x, float y, float z, float r, float g, float b, float a) {
    tiny3d_VertexPos(x, y, z);
    tiny3d_VertexFcolor(r, g, b, a);
}

static void draw_rect2d(float x, float y, float w, float h, float r, float g, float b, float a) {
    tiny3d_SetPolygon(TINY3D_QUADS);
    vp(x,     y,     0.0f, r, g, b, a);
    vp(x + w, y,     0.0f, r, g, b, a);
    vp(x + w, y + h, 0.0f, r, g, b, a);
    vp(x,     y + h, 0.0f, r, g, b, a);
    tiny3d_End();
}

static void draw_text2d(float x, float y, float scale, float r, float g, float b, float a, const char *str) {
    float cx = x;
    tiny3d_SetPolygon(TINY3D_QUADS);
    for (int i = 0; str[i]; i++) {
        if (str[i] == '\n') { y += 9.0f * scale; cx = x; continue; }
        const u8 *rows = font_glyph_5x7(str[i]);
        for (int row = 0; row < 7; row++) {
            u8 mask = rows[row];
            for (int col = 0; col < 5; col++) {
                if (mask & (1 << (4 - col))) {
                    float px = cx + col * scale;
                    float py = y + row * scale;
                    vp(px,         py,         0.0f, r, g, b, a);
                    vp(px + scale, py,         0.0f, r, g, b, a);
                    vp(px + scale, py + scale, 0.0f, r, g, b, a);
                    vp(px,         py + scale, 0.0f, r, g, b, a);
                }
            }
        }
        cx += 6.0f * scale;
    }
    tiny3d_End();
}

static void draw_text_wrapped(float x, float y, float scale, int max_chars,
                              float r, float g, float b, float a, const char *text) {
    char line[80];
    int pos = 0, len = (int)strlen(text);
    while (pos < len) {
        int take = max_chars;
        if (pos + take >= len) {
            take = len - pos;
        } else {
            while (take > 1 && text[pos + take] != ' ') take--;
        }
        if (take > (int)sizeof(line) - 1) take = (int)sizeof(line) - 1;
        memcpy(line, text + pos, take);
        line[take] = '\0';
        draw_text2d(x, y, scale, r, g, b, a, line);
        y += 10.5f * scale;
        pos += take;
        while (pos < len && text[pos] == ' ') pos++;
    }
}

static int project_to_2d(Vec3 w, const MATRIX *mvp, float *sx, float *sy) {
    float cx = mvp->data[0][0]*w.x + mvp->data[0][1]*w.y + mvp->data[0][2]*w.z + mvp->data[0][3];
    float cy = mvp->data[1][0]*w.x + mvp->data[1][1]*w.y + mvp->data[1][2]*w.z + mvp->data[1][3];
    float cw = mvp->data[3][0]*w.x + mvp->data[3][1]*w.y + mvp->data[3][2]*w.z + mvp->data[3][3];
    if (cw <= 0.1f) return 0;
    *sx = ((cx / cw) * 0.5f + 0.5f) * 848.0f;
    *sy = ((cy / cw) * 0.5f + 0.5f) * 512.0f;
    return 1;
}

static void draw_box_c(float cx, float cy, float cz, float wx, float wy, float wz,
                       float r, float g, float b, float a) {
    float x0 = cx - wx * 0.5f, x1 = cx + wx * 0.5f;
    float y0 = cy - wy * 0.5f, y1 = cy + wy * 0.5f;
    float z0 = cz - wz * 0.5f, z1 = cz + wz * 0.5f;
    tiny3d_SetPolygon(TINY3D_QUADS);
    vp(x0,y1,z0, r*1.12f,g*1.12f,b*1.12f,a); vp(x1,y1,z0, r*1.12f,g*1.12f,b*1.12f,a);
    vp(x1,y1,z1, r*1.12f,g*1.12f,b*1.12f,a); vp(x0,y1,z1, r*1.12f,g*1.12f,b*1.12f,a);
    vp(x0,y0,z1, r,g,b,a); vp(x1,y0,z1, r,g,b,a); vp(x1,y1,z1, r,g,b,a); vp(x0,y1,z1, r,g,b,a);
    vp(x1,y0,z0, r*0.75f,g*0.75f,b*0.75f,a); vp(x0,y0,z0, r*0.75f,g*0.75f,b*0.75f,a);
    vp(x0,y1,z0, r*0.75f,g*0.75f,b*0.75f,a); vp(x1,y1,z0, r*0.75f,g*0.75f,b*0.75f,a);
    vp(x0,y0,z0, r*0.85f,g*0.85f,b*0.85f,a); vp(x0,y0,z1, r*0.85f,g*0.85f,b*0.85f,a);
    vp(x0,y1,z1, r*0.85f,g*0.85f,b*0.85f,a); vp(x0,y1,z0, r*0.85f,g*0.85f,b*0.85f,a);
    vp(x1,y0,z1, r*0.80f,g*0.80f,b*0.80f,a); vp(x1,y0,z0, r*0.80f,g*0.80f,b*0.80f,a);
    vp(x1,y1,z0, r*0.80f,g*0.80f,b*0.80f,a); vp(x1,y1,z1, r*0.80f,g*0.80f,b*0.80f,a);
    tiny3d_End();
}

static void draw_ring_3d(float x, float y, float z, float r_in, float r_out,
                         float r, float g, float b, float a) {
    int segs = 16;
    tiny3d_SetPolygon(TINY3D_QUADS);
    for (int i = 0; i < segs; i++) {
        float a0 = (float)i / segs * 2.0f * M_PI;
        float a1 = (float)(i + 1) / segs * 2.0f * M_PI;
        vp(x + cosf(a0) * r_in,  y, z + sinf(a0) * r_in,  r, g, b, a);
        vp(x + cosf(a0) * r_out, y, z + sinf(a0) * r_out, r, g, b, a);
        vp(x + cosf(a1) * r_out, y, z + sinf(a1) * r_out, r, g, b, a);
        vp(x + cosf(a1) * r_in,  y, z + sinf(a1) * r_in,  r, g, b, a);
    }
    tiny3d_End();
}

static void draw_player(const Player *p, float t) {
    if (!p->active && !p->is_ai) return;

    float bob = sinf(p->anim_phase) * 0.08f;
    float pulse = 0.85f + 0.15f * sinf(t * 5.0f + p->id);
    draw_ring_3d(p->pos.x, p->pos.y + 0.05f, p->pos.z, 0.50f, 0.72f * pulse,
                 p->ring_r, p->ring_g, p->ring_b, 0.90f);
    draw_ring_3d(p->pos.x, p->pos.y + 0.06f, p->pos.z, 0.0f, 0.48f,
                 p->ring_r, p->ring_g, p->ring_b, 0.25f);

    if (p->revive_state) {
        draw_box_c(p->pos.x, p->pos.y + 0.85f, p->pos.z, 1.05f, 1.05f, 1.05f,
                   p->ring_r, p->ring_g, p->ring_b, 0.42f);
        return;
    }

    float px = p->pos.x, py = p->pos.y + bob, pz = p->pos.z;
    float fx = sinf(p->yaw), fz = cosf(p->yaw);

    if (p->id == CHAR_WALKER) {
        draw_box_c(px, py + 0.48f, pz, 0.58f, 0.68f, 0.44f, 0.16f, 0.54f, 0.82f, 1.0f);
        draw_box_c(px, py + 1.05f, pz, 0.52f, 0.50f, 0.50f, 0.96f, 0.80f, 0.66f, 1.0f);
        draw_box_c(px, py + 1.32f, pz, 0.82f, 0.10f, 0.72f, 0.54f, 0.34f, 0.16f, 1.0f);
        draw_box_c(px, py + 1.48f, pz, 0.46f, 0.24f, 0.44f, 0.54f, 0.34f, 0.16f, 1.0f);
        if (p->attack_timer > 0.0f) {
            draw_ring_3d(px + fx * 1.15f, py + 0.65f, pz + fz * 1.15f, 0.85f, 1.05f, 0.98f, 0.86f, 0.28f, 0.95f);
        }
    } else if (p->id == CHAR_ROBERT) {
        draw_box_c(px, py + 0.48f, pz, 0.56f, 0.68f, 0.44f, 0.24f, 0.72f, 0.44f, 1.0f);
        draw_box_c(px, py + 1.04f, pz, 0.52f, 0.50f, 0.50f, 0.96f, 0.82f, 0.68f, 1.0f);
        draw_box_c(px, py + 1.32f, pz, 0.56f, 0.18f, 0.56f, 0.34f, 0.22f, 0.12f, 1.0f);
        draw_box_c(px + fx * 0.48f, py + 0.78f, pz + fz * 0.48f, 0.22f, 0.30f, 0.22f, 1.0f, 0.88f, 0.28f, 1.0f);
    } else if (p->id == CHAR_BUTTERCUP) {
        draw_box_c(px, py + 0.34f, pz, 0.42f, 0.38f, 0.76f, 0.10f, 0.11f, 0.14f, 1.0f);
        draw_box_c(px + fx * 0.38f, py + 0.62f, pz + fz * 0.38f, 0.38f, 0.34f, 0.40f, 0.12f, 0.13f, 0.16f, 1.0f);
        draw_box_c(px + fx * 0.54f, py + 0.56f, pz + fz * 0.54f, 0.20f, 0.16f, 0.22f, 0.15f, 0.15f, 0.18f, 1.0f);
        float wag = sinf(t * 14.0f) * 0.16f;
        draw_box_c(px - fx * 0.44f + wag, py + 0.50f, pz - fz * 0.44f, 0.10f, 0.30f, 0.10f, 0.12f, 0.13f, 0.16f, 1.0f);
    } else {
        draw_box_c(px, py + 0.68f, pz, 0.88f, 1.02f, 0.68f, 0.22f, 0.52f, 0.28f, 1.0f);
        draw_box_c(px, py + 1.32f, pz, 0.64f, 0.52f, 0.58f, 0.26f, 0.62f, 0.30f, 1.0f);
        draw_box_c(px - 0.28f, py + 1.72f, pz, 0.14f, 0.38f, 0.14f, 0.44f, 0.30f, 0.18f, 1.0f);
        draw_box_c(px + 0.28f, py + 1.72f, pz, 0.14f, 0.38f, 0.14f, 0.44f, 0.30f, 0.18f, 1.0f);
        draw_box_c(px + fx * 0.30f - fz * 0.14f, py + 1.36f, pz + fz * 0.30f + fx * 0.14f, 0.10f, 0.10f, 0.08f, 0.55f, 1.0f, 0.72f, 1.0f);
        draw_box_c(px + fx * 0.30f + fz * 0.14f, py + 1.36f, pz + fz * 0.30f - fx * 0.14f, 0.10f, 0.10f, 0.08f, 0.55f, 1.0f, 0.72f, 1.0f);
    }
}

static void draw_critter(const Critter *c) {
    if (!c->active) return;
    float hop = fabsf(sinf(c->hop_phase)) * 0.22f;
    float r = c->hit_flash > 0 ? 1.0f : 0.74f;
    float g = c->hit_flash > 0 ? 0.92f : 0.18f;
    float b = c->hit_flash > 0 ? 0.72f : 0.18f;
    draw_ring_3d(c->pos.x, c->pos.y + 0.04f, c->pos.z, 0.0f, 0.42f, 0.08f, 0.06f, 0.08f, 0.45f);
    draw_box_c(c->pos.x, c->pos.y + 0.38f + hop, c->pos.z, 0.58f, 0.52f, 0.58f, r, g, b, 1.0f);
    draw_box_c(c->pos.x, c->pos.y + 0.74f + hop, c->pos.z, 0.28f, 0.22f, 0.28f, 0.95f, 0.55f, 0.15f, 1.0f);
}

static void draw_hud(const GameState *gs, const MATRIX *mvp) {
    const char *names[4] = { "P1 WALKER", "P2 ROBERT", "P3 BUTTERCUP", "P4 BRAMBLE" };
    char buf[96];

    for (int i = 0; i < MAX_PLAYERS; i++) {
        const Player *p = &gs->players[i];
        float bx = 18.0f + i * 206.0f;
        draw_rect2d(bx, 12.0f, 196.0f, 44.0f, 0.05f, 0.12f, 0.16f, 0.78f);
        draw_rect2d(bx, 12.0f, 6.0f, 44.0f, p->ring_r, p->ring_g, p->ring_b, 0.95f);

        if (p->active) {
            draw_text2d(bx + 12.0f, 18.0f, 1.6f, 0.95f, 0.98f, 0.95f, 1.0f, names[i]);
            snprintf(buf, sizeof(buf), "HP %d/%d  %d", p->hp, p->max_hp, p->shards);
            draw_text2d(bx + 12.0f, 36.0f, 1.5f, p->ring_r, p->ring_g, p->ring_b, 1.0f, buf);
        } else if (p->is_ai) {
            draw_text2d(bx + 12.0f, 18.0f, 1.5f, 0.85f, 0.92f, 0.88f, 0.95f, names[i]);
            draw_text2d(bx + 12.0f, 36.0f, 1.3f, 0.65f, 0.95f, 0.75f, 0.95f, "AI / PRESS START");
        } else {
            draw_text2d(bx + 12.0f, 20.0f, 1.4f, 0.65f, 0.75f, 0.78f, 0.85f, names[i]);
            draw_text2d(bx + 12.0f, 37.0f, 1.3f, 1.0f, 0.86f, 0.36f, 0.95f, "PRESS START");
        }
    }

    for (int i = 0; i < MAX_POPUPS; i++) {
        const FloatPopup *fp = &gs->popups[i];
        if (!fp->active) continue;
        float sx, sy;
        if (!project_to_2d(fp->pos, mvp, &sx, &sy)) continue;
        float a = fp->life / fp->max_life;
        if (fp->is_shard) {
            snprintf(buf, sizeof(buf), "+%d", fp->value);
            draw_rect2d(sx - 10.0f, sy - 4.0f, 12.0f, 12.0f, 1.0f, 0.84f, 0.22f, a);
            draw_text2d(sx + 6.0f, sy - 4.0f, 2.2f, fp->r, fp->g, fp->b, a, buf);
        } else {
            snprintf(buf, sizeof(buf), "%d", fp->value);
            draw_text2d(sx - 8.0f, sy - 8.0f, 2.4f, 0.08f, 0.05f, 0.02f, a, buf);
            draw_text2d(sx - 10.0f, sy - 10.0f, 2.4f, fp->r, fp->g, fp->b, a, buf);
        }
    }

    draw_rect2d(18.0f, 474.0f, 812.0f, 26.0f, 0.04f, 0.11f, 0.15f, 0.72f);
    snprintf(buf, sizeof(buf), "X:JUMP  SQ:ATTACK  O:SPECIAL  TRI:TALK BRAMBLE  L1/R1:MAP   SHARDS:%d", gs->total_shards);
    draw_text2d(30.0f, 482.0f, 1.45f, 0.90f, 0.96f, 0.92f, 0.95f, buf);

    if (gs->dialogue_open && gs->story_count > 0) {
        const StoryLine *ln = &gs->story_lines[gs->dialogue_idx];
        draw_rect2d(48.0f, 344.0f, 752.0f, 120.0f, 0.05f, 0.14f, 0.18f, 0.92f);
        draw_rect2d(48.0f, 344.0f, 752.0f, 4.0f, 0.98f, 0.82f, 0.28f, 1.0f);
        draw_text2d(70.0f, 358.0f, 2.0f, 1.0f, 0.86f, 0.34f, 1.0f, ln->speaker);
        draw_text_wrapped(70.0f, 384.0f, 1.75f, 62, 0.94f, 0.98f, 0.96f, 1.0f, ln->text);
        draw_text2d(648.0f, 444.0f, 1.35f, 0.60f, 0.96f, 0.82f, 0.95f, "PRESS X NEXT");
    }

    if (gs->map_open) {
        const char *regions[5] = {
            "1. WHISPERING MOSS POOL (ACTIVE)",
            "2. CHIMING STREAMS (MILESTONE 3)",
            "3. CRYSTAL FLOWER FOREST (MILESTONE 3)",
            "4. SEA TURTLE COAST (MILESTONE 3)",
            "5. FRONTIER FARMSTEAD (BOOK 2)"
        };
        draw_rect2d(104.0f, 92.0f, 640.0f, 316.0f, 0.04f, 0.12f, 0.18f, 0.94f);
        draw_rect2d(104.0f, 92.0f, 640.0f, 5.0f, 0.36f, 0.96f, 0.82f, 1.0f);
        draw_text2d(272.0f, 114.0f, 2.4f, 1.0f, 0.86f, 0.34f, 1.0f, "THE MIDNIGHT MAP");
        for (int r = 0; r < 5; r++) {
            float ry = 166.0f + r * 36.0f;
            int sel = (r == gs->selected_region);
            if (sel) draw_rect2d(140.0f, ry - 6.0f, 568.0f, 28.0f, 0.14f, 0.42f, 0.38f, 0.85f);
            draw_text2d(158.0f, ry, 1.85f, sel ? 1.0f : 0.72f, sel ? 0.95f : 0.86f, sel ? 0.48f : 0.82f, 1.0f, regions[r]);
        }
        draw_text2d(260.0f, 372.0f, 1.45f, 0.70f, 0.92f, 0.88f, 1.0f, "LEFT/RIGHT: SELECT   X/L1: CLOSE");
    }
}

static void poll_pads(PadSample out[MAX_PLAYERS]) {
    padInfo padinfo;
    padData paddata;
    memset(out, 0, sizeof(PadSample) * MAX_PLAYERS);
    memset(&padinfo, 0, sizeof(padinfo));
    ioPadGetInfo(&padinfo);

    for (int i = 0; i < MAX_PLAYERS; i++) {
        if (!padinfo.status[i]) continue;
        memset(&paddata, 0, sizeof(paddata));
        ioPadGetData(i, &paddata);

        PadSample *ps = &out[i];
        ps->connected = 1;

        float ax = ((float)paddata.ANA_L_H - 128.0f) / 128.0f;
        float ay = ((float)paddata.ANA_L_V - 128.0f) / 128.0f;
        if (fabsf(ax) < 0.18f) ax = 0.0f;
        if (fabsf(ay) < 0.18f) ay = 0.0f;
        ps->lx = ax;
        ps->ly = ay;

        ps->start    = paddata.BTN_START;
        ps->select   = paddata.BTN_SELECT;
        ps->cross    = paddata.BTN_CROSS;
        ps->square   = paddata.BTN_SQUARE;
        ps->circle   = paddata.BTN_CIRCLE;
        ps->triangle = paddata.BTN_TRIANGLE;
        ps->l1       = paddata.BTN_L1;
        ps->r1       = paddata.BTN_R1;
        ps->up       = paddata.BTN_UP;
        ps->down     = paddata.BTN_DOWN;
        ps->left     = paddata.BTN_LEFT;
        ps->right    = paddata.BTN_RIGHT;
    }
}

static void build_tiny3d_mvp(Vec3 eye, Vec3 target, float fov_deg, float aspect, float zn, float zf, MATRIX *out_t) {
    float f = 1.0f / tanf(fov_deg * 0.5f * 3.14159265f / 180.0f);
    float fx = target.x - eye.x, fy = target.y - eye.y, fz = target.z - eye.z;
    float fl = sqrtf(fx*fx + fy*fy + fz*fz) + 1e-6f;
    fx /= fl; fy /= fl; fz /= fl;

    float upx = 0.0f, upy = 1.0f, upz = 0.0f;
    float sx = fy*upz - fz*upy, sy = fz*upx - fx*upz, sz = fx*upy - fy*upx;
    float sl = sqrtf(sx*sx + sy*sy + sz*sz) + 1e-6f;
    sx /= sl; sy /= sl; sz /= sl;

    float ux = sy*fz - sz*fy, uy = sz*fx - sx*fz, uz = sx*fy - sy*fx;

    float v[16] = {
         sx,  ux, -fx, 0.0f,
         sy,  uy, -fy, 0.0f,
         sz,  uz, -fz, 0.0f,
        -(sx*eye.x + sy*eye.y + sz*eye.z),
        -(ux*eye.x + uy*eye.y + uz*eye.z),
         (fx*eye.x + fy*eye.y + fz*eye.z),
         1.0f
    };

    float nf = 1.0f / (zn - zf);
    float pmat[16] = {
        f / aspect, 0.0f, 0.0f, 0.0f,
        0.0f,          f, 0.0f, 0.0f,
        0.0f,       0.0f, (zf + zn) * nf, -1.0f,
        0.0f,       0.0f, 2.0f * zf * zn * nf, 0.0f
    };

    float m[16] = {0};
    for (int c = 0; c < 4; c++) {
        for (int r = 0; r < 4; r++) {
            float sum = 0.0f;
            for (int k = 0; k < 4; k++) sum += pmat[k*4 + r] * v[c*4 + k];
            m[c*4 + r] = sum;
        }
    }
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
            out_t->data[r][c] = m[c*4 + r];
}

int main(int argc, char *argv[]) {
    (void)argc; (void)argv;

    sysUtilRegisterCallback(SYSUTIL_EVENT_SLOT0, sys_event_cb, NULL);
    tiny3d_Init(4 * 1024 * 1024);
    ioPadInit(7);

    srand(20261227);
    game_init(&g_game);

    PadSample pads[MAX_PLAYERS];
    const float fixed_dt = 1.0f / 60.0f;

    while (g_running) {
        sysUtilCheckCallback();
        poll_pads(pads);
        game_update(&g_game, pads, fixed_dt);

        tiny3d_Clear(0xFF0A1F28, TINY3D_CLEAR_ALL);

        tiny3d_AlphaTest(1, 0x0, TINY3D_ALPHA_FUNC_GEQUAL);
        tiny3d_BlendFunc(
            1,
            TINY3D_BLEND_FUNC_SRC_RGB_SRC_ALPHA | TINY3D_BLEND_FUNC_SRC_ALPHA_SRC_ALPHA,
            TINY3D_BLEND_FUNC_DST_RGB_ONE_MINUS_SRC_ALPHA | TINY3D_BLEND_FUNC_DST_ALPHA_ONE_MINUS_SRC_ALPHA,
            TINY3D_BLEND_RGB_FUNC_ADD | TINY3D_BLEND_ALPHA_FUNC_ADD
        );

        tiny3d_Project3D();

        MATRIX proj_hud = mat_persp_rm(55.0f, 16.0f / 9.0f, 0.5f, 220.0f);
        MATRIX view_hud = mat_look_at(g_game.cam_pos, g_game.cam_target, (Vec3){ 0.0f, 1.0f, 0.0f });
        MATRIX mvp_hud  = mat_mul_rm(&proj_hud, &view_hud);
        /* wargio/tiny3D expects column-major matrices: transpose row-major proj_hud & view_hud once */
        MATRIX proj_cm, view_cm;
        for (int r = 0; r < 4; r++) {
            for (int c = 0; c < 4; c++) {
                proj_cm.data[c][r] = proj_hud.data[r][c];
                view_cm.data[c][r] = view_hud.data[r][c];
            }
        }
        /* Keep near/far positive and non-degenerate in RSX clip space */
        proj_cm.data[2][2] = -proj_cm.data[2][2];
        proj_cm.data[3][2] = -proj_cm.data[3][2];
        tiny3d_SetProjectionMatrix(&proj_cm);
        tiny3d_SetMatrixModelView(&view_cm);

        tiny3d_SetLightsOff();
        tiny3d_SetAmbientLight(0.85f, 0.85f, 0.90f);

        world_draw(&g_game);

        for (int i = 0; i < MAX_MUSHROOM_PADS; i++) {
            if (!g_game.pads[i].active) continue;
            float s = 1.0f + 0.08f * sinf(g_game.pads[i].pulse);
            draw_box_c(g_game.pads[i].pos.x, g_game.pads[i].pos.y + 0.25f, g_game.pads[i].pos.z,
                       1.2f * s, 0.35f, 1.2f * s, 0.28f, 0.96f, 0.48f, 1.0f);
        }

        for (int i = 0; i < MAX_PLAYERS; i++) draw_player(&g_game.players[i], g_game.time);
        for (int i = 0; i < MAX_CRITTERS; i++) draw_critter(&g_game.critters[i]);

        for (int i = 0; i < MAX_BOLTS; i++) {
            if (!g_game.bolts[i].active) continue;
            draw_box_c(g_game.bolts[i].pos.x, g_game.bolts[i].pos.y, g_game.bolts[i].pos.z,
                       0.32f, 0.32f, 0.32f, 1.0f, 0.90f, 0.25f, 1.0f);
        }

        for (int i = 0; i < MAX_PARTICLES; i++) {
            const Particle *pt = &g_game.particles[i];
            if (!pt->active) continue;
            draw_box_c(pt->pos.x, pt->pos.y, pt->pos.z, pt->size, pt->size, pt->size,
                       pt->r, pt->g, pt->b, pt->a);
        }

        tiny3d_Project2D();
        MATRIX id = MatrixIdentity();
        tiny3d_SetMatrixModelView(&id);
        draw_hud(&g_game, &mvp_hud);

        tiny3d_Flip();
    }

    ioPadEnd();
    return 0;
}
