#ifndef STORY_QUEST_H
#define STORY_QUEST_H

#include "story_data.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

#define STORY_SAVE_PATH  "/dev_hdd0/game/MMAP00001/USRDIR/story_save.dat"
#define STORY_SAVE_MAGIC 0x4D4D5332u

enum {
    SQ_NONE = 0,
    SQ_BEATS = 1,
    SQ_CHOICE = 2,
    SQ_CHOICE_REPLY = 3,
    SQ_TASK = 4,
    SQ_TASK_DONE = 5,
    SQ_WHISPER = 6,
    SQ_JOURNAL = 7
};

typedef struct {
    u32 magic;
    int chapter_idx;
    int unlocked_ch;
    int relics;
    int choice_fork;
    int choice_wolf;
    int choice_troll;
    int whispers_read;
} StorySaveData;

typedef struct {
    int loaded;
    int chapter_idx;
    int unlocked_ch;
    int relics;
    int choice_fork;
    int choice_wolf;
    int choice_troll;
    int whispers_read;

    int mode;
    int beat_idx;
    int choice_sel;
    int task_taps;
    float task_flash;
    int whisper_idx;
    int journal_sel;

    int nearby_kind;        /* 0=none, 1=chapter beacon, 2=whisper */
    int nearby_whisper_idx;

    float banner_timer;
    char banner_title[48];
    char banner_sub[64];

    u32 prev_cross;
    u32 prev_circle;
    u32 prev_square;
    u32 prev_tri;
    u32 prev_start;
    u32 prev_select;
    u32 prev_up;
    u32 prev_down;
} StoryQuestState;

static StoryQuestState g_sq;

static float sq_dist2d(float ax, float az, float bx, float bz) {
    float dx = ax - bx, dz = az - bz;
    return sqrtf(dx * dx + dz * dz);
}

static void sq_whisper_pos(int idx, float *ox, float *oz) {
    const StoryWhisper *w = &g_story_whispers[idx];
    float x = w->wx, z = w->wz;
    /* Keep Chiming Streams bank whispers dry and W7 clear of the turtle shell */
    if (idx == 2) { x = 7.4f; z = 8.5f; }
    else if (idx == 3) { x = -15.0f; z = -9.5f; }
    else if (idx == 7) { x = -14.0f; z = -0.8f; }
    *ox = x;
    *oz = z;
}

static void sq_save(void) {
    StorySaveData d;
    memset(&d, 0, sizeof(d));
    d.magic = STORY_SAVE_MAGIC;
    d.chapter_idx = g_sq.chapter_idx;
    d.unlocked_ch = g_sq.unlocked_ch;
    d.relics = g_sq.relics;
    d.choice_fork = g_sq.choice_fork;
    d.choice_wolf = g_sq.choice_wolf;
    d.choice_troll = g_sq.choice_troll;
    d.whispers_read = g_sq.whispers_read;

    FILE *fp = fopen(STORY_SAVE_PATH, "wb");
    if (!fp) return;
    fwrite(&d, sizeof(d), 1, fp);
    fclose(fp);
}

static void sq_init_if_needed(void) {
    if (g_sq.loaded) return;
    memset(&g_sq, 0, sizeof(g_sq));
    g_sq.loaded = 1;

    FILE *fp = fopen(STORY_SAVE_PATH, "rb");
    if (fp) {
        StorySaveData d;
        size_t n = fread(&d, sizeof(d), 1, fp);
        fclose(fp);
        if (n == 1 && d.magic == STORY_SAVE_MAGIC) {
            if (d.chapter_idx >= 0 && d.chapter_idx <= STORY_CHAPTER_COUNT)
                g_sq.chapter_idx = d.chapter_idx;
            if (d.unlocked_ch >= 0 && d.unlocked_ch <= STORY_CHAPTER_COUNT)
                g_sq.unlocked_ch = d.unlocked_ch;
            g_sq.relics = d.relics & 0x0F;
            g_sq.choice_fork = (d.choice_fork >= 0 && d.choice_fork <= 2) ? d.choice_fork : 0;
            g_sq.choice_wolf = (d.choice_wolf >= 0 && d.choice_wolf <= 2) ? d.choice_wolf : 0;
            g_sq.choice_troll = (d.choice_troll >= 0 && d.choice_troll <= 2) ? d.choice_troll : 0;
            g_sq.whispers_read = d.whispers_read;
        }
    }

    if (g_sq.chapter_idx == 0) {
        g_sq.banner_timer = 5.2f;
        snprintf(g_sq.banner_title, sizeof(g_sq.banner_title), "BOOK 1: THE MIDNIGHT MAP");
        snprintf(g_sq.banner_sub, sizeof(g_sq.banner_sub), "CROSS THE BRIDGE TO THE GOLD BEACON");
    } else if (g_sq.chapter_idx < STORY_CHAPTER_COUNT) {
        const StoryChapter *ch = &g_story_chapters[g_sq.chapter_idx];
        g_sq.banner_timer = 4.2f;
        snprintf(g_sq.banner_title, sizeof(g_sq.banner_title), "CH.%d: %s", ch->chapter_num, ch->title);
        snprintf(g_sq.banner_sub, sizeof(g_sq.banner_sub), "PRESS SELECT FOR STORY JOURNAL");
    }
}

static void sq_sync_game_prev(GameState *gs, const PadSample pads[MAX_PLAYERS]) {
    for (int i = 0; i < MAX_PLAYERS; i++) {
        gs->prev_start[i]    = pads[i].start;
        gs->prev_cross[i]    = pads[i].cross;
        gs->prev_square[i]   = pads[i].square;
        gs->prev_circle[i]   = pads[i].circle;
        gs->prev_triangle[i] = pads[i].triangle;
        gs->prev_select[i]   = pads[i].select;
        gs->prev_l1[i]       = pads[i].l1;
        gs->prev_r1[i]       = pads[i].r1;
        gs->prev_up[i]       = pads[i].up;
        gs->prev_down[i]     = pads[i].down;
        gs->prev_left[i]     = pads[i].left;
        gs->prev_right[i]    = pads[i].right;
    }
}

static int sq_lead_idx(const GameState *gs) {
    for (int i = 0; i < MAX_PLAYERS; i++) {
        if (gs->players[i].active) return i;
    }
    return 0;
}

