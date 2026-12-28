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

void audio_init(void);
void audio_update(GameState *gs);
void audio_shutdown(void);

static volatile int g_running = 1;
static GameState g_game;

static void sys_event_cb(u64 status, u64 param, void *userdata) {
    (void)param;
    (void)userdata;
    if (status == SYSUTIL_EXIT_GAME) g_running = 0;
}

/*
 * Tiny3D 3D space: after the divide by w, x/y are PIXELS on a 1920x1080 canvas
 * (0,0 = centre), not -1..1. Vectors are rows: v * ModelView * Projection.
 */
#define FOCAL_PX    1300.0f
#define DEPTH_SCALE 256.0f

static MATRIX camera_view(Vec3 eye, Vec3 at) {
    float fx = at.x - eye.x, fy = at.y - eye.y, fz = at.z - eye.z;
    float fl = sqrtf(fx*fx + fy*fy + fz*fz) + 1e-6f;
    fx /= fl; fy /= fl; fz /= fl;
    float sx = -fz, sz = fx;
    float sl = sqrtf(sx*sx + sz*sz) + 1e-6f;
    sx /= sl; sz /= sl;
    float ux = -sz*fy, uy = sz*fx - sx*fz, uz = sx*fy;
    MATRIX m = {{
        { sx,   ux,   fx,   0.0f },
        { 0.0f, uy,   fy,   0.0f },
        { sz,   uz,   fz,   0.0f },
        { -(sx*eye.x + sz*eye.z),
          -(ux*eye.x + uy*eye.y + uz*eye.z),
          -(fx*eye.x + fy*eye.y + fz*eye.z), 1.0f }
    }};
    return m;
}

static MATRIX camera_proj(void) {
    const float near_z = 0.5f;
    const float far_z  = 120.0f;
    const float a = far_z / (far_z - near_z);
    const float b = (-far_z * near_z) / (far_z - near_z);
    MATRIX p = {{
        { FOCAL_PX, 0.0f,      0.0f, 0.0f },
        { 0.0f,     -FOCAL_PX, 0.0f, 0.0f },
        { 0.0f,     0.0f,      a,    1.0f },
        { 0.0f,     0.0f,      b,    0.0f }
    }};
    return p;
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

static int project_to_2d(Vec3 w, const MATRIX *view, float *sx, float *sy) {
    const float (*m)[4] = view->data;
    float x = w.x*m[0][0] + w.y*m[1][0] + w.z*m[2][0] + m[3][0];
    float y = w.x*m[0][1] + w.y*m[1][1] + w.z*m[2][1] + m[3][1];
    float z = w.x*m[0][2] + w.y*m[1][2] + w.z*m[2][2] + m[3][2];
    if (z <= 0.1f) return 0;
    *sx = 422.0f + 0.480f * FOCAL_PX * x / z;
    *sy = 255.0f - 0.507f * FOCAL_PX * y / z;
    return 1;
}

static __attribute__((unused)) void draw_box_c(float cx, float cy, float cz, float wx, float wy, float wz,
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
        float a0 = (float)i / segs * 2.0f * (float)M_PI;
        float a1 = (float)(i + 1) / segs * 2.0f * (float)M_PI;
        vp(x + cosf(a0) * r_in,  y, z + sinf(a0) * r_in,  r, g, b, a);
        vp(x + cosf(a0) * r_out, y, z + sinf(a0) * r_out, r, g, b, a);
        vp(x + cosf(a1) * r_out, y, z + sinf(a1) * r_out, r, g, b, a);
        vp(x + cosf(a1) * r_in,  y, z + sinf(a1) * r_in,  r, g, b, a);
    }
    tiny3d_End();
}

static __attribute__((unused)) void draw_player(const Player *p, float t) {
    (void)p; (void)t;
}

static __attribute__((unused)) void draw_critter(const Critter *c) {
    (void)c;
}