static void sq_burst(GameState *gs, Vec3 center, int count, float r, float g, float b) {
    for (int i = 0; i < count; i++) {
        float ang = (float)i * (6.28318f / (float)count);
        float spd = 1.6f + (float)(i % 3) * 0.9f;
        Vec3 v = { cosf(ang) * spd, 2.2f + (float)(i % 4) * 0.7f, sinf(ang) * spd };
        game_spawn_particle(gs, center, v, r, g, b, 0.16f, 0.65f);
    }
}

static int sq_beat_visible(const StoryBeat *b) {
    if (b->cond == 0) return 1;
    if (g_sq.choice_fork == 0) return b->cond == 1;
    return b->cond == g_sq.choice_fork;
}

static int sq_next_beat(const StoryChapter *ch, int start_idx) {
    for (int i = start_idx; i < ch->beat_count; i++) {
        if (sq_beat_visible(&ch->beats[i])) return i;
    }
    return -1;
}

static void sq_grant_shards(GameState *gs, int amount) {
    if (amount <= 0) return;
    int li = sq_lead_idx(gs);
    gs->players[li].shards += amount;
    gs->total_shards += amount;
    Vec3 pop = gs->players[li].pos;
    pop.y += 1.6f;
    game_spawn_popup(gs, pop, amount, 1, 1.0f, 0.94f, 0.34f);
}

static const char *sq_relic_name(int mask) {
    if (mask & STORY_RELIC_MAP) return "MIDNIGHT MAP";
    if (mask & STORY_RELIC_FEATHER) return "SILVER FEATHER";
    if (mask & STORY_RELIC_GOLD_STONE) return "GOLDEN STONE";
    if (mask & STORY_RELIC_HELMET) return "LANTERN-HELMET";
    return "";
}

static void sq_complete_chapter(GameState *gs) {
    if (g_sq.chapter_idx >= STORY_CHAPTER_COUNT) return;
    const StoryChapter *ch = &g_story_chapters[g_sq.chapter_idx];

    sq_grant_shards(gs, ch->reward_shards);
    g_sq.relics |= ch->relic_mask;

    if (ch->heal_party) {
        for (int i = 0; i < MAX_PLAYERS; i++) {
            gs->players[i].hp = gs->players[i].max_hp;
            gs->players[i].revive_state = 0;
        }
        gs->sfx_flags |= SFX_HEAL;
    }

    int li = sq_lead_idx(gs);
    Vec3 burst = gs->players[li].pos;
    burst.y += 0.9f;
    sq_burst(gs, burst, 18, ch->col_r, ch->col_g, ch->col_b);
    gs->sfx_flags |= (SFX_PORTAL | SFX_SHARD);

    g_sq.chapter_idx++;
    if (g_sq.chapter_idx > g_sq.unlocked_ch) g_sq.unlocked_ch = g_sq.chapter_idx;
    if (g_sq.unlocked_ch > STORY_CHAPTER_COUNT) g_sq.unlocked_ch = STORY_CHAPTER_COUNT;
    sq_save();

    g_sq.banner_timer = 5.0f;
    if (g_sq.chapter_idx >= STORY_CHAPTER_COUNT) {
        snprintf(g_sq.banner_title, sizeof(g_sq.banner_title), "BOTH BOOKS COMPLETE!");
        snprintf(g_sq.banner_sub, sizeof(g_sq.banner_sub), "+%d SHARDS  PRESS SELECT FOR JOURNAL", ch->reward_shards);
    } else {
        const char *rn = sq_relic_name(ch->relic_mask);
        snprintf(g_sq.banner_title, sizeof(g_sq.banner_title), "CH.%d COMPLETE! +%d SHARDS", ch->chapter_num, ch->reward_shards);
        if (rn[0]) {
            snprintf(g_sq.banner_sub, sizeof(g_sq.banner_sub), "RELIC: %s", rn);
        } else {
            const StoryChapter *nx = &g_story_chapters[g_sq.chapter_idx];
            snprintf(g_sq.banner_sub, sizeof(g_sq.banner_sub), "NEXT: %s", nx->objective);
        }
    }
}

static void sq_advance_after_beats(GameState *gs, const StoryChapter *ch) {
    if (ch->choice) {
        g_sq.mode = SQ_CHOICE;
        g_sq.choice_sel = 0;
        gs->sfx_flags |= SFX_UI_MOVE;
    } else if (ch->task) {
        g_sq.mode = SQ_TASK;
        g_sq.task_taps = 0;
        g_sq.task_flash = 0.0f;
        gs->sfx_flags |= SFX_UI_OK;
    } else {
        g_sq.mode = SQ_NONE;
        sq_complete_chapter(gs);
    }
}

static void sq_apply_task_sfx(GameState *gs, int kind) {
    if (kind == 1) gs->sfx_flags |= SFX_BOUNCE;
    else if (kind == 2) gs->sfx_flags |= SFX_HIT;
    else if (kind == 3) gs->sfx_flags |= SFX_SHARD;
    else gs->sfx_flags |= SFX_SWITCH;
}

static int sq_count_whispers(void) {
    int c = 0;
    for (int i = 0; i < STORY_WHISPER_COUNT; i++) {
        if (g_sq.whispers_read & (1 << i)) c++;
    }
    return c;
}

static int storyq_update(GameState *gs, const PadSample pads[MAX_PLAYERS], float dt) {
    sq_init_if_needed();
    if (g_sq.banner_timer > 0.0f && g_sq.mode == SQ_NONE && !gs->paused) {
        g_sq.banner_timer -= dt;
    }
    if (g_sq.task_flash > 0.0f) g_sq.task_flash -= dt;

    /* Aggregate edge inputs */
    u32 c_cross = 0, c_circle = 0, c_square = 0, c_tri = 0;
    u32 c_start = 0, c_select = 0, c_up = 0, c_down = 0;
    int p1_select = 0;

    for (int i = 0; i < MAX_PLAYERS; i++) {
        if (!gs->players[i].active) continue;
        c_cross  |= pads[i].cross;
        c_circle |= pads[i].circle;
        c_square |= pads[i].square;
        c_tri    |= pads[i].triangle;
        c_start  |= pads[i].start;
        c_select |= pads[i].select;
        c_up     |= pads[i].up;
        c_down   |= pads[i].down;
        if (i == CHAR_WALKER && pads[i].select) p1_select = 1;
    }

    int cross_e  = c_cross  && !g_sq.prev_cross;
    int circle_e = c_circle && !g_sq.prev_circle;
    int square_e = c_square && !g_sq.prev_square;
    int tri_e    = c_tri    && !g_sq.prev_tri;
    int start_e  = c_start  && !g_sq.prev_start;
    int select_e = p1_select && !g_sq.prev_select;
    int up_e     = c_up     && !g_sq.prev_up;
    int down_e   = c_down   && !g_sq.prev_down;

    g_sq.prev_cross  = c_cross;
    g_sq.prev_circle = c_circle;
    g_sq.prev_square = c_square;
    g_sq.prev_tri    = c_tri;
    g_sq.prev_start  = c_start;
    g_sq.prev_select = c_select;
    g_sq.prev_up     = c_up;
    g_sq.prev_down   = c_down;

    /* Respect Pause, Map, and legacy dialogue overlays */
    if (gs->paused || gs->map_open || gs->dialogue_open) {
        g_sq.nearby_kind = 0;
        return 0;
    }

    /* Active Story Mode */
    if (g_sq.mode != SQ_NONE) {
        gs->time += dt;
        gs->portal_prompt[0] = '\0';
        for (int i = 0; i < MAX_PARTICLES; i++) {
            Particle *pt = &gs->particles[i];
            if (!pt->active) continue;
            pt->life -= dt;
            if (pt->life <= 0.0f) { pt->active = 0; continue; }
            pt->vel.y -= 6.5f * dt;
            pt->pos.x += pt->vel.x * dt;
            pt->pos.y += pt->vel.y * dt;
            pt->pos.z += pt->vel.z * dt;
            pt->a = pt->life / pt->max_life;
        }
        for (int i = 0; i < MAX_POPUPS; i++) {
            FloatPopup *fp = &gs->popups[i];
            if (!fp->active) continue;
            fp->life -= dt;
            if (fp->life <= 0.0f) { fp->active = 0; continue; }
            fp->pos.y += 1.4f * dt;
        }

        if (g_sq.mode == SQ_JOURNAL) {
            if (up_e) {
                g_sq.journal_sel = (g_sq.journal_sel + STORY_CHAPTER_COUNT - 1) % STORY_CHAPTER_COUNT;
                gs->sfx_flags |= SFX_UI_MOVE;
            }
            if (down_e) {
                g_sq.journal_sel = (g_sq.journal_sel + 1) % STORY_CHAPTER_COUNT;
                gs->sfx_flags |= SFX_UI_MOVE;
            }
            if (select_e || circle_e || start_e) {
                g_sq.mode = SQ_NONE;
                gs->sfx_flags |= SFX_UI_MOVE;
            } else if (cross_e) {
                int max_allowed = g_sq.unlocked_ch;
                if (max_allowed >= STORY_CHAPTER_COUNT) max_allowed = STORY_CHAPTER_COUNT - 1;
                if (g_sq.journal_sel <= max_allowed) {
                    const StoryChapter *ch = &g_story_chapters[g_sq.journal_sel];
                    g_sq.mode = SQ_NONE;
                    if (ch->region != gs->current_region) {
                        game_travel_to(gs, ch->region, NULL);
                    } else {
                        gs->sfx_flags |= SFX_UI_OK;
                    }
                } else {
                    gs->sfx_flags |= SFX_UI_MOVE;
                }
            }
            sq_sync_game_prev(gs, pads);
            return 1;
        }

        if (g_sq.mode == SQ_WHISPER) {
            if (cross_e || circle_e || tri_e || start_e) {
                g_sq.mode = SQ_NONE;
                gs->sfx_flags |= SFX_UI_OK;
            }
            sq_sync_game_prev(gs, pads);
            return 1;
        }

        if (g_sq.chapter_idx >= STORY_CHAPTER_COUNT) {
            g_sq.mode = SQ_NONE;
            sq_sync_game_prev(gs, pads);
            return 1;
        }

        const StoryChapter *ch = &g_story_chapters[g_sq.chapter_idx];

        if (g_sq.mode == SQ_BEATS) {
            if (cross_e || start_e) {
                int nx = sq_next_beat(ch, g_sq.beat_idx + 1);
                if (nx >= 0) {
                    g_sq.beat_idx = nx;
                    gs->sfx_flags |= SFX_UI_OK;
                } else {
                    sq_advance_after_beats(gs, ch);
                }
            } else if (circle_e) {
                g_sq.mode = SQ_NONE;
                gs->sfx_flags |= SFX_UI_MOVE;
            }
        } else if (g_sq.mode == SQ_CHOICE && ch->choice) {
            if (up_e || down_e) {
                g_sq.choice_sel ^= 1;
                gs->sfx_flags |= SFX_UI_MOVE;
            } else if (cross_e) {
                const StoryChoice *sc = ch->choice;
                int picked = g_sq.choice_sel + 1;
                if (sc->slot == 1) g_sq.choice_fork = picked;
                else if (sc->slot == 2) g_sq.choice_wolf = picked;
                else if (sc->slot == 3) g_sq.choice_troll = picked;
                sq_grant_shards(gs, picked == 1 ? sc->bonus_a : sc->bonus_b);
                gs->sfx_flags |= SFX_SWITCH;
                g_sq.mode = SQ_CHOICE_REPLY;
            } else if (circle_e) {
                g_sq.mode = SQ_NONE;
                gs->sfx_flags |= SFX_UI_MOVE;
            }
        } else if (g_sq.mode == SQ_CHOICE_REPLY && ch->choice) {
            if (cross_e || start_e) {
                if (ch->task) {
                    g_sq.mode = SQ_TASK;
                    g_sq.task_taps = 0;
                    g_sq.task_flash = 0.0f;
                    gs->sfx_flags |= SFX_UI_OK;
                } else {
                    g_sq.mode = SQ_NONE;
                    sq_complete_chapter(gs);
                }
            } else if (circle_e) {
                g_sq.mode = SQ_NONE;
                gs->sfx_flags |= SFX_UI_MOVE;
            }
        } else if (g_sq.mode == SQ_TASK && ch->task) {
            if (cross_e || square_e) {
                g_sq.task_taps++;
                g_sq.task_flash = 0.25f;
                sq_apply_task_sfx(gs, ch->task->sfx_kind);
                int li = sq_lead_idx(gs);
                Vec3 bp = gs->players[li].pos;
                bp.y += 1.0f;
                sq_burst(gs, bp, 8, ch->col_r, ch->col_g, ch->col_b);
                if (g_sq.task_taps >= ch->task->target_taps) {
                    g_sq.mode = SQ_TASK_DONE;
                    sq_complete_chapter(gs);
                }
            } else if (circle_e) {
                g_sq.mode = SQ_NONE;
                gs->sfx_flags |= SFX_UI_MOVE;
            }
        } else if (g_sq.mode == SQ_TASK_DONE) {
            if (cross_e || circle_e || start_e) {
                g_sq.mode = SQ_NONE;
                gs->sfx_flags |= SFX_UI_OK;
            }
        }

        sq_sync_game_prev(gs, pads);
        return 1;
    }

    /* Free roam: P1 SELECT opens Story Journal */
    if (select_e) {
        g_sq.mode = SQ_JOURNAL;
        g_sq.journal_sel = (g_sq.chapter_idx < STORY_CHAPTER_COUNT)
                           ? g_sq.chapter_idx : (STORY_CHAPTER_COUNT - 1);
        gs->sfx_flags |= SFX_UI_OK;
        sq_sync_game_prev(gs, pads);
        return 1;
    }

    /* Proximity check against active chapter beacon and whispers */
    g_sq.nearby_kind = 0;
    g_sq.nearby_whisper_idx = -1;

    float best_ch = 4.6f;
    if (g_sq.chapter_idx < STORY_CHAPTER_COUNT) {
        const StoryChapter *ch = &g_story_chapters[g_sq.chapter_idx];
        if (ch->region == gs->current_region) {
            for (int i = 0; i < MAX_PLAYERS; i++) {
                if (!gs->players[i].active) continue;
                float d = sq_dist2d(gs->players[i].pos.x, gs->players[i].pos.z, ch->wx, ch->wz);
                if (d < best_ch) {
                    best_ch = d;
                    g_sq.nearby_kind = 1;
                }
            }
        }
    }

    if (g_sq.nearby_kind == 0) {
        float best_w = 3.8f;
        for (int w = 0; w < STORY_WHISPER_COUNT; w++) {
            if (g_story_whispers[w].region != gs->current_region) continue;
            float wx, wz;
            sq_whisper_pos(w, &wx, &wz);
            for (int i = 0; i < MAX_PLAYERS; i++) {
                if (!gs->players[i].active) continue;
                float d = sq_dist2d(gs->players[i].pos.x, gs->players[i].pos.z, wx, wz);
                if (d < best_w) {
                    best_w = d;
                    g_sq.nearby_kind = 2;
                    g_sq.nearby_whisper_idx = w;
                }
            }
        }
    }

    /* Start active chapter or whisper on TRIANGLE */
    if (tri_e && g_sq.nearby_kind == 1 && g_sq.chapter_idx < STORY_CHAPTER_COUNT) {
        const StoryChapter *ch = &g_story_chapters[g_sq.chapter_idx];
        int first = sq_next_beat(ch, 0);
        if (first >= 0) {
            g_sq.mode = SQ_BEATS;
            g_sq.beat_idx = first;
        } else {
            sq_advance_after_beats(gs, ch);
        }
        gs->sfx_flags |= SFX_UI_OK;
        sq_sync_game_prev(gs, pads);
        return 1;
    }

    if (tri_e && g_sq.nearby_kind == 2 && g_sq.nearby_whisper_idx >= 0) {
        int idx = g_sq.nearby_whisper_idx;
        int first_read = !(g_sq.whispers_read & (1 << idx));
        g_sq.whispers_read |= (1 << idx);
        g_sq.whisper_idx = idx;
        g_sq.mode = SQ_WHISPER;
        if (first_read) {
            sq_grant_shards(gs, 5);
            sq_save();
        }
        gs->sfx_flags |= SFX_UI_OK;
        sq_sync_game_prev(gs, pads);
        return 1;
    }

    return 0;
}