static void draw_hud(const GameState *gs, const MATRIX *mvp) {
    const char *names[4] = { "P1 WALKER", "P2 ROBERT", "P3 BUTTERCUP", "P4 BRAMBLE" };
    char buf[128];

    /* 1. Player Cards with Visual HP Bars */
    for (int i = 0; i < MAX_PLAYERS; i++) {
        const Player *p = &gs->players[i];
        float bx = 18.0f + i * 206.0f;
        draw_rect2d(bx, 10.0f, 196.0f, 48.0f, 0.04f, 0.11f, 0.16f, 0.80f);
        draw_rect2d(bx, 10.0f, 6.0f, 48.0f, p->ring_r, p->ring_g, p->ring_b, 0.96f);

        if (p->active) {
            float frac = (p->max_hp > 0) ? (float)p->hp / (float)p->max_hp : 0.0f;
            if (frac < 0.0f) frac = 0.0f;
            if (frac > 1.0f) frac = 1.0f;

            draw_text2d(bx + 12.0f, 15.0f, 1.40f, 0.96f, 0.98f, 0.96f, 1.0f, names[i]);
            snprintf(buf, sizeof(buf), "%d", p->shards);
            draw_text2d(bx + 160.0f, 16.0f, 1.25f, 1.0f, 0.88f, 0.32f, 1.0f, buf);

            float br = (frac > 0.50f) ? 0.24f : (frac > 0.25f ? 0.98f : 0.96f);
            float bg = (frac > 0.50f) ? 0.92f : (frac > 0.25f ? 0.78f : 0.26f);
            float bb = (frac > 0.50f) ? 0.50f : (frac > 0.25f ? 0.22f : 0.24f);

            draw_rect2d(bx + 12.0f, 34.0f, 108.0f, 10.0f, 0.12f, 0.16f, 0.20f, 0.95f);
            draw_rect2d(bx + 13.0f, 35.0f, 106.0f * frac, 8.0f, br, bg, bb, 0.98f);
            snprintf(buf, sizeof(buf), "%d/%d", p->hp, p->max_hp);
            draw_text2d(bx + 128.0f, 34.0f, 1.25f, 0.92f, 0.96f, 0.94f, 1.0f, buf);
        } else if (p->is_ai) {
            draw_text2d(bx + 12.0f, 16.0f, 1.35f, 0.86f, 0.92f, 0.90f, 0.95f, names[i]);
            draw_text2d(bx + 12.0f, 36.0f, 1.15f, 0.65f, 0.95f, 0.75f, 0.95f, "AI / PRESS START");
        } else {
            draw_text2d(bx + 12.0f, 18.0f, 1.30f, 0.65f, 0.75f, 0.78f, 0.85f, names[i]);
            draw_text2d(bx + 12.0f, 36.0f, 1.15f, 1.0f, 0.86f, 0.36f, 0.95f, "PRESS START");
        }
    }

    /* 2. Region Entry Banner */
    if (gs->region_banner_timer > 0.0f && !gs->paused && !gs->map_open) {
        const char *rname = world_region_name(gs->current_region);
        float a = gs->region_banner_timer < 0.8f ? (gs->region_banner_timer / 0.8f) : 1.0f;
        float tw = (float)strlen(rname) * 6.0f * 1.65f;
        draw_rect2d(234.0f, 66.0f, 380.0f, 28.0f, 0.04f, 0.12f, 0.18f, 0.84f * a);
        draw_rect2d(234.0f, 66.0f, 380.0f, 3.0f, 0.34f, 0.96f, 0.84f, 0.96f * a);
        draw_text2d(424.0f - tw * 0.5f, 75.0f, 1.65f, 1.0f, 0.94f, 0.68f, a, rname);
    }

    /* 3. Compact Top-Right Mini-Radar (60x60 world + 4 portal pips) */
    {
        float rx = 740.0f, ry = 66.0f, rw = 90.0f, rh = 90.0f;
        float cx = rx + rw * 0.5f, cy = ry + rh * 0.5f;
        float scale = 39.0f / WORLD_HALF_SIZE;
        draw_rect2d(rx, ry, rw, rh, 0.03f, 0.10f, 0.14f, 0.78f);
        draw_rect2d(rx, ry, rw, 2.0f, 0.32f, 0.90f, 0.82f, 0.90f);
        draw_rect2d(rx, ry + rh - 2.0f, rw, 2.0f, 0.32f, 0.90f, 0.82f, 0.90f);
        /* 4 edge portal pips */
        draw_rect2d(cx - 4.0f, ry + 3.0f, 8.0f, 4.0f, 0.30f, 0.98f, 0.80f, 0.95f);
        draw_rect2d(cx - 4.0f, ry + rh - 7.0f, 8.0f, 4.0f, 0.30f, 0.98f, 0.80f, 0.95f);
        draw_rect2d(rx + 3.0f, cy - 4.0f, 4.0f, 8.0f, 0.30f, 0.98f, 0.80f, 0.95f);
        draw_rect2d(rx + rw - 7.0f, cy - 4.0f, 4.0f, 8.0f, 0.30f, 0.98f, 0.80f, 0.95f);

        for (int i = 0; i < MAX_CRITTERS; i++) {
            const Critter *c = &gs->critters[i];
            if (!c->active) continue;
            draw_rect2d(cx + c->pos.x * scale - 1.5f, cy + c->pos.z * scale - 1.5f,
                        3.0f, 3.0f, 0.96f, 0.32f, 0.24f, 0.88f);
        }
        for (int i = 0; i < MAX_PLAYERS; i++) {
            const Player *p = &gs->players[i];
            if (!p->active && !p->is_ai) continue;
            float sz = p->active ? 5.0f : 3.5f;
            draw_rect2d(cx + p->pos.x * scale - sz * 0.5f, cy + p->pos.z * scale - sz * 0.5f,
                        sz, sz, p->ring_r, p->ring_g, p->ring_b, 1.0f);
        }
        if (gs->sound_muted) {
            draw_rect2d(rx, ry + rh + 4.0f, rw, 16.0f, 0.38f, 0.12f, 0.12f, 0.86f);
            draw_text2d(rx + 18.0f, ry + rh + 8.0f, 1.25f, 1.0f, 0.80f, 0.72f, 1.0f, "MUTED");
        }
    }

    /* 4. Floating Combat / Shard Popups */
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

    /* 5. Portal Proximity Prompt */
    if (gs->portal_prompt[0] && !gs->paused && !gs->map_open && !gs->dialogue_open) {
        float pw = (float)strlen(gs->portal_prompt) * 6.0f * 1.55f;
        draw_rect2d(244.0f, 436.0f, 360.0f, 28.0f, 0.05f, 0.20f, 0.22f, 0.88f);
        draw_rect2d(244.0f, 436.0f, 360.0f, 3.0f, 0.30f, 0.98f, 0.82f, 1.0f);
        draw_text2d(424.0f - pw * 0.5f, 446.0f, 1.55f, 0.92f, 1.0f, 0.86f, 1.0f, gs->portal_prompt);
    }

    /* 6. Bottom Controls Bar */
    draw_rect2d(18.0f, 474.0f, 812.0f, 26.0f, 0.04f, 0.11f, 0.15f, 0.78f);
    snprintf(buf, sizeof(buf), "X:JUMP  SQ:ATK  O:SPC  TRI:TALK  L1/R1:MAP  START:PAUSE  SHARDS:%d", gs->total_shards);
    draw_text2d(48.0f, 482.0f, 1.45f, 0.90f, 0.96f, 0.92f, 0.96f, buf);

    /* 7. Story Dialogue Box */
    if (gs->dialogue_open && gs->story_count > 0) {
        const StoryLine *ln = &gs->story_lines[gs->dialogue_idx];
        draw_rect2d(48.0f, 344.0f, 752.0f, 120.0f, 0.05f, 0.14f, 0.18f, 0.94f);
        draw_rect2d(48.0f, 344.0f, 752.0f, 4.0f, 0.98f, 0.82f, 0.28f, 1.0f);
        draw_text2d(70.0f, 358.0f, 2.0f, 1.0f, 0.86f, 0.34f, 1.0f, ln->speaker);
        draw_text_wrapped(70.0f, 384.0f, 1.75f, 62, 0.94f, 0.98f, 0.96f, 1.0f, ln->text);
        draw_text2d(620.0f, 444.0f, 1.35f, 0.60f, 0.96f, 0.82f, 0.95f, "X: NEXT  O: CLOSE");
    }

    /* 8. Working World Map Fast-Travel Overlay */
    if (gs->map_open) {
        draw_rect2d(0.0f, 0.0f, 848.0f, 512.0f, 0.02f, 0.06f, 0.10f, 0.45f);
        draw_rect2d(104.0f, 84.0f, 640.0f, 336.0f, 0.04f, 0.12f, 0.18f, 0.95f);
        draw_rect2d(104.0f, 84.0f, 640.0f, 5.0f, 0.36f, 0.96f, 0.82f, 1.0f);
        draw_text2d(272.0f, 104.0f, 2.4f, 1.0f, 0.86f, 0.34f, 1.0f, "THE MIDNIGHT MAP");
        for (int r = 0; r < NUM_REGIONS; r++) {
            float ry = 156.0f + r * 38.0f;
            int sel = (r == gs->selected_region);
            int cur = (r == gs->current_region);
            snprintf(buf, sizeof(buf), "%d. %s%s", r + 1, world_region_name(r), cur ? " (HERE)" : "");
            if (sel) draw_rect2d(140.0f, ry - 7.0f, 568.0f, 30.0f, 0.14f, 0.44f, 0.38f, 0.90f);
            draw_text2d(158.0f, ry, 1.75f,
                        sel ? 1.0f : (cur ? 0.56f : 0.78f),
                        sel ? 0.95f : (cur ? 0.98f : 0.88f),
                        sel ? 0.46f : (cur ? 0.82f : 0.86f), 1.0f, buf);
        }
        draw_text2d(216.0f, 354.0f, 1.35f, 0.68f, 0.90f, 0.86f, 0.92f, "OR WALK THROUGH ANY GLOWING PORTAL");
        draw_text2d(194.0f, 384.0f, 1.45f, 0.96f, 0.92f, 0.66f, 1.0f, "UP/DN: SELECT   X: TRAVEL   O/L1: CLOSE");
    }

    /* 9. Working Pause Menu Overlay */
    if (gs->paused) {
        const char *opts[4] = {
            "RESUME",
            "WORLD MAP",
            gs->sound_muted ? "SOUND: MUTED" : "SOUND: ON",
            "HEAL & RESPAWN"
        };
        const char *rname = world_region_name(gs->current_region);
        float rw = (float)strlen(rname) * 6.0f * 1.30f;

        draw_rect2d(0.0f, 0.0f, 848.0f, 512.0f, 0.02f, 0.06f, 0.09f, 0.58f);
        draw_rect2d(244.0f, 104.0f, 360.0f, 290.0f, 0.04f, 0.12f, 0.18f, 0.95f);
        draw_rect2d(244.0f, 104.0f, 360.0f, 5.0f, 1.0f, 0.84f, 0.30f, 1.0f);
        draw_text2d(360.0f, 126.0f, 2.6f, 1.0f, 0.88f, 0.36f, 1.0f, "PAUSED");
        draw_text2d(424.0f - rw * 0.5f, 162.0f, 1.30f, 0.62f, 0.94f, 0.84f, 0.96f, rname);

        for (int i = 0; i < 4; i++) {
            float oy = 198.0f + i * 38.0f;
            int sel = (i == gs->pause_idx);
            if (sel) draw_rect2d(280.0f, oy - 7.0f, 288.0f, 30.0f, 0.14f, 0.44f, 0.38f, 0.92f);
            float ow = (float)strlen(opts[i]) * 6.0f * 1.80f;
            draw_text2d(424.0f - ow * 0.5f, oy, 1.80f,
                        sel ? 1.0f : 0.80f,
                        sel ? 0.96f : 0.88f,
                        sel ? 0.50f : 0.86f, 1.0f, opts[i]);
        }
        draw_text2d(262.0f, 368.0f, 1.30f, 0.72f, 0.92f, 0.88f, 1.0f, "UP/DN: MOVE  X: OK  START: RESUME");
    }
}