static void sq_draw_prop(float x, float gy, float z, float t, int kind,
                         float r, float g, float b) {
    float bob = sinf(t * 2.8f) * 0.22f;
    float base = gy + 2.35f + bob;
    if (kind == 0) {
        /* Glowing Midnight Map scroll / Home Lantern */
        draw_box_c(x, base, z, 1.35f, 0.34f, 0.65f, 0.96f, 0.90f, 0.70f, 1.0f);
        draw_box_c(x, base, z, 0.24f, 0.38f, 0.72f, 0.20f, 0.78f, 0.42f, 1.0f);
        draw_box_c(x - 0.70f, base, z, 0.16f, 0.44f, 0.72f, 0.98f, 0.80f, 0.24f, 1.0f);
        draw_box_c(x + 0.70f, base, z, 0.16f, 0.44f, 0.72f, 0.98f, 0.80f, 0.24f, 1.0f);
    } else if (kind == 1) {
        /* Giant Gem-Beetle */
        float flap = sinf(t * 8.0f) * 0.22f;
        draw_box_c(x, gy + 0.95f + bob * 0.4f, z, 1.45f, 0.78f, 1.75f, 0.14f, 0.62f, 0.56f, 1.0f);
        draw_box_c(x - 1.10f, gy + 1.15f + flap, z, 1.05f, 0.14f, 1.25f, 0.24f, 0.86f, 1.00f, 0.88f);
        draw_box_c(x + 1.10f, gy + 1.15f + flap, z, 1.05f, 0.14f, 1.25f, 0.24f, 0.86f, 1.00f, 0.88f);
        draw_box_c(x, gy + 1.45f + bob * 0.4f, z + 0.75f, 0.50f, 0.42f, 0.50f, 0.98f, 0.88f, 0.28f, 1.0f);
    } else if (kind == 2) {
        /* Briar-Wolf & floating Silver Feather */
        draw_box_c(x, gy + 0.72f, z, 0.95f, 0.82f, 1.75f, 0.26f, 0.34f, 0.28f, 1.0f);
        draw_box_c(x, gy + 1.22f, z + 0.82f, 0.70f, 0.62f, 0.72f, 0.32f, 0.40f, 0.34f, 1.0f);
        draw_box_c(x, base + 0.35f, z, 0.24f, 1.10f, 0.42f, 0.90f, 0.96f, 1.00f, 0.96f);
    } else if (kind == 3) {
        /* Great Shell-Voyager Sea Turtle */
        draw_box_c(x, gy + 0.72f, z, 2.75f, 1.15f, 3.30f, 0.20f, 0.48f, 0.38f, 1.0f);
        draw_box_c(x, gy + 1.40f, z, 1.95f, 0.52f, 2.35f, 0.28f, 0.58f, 0.42f, 1.0f);
        draw_box_c(x, gy + 1.95f, z, 0.65f, 0.65f, 0.65f, 1.00f, 0.86f, 0.34f, 1.0f);
        draw_box_c(x, gy + 0.62f, z + 1.85f, 0.92f, 0.68f, 0.95f, 0.34f, 0.56f, 0.42f, 1.0f);
    } else if (kind == 4) {
        /* Frozen Forge / Harvester glow brazier */
        draw_box_c(x, gy + 0.80f, z, 1.65f, 1.60f, 1.65f, 0.26f, 0.28f, 0.34f, 1.0f);
        draw_box_c(x, gy + 1.85f + bob * 0.5f, z, 1.00f, 0.95f, 1.00f, 1.00f, 0.54f, 0.16f, 0.95f);
        draw_box_c(x, gy + 2.45f + bob, z, 0.52f, 0.62f, 0.52f, 1.00f, 0.90f, 0.30f, 0.95f);
    } else if (kind == 5) {
        /* Ice Pool Skipping Stone */
        draw_ring_3d(x, gy + 0.12f, z, 1.15f, 1.85f, 0.52f, 0.88f, 1.00f, 0.80f);
        draw_box_c(x, gy + 1.35f + bob, z, 1.45f, 0.34f, 1.45f, 0.72f, 0.88f, 1.00f, 1.0f);
    } else {
        /* Singing Stone / Whispering Pillar */
        draw_box_c(x, gy + 1.35f, z, 0.95f, 2.70f, 0.95f, 0.36f, 0.42f, 0.48f, 1.0f);
        draw_box_c(x, base + 0.6f, z, 0.62f, 0.82f, 0.62f, r, g, b, 0.96f);
    }

    /* Orbiting sparkle diamond */
    float ox = x + cosf(t * 2.2f) * 1.45f;
    float oz = z + sinf(t * 2.2f) * 1.45f;
    draw_box_c(ox, base + 0.25f, oz, 0.26f, 0.26f, 0.26f, 1.0f, 0.96f, 0.54f, 0.92f);
}

static void storyq_draw_world(const GameState *gs) {
    sq_init_if_needed();
    float t = gs->time;

    /* 1. Active Chapter Beacon & Prop */
    if (g_sq.chapter_idx < STORY_CHAPTER_COUNT) {
        const StoryChapter *ch = &g_story_chapters[g_sq.chapter_idx];
        if (ch->region == gs->current_region) {
            float gy = world_ground_height(ch->wx, ch->wz, NULL, NULL);
            float pulse = 0.78f + 0.22f * sinf(t * 3.6f);
            draw_ring_3d(ch->wx, gy + 0.08f, ch->wz, 1.45f, 2.45f * pulse,
                         ch->col_r, ch->col_g, ch->col_b, 0.82f);
            draw_ring_3d(ch->wx, gy + 0.10f, ch->wz, 0.0f, 1.40f,
                         ch->col_r, ch->col_g, ch->col_b, 0.24f);
            sq_draw_prop(ch->wx, gy, ch->wz, t, ch->prop_kind, ch->col_r, ch->col_g, ch->col_b);
            /* Soft skyward beam so it reads clearly across 60x60 */
            draw_box_c(ch->wx, gy + 4.8f, ch->wz, 0.55f, 8.6f, 0.55f,
                       ch->col_r, ch->col_g, ch->col_b, 0.15f * pulse);
        }
    }

    /* 2. Region Companion Whispers */
    for (int i = 0; i < STORY_WHISPER_COUNT; i++) {
        if (g_story_whispers[i].region != gs->current_region) continue;
        float wx, wz;
        sq_whisper_pos(i, &wx, &wz);
        float gy = world_ground_height(wx, wz, NULL, NULL);
        int read = (g_sq.whispers_read & (1 << i)) != 0;
        float r = read ? 0.36f : 0.44f;
        float g = read ? 0.70f : 0.94f;
        float b = read ? 0.62f : 1.00f;
        float bob = sinf(t * 2.5f + (float)i) * 0.16f;
        draw_ring_3d(wx, gy + 0.07f, wz, 0.70f, 1.15f, r, g, b, read ? 0.35f : 0.72f);
        draw_box_c(wx, gy + 1.25f + bob, wz, 0.46f, 0.46f, 0.46f, r, g, b, 0.92f);
    }
}