static __attribute__((unused)) void poll_pads(PadSample out[MAX_PLAYERS]) {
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

#include "midnight_party_fx.h"
#include "story_quest.h"

int main(int argc, char *argv[]) {
    (void)argc; (void)argv;

    sysUtilRegisterCallback(SYSUTIL_EVENT_SLOT0, sys_event_cb, NULL);
    tiny3d_Init(4 * 1024 * 1024);
    ioPadInit(7);
    audio_init();

    srand(20261227);
    game_init(&g_game);

    PadSample pads[MAX_PLAYERS];
    const float fixed_dt = 1.0f / 60.0f;

    while (g_running) {
        sysUtilCheckCallback();
        mpfx_poll_pads(pads);
        if (!storyq_update(&g_game, pads, fixed_dt)) {
            game_update(&g_game, pads, fixed_dt);
        }
        audio_update(&g_game);

        u32 bg = 0x0A1F28FF;
        if (g_game.current_region == REGION_CHIMING_STREAMS)     bg = 0x082224FF;
        else if (g_game.current_region == REGION_CRYSTAL_FOREST) bg = 0x160E2AFF;
        else if (g_game.current_region == REGION_TURTLE_COAST)   bg = 0x0D2B3BFF;
        else if (g_game.current_region == REGION_FARMSTEAD)      bg = 0x1B1C14FF;

        tiny3d_Clear(bg, TINY3D_CLEAR_ALL);

        tiny3d_AlphaTest(1, 0x0, TINY3D_ALPHA_FUNC_GEQUAL);
        tiny3d_BlendFunc(
            1,
            TINY3D_BLEND_FUNC_SRC_RGB_SRC_ALPHA | TINY3D_BLEND_FUNC_SRC_ALPHA_SRC_ALPHA,
            TINY3D_BLEND_FUNC_DST_RGB_ONE_MINUS_SRC_ALPHA | TINY3D_BLEND_FUNC_DST_ALPHA_ONE_MINUS_SRC_ALPHA,
            TINY3D_BLEND_RGB_FUNC_ADD | TINY3D_BLEND_ALPHA_FUNC_ADD
        );

        tiny3d_Project3D();

        MATRIX view = camera_view(g_game.cam_pos, g_game.cam_target);
        MATRIX proj = camera_proj();
        tiny3d_SetProjectionMatrix(&proj);
        tiny3d_SetMatrixModelView(&view);

        tiny3d_SetLightsOff();
        tiny3d_SetAmbientLight(0.85f, 0.85f, 0.90f);

        mpfx_set_lights(&g_game);
        world_draw(&g_game);
        storyq_draw_world(&g_game);
        mpfx_draw_environment(&g_game);
        mpfx_draw_scene_actors(&g_game);
        mpfx_draw_rem_companion(&g_game);

        tiny3d_Project2D();
        MATRIX id = MatrixIdentity();
        tiny3d_SetMatrixModelView(&id);
        draw_hud(&g_game, &view);
        storyq_draw_hud(&g_game, &view);

        tiny3d_Flip();
    }

    audio_shutdown();
    ioPadEnd();
    return 0;
}