static void storyq_draw_hud(const GameState *gs, const MATRIX *mvp) {
    sq_init_if_needed();
    char buf[160];

    /* 1. Gold beacon & cyan whisper dots on the existing top-right mini-radar */
    {
        float rx = 740.0f, ry = 66.0f, rw = 90.0f, rh = 90.0f;
        float cx = rx + rw * 0.5f, cy = ry + rh * 0.5f;
        float scale = 39.0f / WORLD_HALF_SIZE;
        for (int i = 0; i < STORY_WHISPER_COUNT; i++) {
            if (g_story_whispers[i].region != gs->current_region) continue;
            if (g_sq.whispers_read & (1 << i)) continue;
            float wx, wz;
            sq_whisper_pos(i, &wx, &wz);
            draw_rect2d(cx + wx * scale - 2.0f, cy + wz * scale - 2.0f,
                        4.0f, 4.0f, 0.48f, 0.94f, 1.0f, 0.95f);
        }
        if (g_sq.chapter_idx < STORY_CHAPTER_COUNT) {
            const StoryChapter *ch = &g_story_chapters[g_sq.chapter_idx];
            if (ch->region == gs->current_region) {
                float sz = 6.0f + sinf(gs->time * 6.0f) * 1.4f;
                draw_rect2d(cx + ch->wx * scale - sz * 0.5f, cy + ch->wz * scale - sz * 0.5f,
                            sz, sz, 1.0f, 0.90f, 0.28f, 1.0f);
            }
        }
    }

    /* 2. Top-Left Story Tracker & Relic Badges (clears the centered region banner!) */
    if (!gs->paused && !gs->map_open) {
        draw_rect2d(18.0f, 66.0f, 206.0f, 54.0f, 0.04f, 0.11f, 0.16f, 0.84f);
        draw_rect2d(18.0f, 66.0f, 206.0f, 3.0f, 1.0f, 0.86f, 0.30f, 0.96f);

        if (g_sq.chapter_idx < STORY_CHAPTER_COUNT) {
            const StoryChapter *ch = &g_story_chapters[g_sq.chapter_idx];
            snprintf(buf, sizeof(buf), "CH.%d/12 B%d", ch->chapter_num, ch->book_num);
            draw_text2d(26.0f, 74.0f, 1.20f, 1.0f, 0.88f, 0.34f, 1.0f, buf);
            draw_text_wrapped(26.0f, 90.0f, 1.05f, 28, 0.92f, 0.97f, 0.95f, 0.98f, ch->objective);
        } else {
            draw_text2d(26.0f, 74.0f, 1.20f, 0.36f, 0.98f, 0.72f, 1.0f, "STORY DONE 12/12");
            draw_text2d(26.0f, 92.0f, 1.05f, 0.90f, 0.96f, 0.94f, 0.95f, "SELECT: JOURNAL");
        }

        /* 4 Tiny Relic Status Squares: Map, Feather, Gold Stone, Helmet */
        for (int r = 0; r < 4; r++) {
            int got = (g_sq.relics & (1 << r)) != 0;
            float cr = (r == 0) ? 0.34f : (r == 1 ? 0.88f : (r == 2 ? 1.0f : 1.0f));
            float cg = (r == 0) ? 0.96f : (r == 1 ? 0.96f : (r == 2 ? 0.86f : 0.60f));
            float cb = (r == 0) ? 0.72f : (r == 1 ? 1.0f  : (r == 2 ? 0.28f : 0.24f));
            float px = 160.0f + r * 14.0f;
            draw_rect2d(px, 73.0f, 10.0f, 10.0f,
                        got ? cr : 0.16f, got ? cg : 0.22f, got ? cb : 0.26f, got ? 1.0f : 0.75f);
        }
    }

    /* 3. Floating '!' Beacon Tag in 3D screen space */
    if (g_sq.mode == SQ_NONE && !gs->paused && !gs->map_open &&
        g_sq.chapter_idx < STORY_CHAPTER_COUNT) {
        const StoryChapter *ch = &g_story_chapters[g_sq.chapter_idx];
        if (ch->region == gs->current_region) {
            float gy = world_ground_height(ch->wx, ch->wz, NULL, NULL);
            Vec3 tagp = { ch->wx, gy + 4.4f + sinf(gs->time * 3.5f) * 0.25f, ch->wz };
            float sx, sy;
            if (project_to_2d(tagp, mvp, &sx, &sy) &&
                sx > 24.0f && sx < 824.0f && sy > 60.0f && sy < 440.0f) {
                draw_rect2d(sx - 10.0f, sy - 12.0f, 20.0f, 20.0f, 1.0f, 0.86f, 0.28f, 0.94f);
                draw_text2d(sx - 4.0f, sy - 8.0f, 1.9f, 0.08f, 0.10f, 0.12f, 1.0f, "!");
            }
        }
    }

    /* 4. Chapter Start / Completion Banner */
    if (g_sq.banner_timer > 0.0f && g_sq.mode == SQ_NONE && !gs->paused && !gs->map_open) {
        float a = (g_sq.banner_timer < 0.8f) ? (g_sq.banner_timer / 0.8f) : 1.0f;
        float tw1 = (float)strlen(g_sq.banner_title) * 6.0f * 1.45f;
        float tw2 = (float)strlen(g_sq.banner_sub) * 6.0f * 1.18f;
        draw_rect2d(226.0f, 102.0f, 396.0f, 44.0f, 0.04f, 0.13f, 0.18f, 0.88f * a);
        draw_rect2d(226.0f, 102.0f, 396.0f, 3.0f, 1.0f, 0.88f, 0.30f, 0.98f * a);
        draw_text2d(424.0f - tw1 * 0.5f, 111.0f, 1.45f, 1.0f, 0.90f, 0.36f, a, g_sq.banner_title);
        draw_text2d(424.0f - tw2 * 0.5f, 129.0f, 1.18f, 0.84f, 0.97f, 0.94f, a, g_sq.banner_sub);
    }

    /* 5. Interact Prompt when standing by a Beacon or Whisper */
    if (g_sq.mode == SQ_NONE && !gs->paused && !gs->map_open && !gs->dialogue_open && g_sq.nearby_kind) {
        if (g_sq.nearby_kind == 1 && g_sq.chapter_idx < STORY_CHAPTER_COUNT) {
            const StoryChapter *ch = &g_story_chapters[g_sq.chapter_idx];
            snprintf(buf, sizeof(buf), "TRI: CH.%d - %s", ch->chapter_num, ch->title);
        } else if (g_sq.nearby_kind == 2 && g_sq.nearby_whisper_idx >= 0) {
            const StoryWhisper *w = &g_story_whispers[g_sq.nearby_whisper_idx];
            snprintf(buf, sizeof(buf), "TRI: %s (%s)", w->label, w->speaker);
        } else {
            buf[0] = '\0';
        }
        if (buf[0]) {
            float pw = (float)strlen(buf) * 6.0f * 1.40f;
            float bx = 424.0f - (pw + 34.0f) * 0.5f;
            draw_rect2d(bx, 404.0f, pw + 34.0f, 26.0f, 0.05f, 0.16f, 0.22f, 0.92f);
            draw_rect2d(bx, 404.0f, pw + 34.0f, 3.0f, 1.0f, 0.86f, 0.30f, 1.0f);
            draw_text2d(bx + 17.0f, 412.0f, 1.40f, 1.0f, 0.96f, 0.72f, 1.0f, buf);
        }
    }

    /* 6. Active Story Overlays */
    if (g_sq.mode == SQ_BEATS || g_sq.mode == SQ_CHOICE_REPLY ||
        g_sq.mode == SQ_TASK_DONE || g_sq.mode == SQ_WHISPER) {
        const char *hdr = "";
        const char *spk = "";
        const char *txt = "";
        const char *hint = "X: NEXT   O: CLOSE";
        char hdr_buf[96];

        if (g_sq.mode == SQ_WHISPER) {
            const StoryWhisper *w = &g_story_whispers[g_sq.whisper_idx];
            snprintf(hdr_buf, sizeof(hdr_buf), "SIDE WHISPER - %s", w->label);
            hdr = hdr_buf; spk = w->speaker; txt = w->text;
            hint = "X/O: CLOSE";
        } else {
            const StoryChapter *ch = &g_story_chapters[g_sq.chapter_idx < STORY_CHAPTER_COUNT ? g_sq.chapter_idx : (STORY_CHAPTER_COUNT - 1)];
            if (g_sq.mode == SQ_TASK_DONE) {
                const StoryChapter *done_ch = &g_story_chapters[g_sq.chapter_idx > 0 ? g_sq.chapter_idx - 1 : 0];
                snprintf(hdr_buf, sizeof(hdr_buf), "CHAPTER %d COMPLETE!", done_ch->chapter_num);
                hdr = hdr_buf;
                spk = done_ch->task ? done_ch->task->complete_speaker : "NARRATOR";
                txt = done_ch->task ? done_ch->task->complete_text : "Well done!";
                hint = "X: CONTINUE";
            } else if (g_sq.mode == SQ_CHOICE_REPLY && ch->choice) {
                int p = (ch->choice->slot == 1) ? g_sq.choice_fork
                      : (ch->choice->slot == 2) ? g_sq.choice_wolf : g_sq.choice_troll;
                snprintf(hdr_buf, sizeof(hdr_buf), "%s  CH.%d: %s", ch->book_title, ch->chapter_num, ch->title);
                hdr = hdr_buf;
                spk = (p == 2) ? ch->choice->reply_b_speaker : ch->choice->reply_a_speaker;
                txt = (p == 2) ? ch->choice->reply_b_text    : ch->choice->reply_a_text;
                hint = ch->task ? "X: START TASK" : "X: FINISH CHAPTER";
            } else {
                const StoryBeat *b = &ch->beats[g_sq.beat_idx];
                snprintf(hdr_buf, sizeof(hdr_buf), "%s  CH.%d/12: %s", ch->book_title, ch->chapter_num, ch->title);
                hdr = hdr_buf; spk = b->speaker; txt = b->text;
            }
        }

        draw_rect2d(36.0f, 308.0f, 776.0f, 156.0f, 0.04f, 0.13f, 0.18f, 0.95f);
        draw_rect2d(36.0f, 308.0f, 776.0f, 4.0f, 1.0f, 0.84f, 0.28f, 1.0f);
        draw_text2d(54.0f, 318.0f, 1.25f, 0.62f, 0.94f, 0.84f, 0.96f, hdr);
        draw_text2d(54.0f, 338.0f, 1.85f, 1.0f, 0.86f, 0.34f, 1.0f, spk);
        draw_text_wrapped(54.0f, 366.0f, 1.55f, 68, 0.95f, 0.98f, 0.96f, 1.0f, txt);
        draw_text2d(610.0f, 444.0f, 1.25f, 0.72f, 0.96f, 0.86f, 0.98f, hint);
    } else if (g_sq.mode == SQ_CHOICE && g_sq.chapter_idx < STORY_CHAPTER_COUNT) {
        const StoryChapter *ch = &g_story_chapters[g_sq.chapter_idx];
        const StoryChoice *sc = ch->choice;
        if (sc) {
            draw_rect2d(0.0f, 0.0f, 848.0f, 512.0f, 0.02f, 0.06f, 0.09f, 0.44f);
            draw_rect2d(68.0f, 214.0f, 712.0f, 232.0f, 0.04f, 0.13f, 0.18f, 0.96f);
            draw_rect2d(68.0f, 214.0f, 712.0f, 5.0f, 0.36f, 0.96f, 0.84f, 1.0f);
            draw_text2d(92.0f, 232.0f, 1.55f, 1.0f, 0.86f, 0.34f, 1.0f, "STORY CHOICE");
            draw_text_wrapped(92.0f, 258.0f, 1.48f, 64, 0.95f, 0.98f, 0.96f, 1.0f, sc->prompt);

            for (int k = 0; k < 2; k++) {
                float oy = 312.0f + k * 48.0f;
                int sel = (g_sq.choice_sel == k);
                if (sel) draw_rect2d(88.0f, oy - 7.0f, 672.0f, 36.0f, 0.14f, 0.44f, 0.38f, 0.95f);
                else     draw_rect2d(88.0f, oy - 7.0f, 672.0f, 36.0f, 0.08f, 0.18f, 0.24f, 0.85f);
                snprintf(buf, sizeof(buf), "%c) %s", k == 0 ? 'A' : 'B', k == 0 ? sc->opt_a : sc->opt_b);
                draw_text2d(106.0f, oy + 4.0f, 1.42f, sel ? 1.0f : 0.78f, sel ? 0.96f : 0.88f, sel ? 0.48f : 0.88f, 1.0f, buf);
            }
            draw_text2d(262.0f, 418.0f, 1.30f, 0.76f, 0.94f, 0.90f, 1.0f, "UP/DN: PICK   X: CHOOSE   O: BACK");
        }
    } else if (g_sq.mode == SQ_TASK && g_sq.chapter_idx < STORY_CHAPTER_COUNT) {
        const StoryChapter *ch = &g_story_chapters[g_sq.chapter_idx];
        const StoryTask *tk = ch->task;
        if (tk) {
            float flash = g_sq.task_flash > 0.0f ? 0.25f : 0.0f;
            draw_rect2d(0.0f, 0.0f, 848.0f, 512.0f, 0.02f, 0.06f, 0.09f, 0.40f);
            draw_rect2d(114.0f, 256.0f, 620.0f, 184.0f, 0.04f + flash, 0.13f + flash, 0.18f, 0.96f);
            draw_rect2d(114.0f, 256.0f, 620.0f, 5.0f, ch->col_r, ch->col_g, ch->col_b, 1.0f);
            draw_text2d(140.0f, 274.0f, 1.45f, 1.0f, 0.88f, 0.34f, 1.0f, "INTERACTIVE MOMENT");
            draw_text_wrapped(140.0f, 298.0f, 1.42f, 54, 0.95f, 0.98f, 0.96f, 1.0f, tk->prompt);

            /* Progress segments */
            float bar_w = 540.0f / (float)tk->target_taps;
            for (int t_i = 0; t_i < tk->target_taps; t_i++) {
                int filled = (t_i < g_sq.task_taps);
                draw_rect2d(154.0f + t_i * bar_w, 344.0f, bar_w - 8.0f, 22.0f,
                            filled ? ch->col_r : 0.12f,
                            filled ? ch->col_g : 0.20f,
                            filled ? ch->col_b : 0.24f, 0.96f);
            }
            snprintf(buf, sizeof(buf), "PRESS X OR SQ: %s  (%d/%d)", tk->button_label, g_sq.task_taps, tk->target_taps);
            float bw = (float)strlen(buf) * 6.0f * 1.50f;
            draw_rect2d(184.0f, 382.0f, 480.0f, 34.0f, 0.14f, 0.44f, 0.38f, 0.95f);
            draw_text2d(424.0f - bw * 0.5f, 392.0f, 1.50f, 1.0f, 0.96f, 0.52f, 1.0f, buf);
        }
    } else if (g_sq.mode == SQ_JOURNAL) {
        draw_rect2d(0.0f, 0.0f, 848.0f, 512.0f, 0.02f, 0.05f, 0.09f, 0.65f);
        draw_rect2d(44.0f, 64.0f, 760.0f, 398.0f, 0.04f, 0.12f, 0.17f, 0.96f);
        draw_rect2d(44.0f, 64.0f, 760.0f, 5.0f, 1.0f, 0.86f, 0.30f, 1.0f);
        draw_text2d(66.0f, 80.0f, 2.0f, 1.0f, 0.88f, 0.36f, 1.0f, "STORY JOURNAL");
        snprintf(buf, sizeof(buf), "CHAPTERS %d/12   WHISPERS %d/10",
                 g_sq.chapter_idx, sq_count_whispers());
        draw_text2d(430.0f, 84.0f, 1.30f, 0.68f, 0.96f, 0.86f, 1.0f, buf);

        /* Left list */
        for (int i = 0; i < STORY_CHAPTER_COUNT; i++) {
            const StoryChapter *c = &g_story_chapters[i];
            float ry = 114.0f + (float)i * 25.0f;
            int sel = (i == g_sq.journal_sel);
            int done = (i < g_sq.chapter_idx);
            int cur = (i == g_sq.chapter_idx);
            if (sel) draw_rect2d(60.0f, ry - 4.0f, 310.0f, 22.0f, 0.14f, 0.44f, 0.38f, 0.92f);
            snprintf(buf, sizeof(buf), "%s %d. %s",
                     done ? "[+]" : (cur ? "[>]" : "[ ]"), c->chapter_num, c->title);
            draw_text2d(68.0f, ry, 1.08f,
                        sel ? 1.0f : (done ? 0.56f : (cur ? 1.0f : 0.60f)),
                        sel ? 0.96f : (done ? 0.96f : (cur ? 0.90f : 0.72f)),
                        sel ? 0.48f : (done ? 0.74f : (cur ? 0.42f : 0.76f)), 1.0f, buf);
        }

        /* Right details pane */
        {
            const StoryChapter *c = &g_story_chapters[g_sq.journal_sel];
            int unlocked = (g_sq.journal_sel <= g_sq.unlocked_ch);
            draw_rect2d(386.0f, 110.0f, 398.0f, 298.0f, 0.06f, 0.16f, 0.22f, 0.92f);
            draw_text2d(402.0f, 122.0f, 1.25f, 0.64f, 0.92f, 0.86f, 1.0f, c->book_title);
            draw_text2d(402.0f, 142.0f, 1.55f, 1.0f, 0.88f, 0.36f, 1.0f, c->title);
            snprintf(buf, sizeof(buf), "REGION: %s", world_region_name(c->region));
            draw_text2d(402.0f, 168.0f, 1.15f, 0.78f, 0.96f, 0.92f, 1.0f, buf);

            if (unlocked && c->beat_count > 0) {
                draw_text_wrapped(402.0f, 194.0f, 1.26f, 40, 0.94f, 0.97f, 0.95f, 1.0f, c->beats[0].text);
            } else {
                draw_text_wrapped(402.0f, 194.0f, 1.26f, 40, 0.72f, 0.80f, 0.84f, 1.0f,
                                  "Complete earlier chapters to unlock this part of the story!");
            }

            /* Choice memory */
            const char *fstr = (g_sq.choice_fork == 1) ? "HIGH PATH"
                             : (g_sq.choice_fork == 2 ? "ROOT TUNNEL" : "UNDECIDED");
            const char *wstr = (g_sq.choice_wolf == 1) ? "MOSS-CHIME"
                             : (g_sq.choice_wolf == 2 ? "SNACK SHARE" : "UNDECIDED");
            snprintf(buf, sizeof(buf), "FORK: %s", fstr);
            draw_text2d(402.0f, 304.0f, 1.15f, 0.86f, 0.94f, 0.70f, 1.0f, buf);
            snprintf(buf, sizeof(buf), "WOLF: %s", wstr);
            draw_text2d(402.0f, 322.0f, 1.15f, 0.86f, 0.94f, 0.70f, 1.0f, buf);

            /* Relics row */
            draw_text2d(402.0f, 348.0f, 1.15f, 1.0f, 0.88f, 0.34f, 1.0f, "RELICS:");
            static const char *rlab[4] = { "MAP", "FEATHER", "GOLD", "HELMET" };
            for (int r = 0; r < 4; r++) {
                int got = (g_sq.relics & (1 << r)) != 0;
                draw_text2d(402.0f + r * 92.0f, 368.0f, 1.10f,
                            got ? 0.38f : 0.42f, got ? 0.98f : 0.50f, got ? 0.72f : 0.56f,
                            1.0f, rlab[r]);
            }
        }

        draw_text2d(150.0f, 432.0f, 1.35f, 0.96f, 0.92f, 0.66f, 1.0f,
                    "UP/DN: BROWSE   X: GO TO REGION   O/SELECT: CLOSE");
    }
}

#endif
