#include "game.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

static float clampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static float dist2d(float ax, float az, float bx, float bz) {
    float dx = ax - bx, dz = az - bz;
    return sqrtf(dx * dx + dz * dz);
}

static float frand01(void) {
    return (float)(rand() & 0x7FFF) / 32767.0f;
}

void game_spawn_particle(GameState *gs, Vec3 pos, Vec3 vel,
                         float r, float g, float b, float size, float life) {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        Particle *pt = &gs->particles[i];
        if (!pt->active) {
            pt->active = 1;
            pt->pos = pos;
            pt->vel = vel;
            pt->r = r; pt->g = g; pt->b = b; pt->a = 1.0f;
            pt->size = size;
            pt->life = life;
            pt->max_life = life;
            return;
        }
    }
}

void game_spawn_popup(GameState *gs, Vec3 pos, int value, int is_shard,
                      float r, float g, float b) {
    for (int i = 0; i < MAX_POPUPS; i++) {
        FloatPopup *fp = &gs->popups[i];
        if (!fp->active) {
            fp->active = 1;
            fp->pos = pos;
            fp->value = value;
            fp->is_shard = is_shard;
            fp->r = r; fp->g = g; fp->b = b;
            fp->life = 0.95f;
            fp->max_life = 0.95f;
            return;
        }
    }
}

static void burst_sparks(GameState *gs, Vec3 center, int count, float r, float g, float b) {
    for (int i = 0; i < count; i++) {
        float ang = frand01() * 6.28318f;
        float spd = 1.2f + frand01() * 3.0f;
        Vec3 v = { cosf(ang) * spd, 2.0f + frand01() * 3.5f, sinf(ang) * spd };
        game_spawn_particle(gs, center, v, r, g, b,
                            0.14f + frand01() * 0.12f, 0.45f + frand01() * 0.35f);
    }
}

static void setup_player_slot(Player *p, int slot) {
    memset(p, 0, sizeof(*p));
    p->controller_idx = slot;
    p->id = (CharacterId)slot;
    p->grounded = 1;

    if (slot == CHAR_WALKER) {
        p->active = 1; p->is_ai = 0;
        p->max_hp = 12; p->hp = 12;
        p->pos = (Vec3){ -1.4f, 0.1f, -3.5f };
        p->ring_r = 0.22f; p->ring_g = 0.92f; p->ring_b = 1.0f;
    } else if (slot == CHAR_ROBERT) {
        p->active = 0; p->is_ai = 0;
        p->max_hp = 12; p->hp = 12;
        p->pos = (Vec3){ 1.2f, 0.1f, -3.2f };
        p->ring_r = 1.0f; p->ring_g = 0.84f; p->ring_b = 0.22f;
    } else if (slot == CHAR_BUTTERCUP) {
        p->active = 0; p->is_ai = 1;
        p->max_hp = 14; p->hp = 14;
        p->pos = (Vec3){ -0.4f, 0.1f, -2.0f };
        p->ring_r = 1.0f; p->ring_g = 0.46f; p->ring_b = 0.72f;
    } else {
        p->active = 0; p->is_ai = 1;
        p->max_hp = 16; p->hp = 16;
        p->pos = (Vec3){ 2.6f, 0.1f, -5.0f };
        p->ring_r = 0.28f; p->ring_g = 0.98f; p->ring_b = 0.48f;
    }
}

static void spawn_critter(Critter *c, float x, float z) {
    memset(c, 0, sizeof(*c));
    c->active = 1;
    c->home = (Vec3){ x, world_ground_height(x, z, NULL, NULL), z };
    c->pos = c->home;
    c->max_hp = 55;
    c->hp = 55;
    c->hop_phase = frand01() * 6.28f;
}

static void populate_region_critters(GameState *gs, int region) {
    static const float spots[NUM_REGIONS][12][2] = {
        /* 0: Moss Pool */
        { {-6,-1}, {6,-1}, {-12,4}, {12,4}, {-14,-10}, {14,-10},
          {-12,16}, {12,16}, {7,-11}, {-9,12}, {18,2}, {-18,2} },
        /* 1: Chiming Streams */
        { {-5,-6}, {5,-6}, {-5,7}, {5,7}, {-18,-8}, {-18,8},
          {18,-8}, {18,8}, {0,-16}, {0,16}, {-18,-18}, {18,18} },
        /* 2: Crystal Forest */
        { {-9,-2}, {9,-2}, {-9,8}, {9,8}, {0,11}, {0,-14},
          {-16,-10}, {16,-10}, {-16,12}, {16,12}, {-8,-16}, {8,-16} },
        /* 3: Turtle Coast */
        { {-7,-2}, {7,-2}, {-10,6}, {10,6}, {0,8}, {0,-10},
          {-20,4}, {20,4}, {-6,-14}, {6,-14}, {12,10}, {-16,10} },
        /* 4: Frontier Farmstead */
        { {-7,-2}, {7,-2}, {-7,8}, {7,8}, {0,14}, {0,-14},
          {-18,4}, {18,-2}, {-4,-20}, {10,-20}, {-16,16}, {6,18} }
    };
    memset(gs->critters, 0, sizeof(gs->critters));
    int r = (region >= 0 && region < NUM_REGIONS) ? region : 0;
    for (int i = 0; i < 12 && i < MAX_CRITTERS; i++) {
        spawn_critter(&gs->critters[i], spots[r][i][0], spots[r][i][1]);
    }
}

static void place_party_at_spawn(GameState *gs, Vec3 spawn) {
    static const float off[MAX_PLAYERS][2] = {
        {  0.0f,  0.0f },
        {  1.5f,  0.5f },
        { -1.4f,  0.9f },
        {  2.3f, -1.8f }
    };
    for (int i = 0; i < MAX_PLAYERS; i++) {
        Player *p = &gs->players[i];
        p->pos.x = spawn.x + off[i][0];
        p->pos.z = spawn.z + off[i][1];
        world_resolve_bounds(&p->pos, NULL);
        p->pos.y = world_ground_height(p->pos.x, p->pos.z, NULL, NULL) + 0.05f;
        p->vel = (Vec3){ 0.0f, 0.0f, 0.0f };
        p->grounded = 1;
        p->revive_state = 0;
        p->invuln_timer = 1.2f;
    }
    gs->cam_target = (Vec3){ spawn.x, spawn.y + 1.1f, spawn.z };
    gs->cam_pos    = (Vec3){ spawn.x, spawn.y + 9.6f, spawn.z + 15.6f };
}

void game_travel_to(GameState *gs, int region, const Vec3 *opt_spawn) {
    if (region < 0) region = 0;
    if (region >= NUM_REGIONS) region = NUM_REGIONS - 1;

    gs->current_region = region;
    gs->selected_region = region;
    world_set_region(region);

    Vec3 spawn;
    if (opt_spawn) spawn = *opt_spawn;
    else world_get_region_spawn(region, &spawn);

    place_party_at_spawn(gs, spawn);

    for (int i = 0; i < MAX_PLAYERS; i++) {
        Player *p = &gs->players[i];
        if (p->hp < p->max_hp) {
            p->hp += 3;
            if (p->hp > p->max_hp) p->hp = p->max_hp;
        }
    }

    memset(gs->bolts, 0, sizeof(gs->bolts));
    memset(gs->particles, 0, sizeof(gs->particles));
    memset(gs->popups, 0, sizeof(gs->popups));
    memset(gs->pads, 0, sizeof(gs->pads));

    gs->switch_pressed = 0;
    gs->door_unlocked = 1;
    gs->portal_cooldown = 1.6f;
    gs->region_banner_timer = 3.2f;
    gs->portal_prompt[0] = '\0';
    gs->sfx_flags |= SFX_PORTAL;

    populate_region_critters(gs, region);
    burst_sparks(gs, (Vec3){ spawn.x, spawn.y + 0.8f, spawn.z }, 22, 0.28f, 0.96f, 0.86f);
}

void game_init(GameState *gs) {
    memset(gs, 0, sizeof(*gs));
    story_load(gs);

    for (int i = 0; i < MAX_PLAYERS; i++) {
        setup_player_slot(&gs->players[i], i);
    }

    gs->current_region = REGION_MOSS_POOL;
    gs->selected_region = REGION_MOSS_POOL;
    gs->door_unlocked = 1;
    gs->region_banner_timer = 3.6f;
    world_set_region(REGION_MOSS_POOL);
    populate_region_critters(gs, REGION_MOSS_POOL);

    gs->cam_target = (Vec3){ -0.4f, 1.2f, -3.2f };
    gs->cam_pos    = (Vec3){ -0.4f, 10.0f, 12.6f };
}

static void damage_critter(GameState *gs, Critter *c, Player *attacker, int dmg, float kx, float kz) {
    if (!c->active) return;
    c->hp -= dmg;
    c->hit_flash = 0.20f;
    c->vel.x += kx;
    c->vel.z += kz;
    c->vel.y = 3.6f;

    Vec3 pop = { c->pos.x, c->pos.y + 1.15f, c->pos.z };
    game_spawn_popup(gs, pop, dmg, 0, 1.0f, 0.88f, 0.26f);
    burst_sparks(gs, (Vec3){ c->pos.x, c->pos.y + 0.5f, c->pos.z }, 8, 1.0f, 0.65f, 0.22f);
    gs->hitstop = 0.025f;
    gs->sfx_flags |= SFX_HIT;

    if (c->hp <= 0) {
        c->active = 0;
        c->respawn_timer = 14.0f;
        gs->critters_defeated++;
        int reward = 15 + (rand() % 18);
        attacker->shards += reward;
        gs->total_shards += reward;
        gs->sfx_flags |= (SFX_DEFEAT | SFX_SHARD);
        game_spawn_popup(gs, (Vec3){ c->pos.x, c->pos.y + 1.55f, c->pos.z }, reward, 1, 1.0f, 0.94f, 0.35f);
        burst_sparks(gs, (Vec3){ c->pos.x, c->pos.y + 0.6f, c->pos.z }, 16, 1.0f, 0.92f, 0.32f);
    }
}

static void trigger_attack(GameState *gs, Player *p) {
    if (p->attack_cooldown > 0.0f || p->revive_state) return;
    p->attack_timer = 0.28f;
    p->attack_cooldown = 0.34f;
    gs->sfx_flags |= SFX_ATTACK;

    float range = (p->id == CHAR_WALKER) ? 2.7f : (p->id == CHAR_BRAMBLE ? 3.0f : 2.3f);
    int dmg = (p->id == CHAR_BRAMBLE) ? 31 : (p->id == CHAR_WALKER ? 28 : 24);

    burst_sparks(gs, (Vec3){ p->pos.x + sinf(p->yaw) * 1.1f, p->pos.y + 0.6f, p->pos.z + cosf(p->yaw) * 1.1f },
                 6, p->ring_r, p->ring_g, p->ring_b);

    for (int i = 0; i < MAX_CRITTERS; i++) {
        Critter *c = &gs->critters[i];
        if (!c->active) continue;
        float d = dist2d(p->pos.x, p->pos.z, c->pos.x, c->pos.z);
        if (d <= range && fabsf(p->pos.y - c->pos.y) < 1.9f) {
            float dx = (c->pos.x - p->pos.x) / (d + 0.01f);
            float dz = (c->pos.z - p->pos.z) / (d + 0.01f);
            damage_critter(gs, c, p, dmg, dx * 6.5f, dz * 6.5f);
            if (p->id == CHAR_BRAMBLE) c->stun_timer = 2.0f;
        }
    }
}

static void trigger_special(GameState *gs, Player *p) {
    if (p->special_cooldown > 0.0f || p->revive_state) return;
    p->special_cooldown = 1.4f;
    gs->sfx_flags |= SFX_ATTACK;

    if (p->id == CHAR_ROBERT) {
        for (int i = 0; i < MAX_BOLTS; i++) {
            LightBolt *b = &gs->bolts[i];
            if (!b->active) {
                b->active = 1;
                b->owner = p->id;
                b->pos = (Vec3){ p->pos.x, p->pos.y + 0.75f, p->pos.z };
                b->vel = (Vec3){ sinf(p->yaw) * 13.0f, 0.0f, cosf(p->yaw) * 13.0f };
                b->life = 1.35f;
                break;
            }
        }
    } else if (p->id == CHAR_BUTTERCUP) {
        p->vel.x += sinf(p->yaw) * 9.5f;
        p->vel.z += cosf(p->yaw) * 9.5f;
        burst_sparks(gs, (Vec3){ p->pos.x, p->pos.y + 0.6f, p->pos.z }, 14, 1.0f, 0.55f, 0.80f);
        for (int j = 0; j < MAX_PLAYERS; j++) {
            if (gs->players[j].active || gs->players[j].is_ai) {
                if (dist2d(p->pos.x, p->pos.z, gs->players[j].pos.x, gs->players[j].pos.z) < 4.5f) {
                    gs->players[j].speed_buff = 4.0f;
                }
            }
        }
        for (int i = 0; i < MAX_CRITTERS; i++) {
            Critter *c = &gs->critters[i];
            if (!c->active) continue;
            float d = dist2d(p->pos.x, p->pos.z, c->pos.x, c->pos.z);
            if (d < 3.6f) {
                damage_critter(gs, c, p, 20,
                               (c->pos.x - p->pos.x) / (d + 0.01f) * 9.0f,
                               (c->pos.z - p->pos.z) / (d + 0.01f) * 9.0f);
            }
        }
    } else if (p->id == CHAR_BRAMBLE) {
        static int pad_idx = 0;
        MushroomPad *mp = &gs->pads[pad_idx % MAX_MUSHROOM_PADS];
        pad_idx++;
        mp->active = 1;
        mp->pos = (Vec3){ p->pos.x + sinf(p->yaw) * 1.4f, p->pos.y, p->pos.z + cosf(p->yaw) * 1.4f };
        mp->radius = 1.25f;
        mp->pulse = 0.0f;
        burst_sparks(gs, mp->pos, 12, 0.30f, 1.0f, 0.45f);
    } else {
        p->vel.y = 6.6f;
        trigger_attack(gs, p);
    }
}

static void warp_to_leader(GameState *gs, Player *p) {
    for (int j = 0; j < MAX_PLAYERS; j++) {
        Player *lead = &gs->players[j];
        if (lead != p && lead->active && !lead->revive_state) {
            p->pos = (Vec3){ lead->pos.x + 1.1f, lead->pos.y + 0.5f, lead->pos.z + 0.4f };
            p->vel = (Vec3){ 0, 0, 0 };
            burst_sparks(gs, p->pos, 12, p->ring_r, p->ring_g, p->ring_b);
            return;
        }
    }
    Vec3 safe;
    world_get_region_spawn(gs->current_region, &safe);
    p->pos = (Vec3){ safe.x, safe.y + 0.5f, safe.z };
    p->vel = (Vec3){ 0, 0, 0 };
}

void game_update(GameState *gs, const PadSample pads[MAX_PLAYERS], float dt) {
    gs->dt = dt;

    int start_edge[MAX_PLAYERS];
    int tri_edge[MAX_PLAYERS];
    int any_start = 0, any_cross = 0, any_circle = 0;
    int any_l1r1 = 0, any_up = 0, any_down = 0, any_left = 0, any_right = 0;

    for (int i = 0; i < MAX_PLAYERS; i++) {
        const PadSample *ps = &pads[i];
        start_edge[i] = ps->start && !gs->prev_start[i];
        tri_edge[i]   = ps->triangle && !gs->prev_triangle[i];
        int cross_e   = ps->cross && !gs->prev_cross[i];
        int circle_e  = ps->circle && !gs->prev_circle[i];
        int l1_e      = ps->l1 && !gs->prev_l1[i];
        int r1_e      = ps->r1 && !gs->prev_r1[i];
        int up_e      = ps->up && !gs->prev_up[i];
        int down_e    = ps->down && !gs->prev_down[i];
        int left_e    = ps->left && !gs->prev_left[i];
        int right_e   = ps->right && !gs->prev_right[i];

        if (gs->players[i].active) {
            if (start_edge[i]) any_start = 1;
            if (cross_e)       any_cross = 1;
            if (circle_e)      any_circle = 1;
            if (l1_e || r1_e)  any_l1r1 = 1;
            if (up_e)          any_up = 1;
            if (down_e)        any_down = 1;
            if (left_e)        any_left = 1;
            if (right_e)       any_right = 1;
        }
    }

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

    /* 1. Pause Menu */
    if (gs->paused) {
        if (any_up)   { gs->pause_idx = (gs->pause_idx + 3) % 4; gs->sfx_flags |= SFX_UI_MOVE; }
        if (any_down) { gs->pause_idx = (gs->pause_idx + 1) % 4; gs->sfx_flags |= SFX_UI_MOVE; }
        if (any_start || any_circle) {
            gs->paused = 0;
            gs->sfx_flags |= SFX_PAUSE;
        } else if (any_cross) {
            if (gs->pause_idx == 0) {
                gs->paused = 0;
                gs->sfx_flags |= SFX_PAUSE;
            } else if (gs->pause_idx == 1) {
                gs->paused = 0;
                gs->map_open = 1;
                gs->selected_region = gs->current_region;
                gs->sfx_flags |= SFX_UI_OK;
            } else if (gs->pause_idx == 2) {
                gs->sound_muted = !gs->sound_muted;
                gs->sfx_flags |= SFX_UI_OK;
            } else {
                Vec3 sp;
                world_get_region_spawn(gs->current_region, &sp);
                place_party_at_spawn(gs, sp);
                for (int i = 0; i < MAX_PLAYERS; i++) gs->players[i].hp = gs->players[i].max_hp;
                gs->paused = 0;
                gs->sfx_flags |= SFX_HEAL;
            }
        }
        return;
    }

    /* 2. Story Dialogue */
    if (gs->dialogue_open) {
        if (any_cross || any_start) {
            gs->dialogue_idx++;
            gs->sfx_flags |= SFX_UI_OK;
            if (gs->dialogue_idx >= gs->story_count) {
                gs->dialogue_open = 0;
                gs->dialogue_idx = 0;
            }
        } else if (any_circle) {
            gs->dialogue_open = 0;
            gs->sfx_flags |= SFX_UI_MOVE;
        }
        return;
    }

    /* 3. World Map Fast Travel */
    if (gs->map_open) {
        if (any_up || any_left) {
            gs->selected_region = (gs->selected_region + NUM_REGIONS - 1) % NUM_REGIONS;
            gs->sfx_flags |= SFX_UI_MOVE;
        }
        if (any_down || any_right) {
            gs->selected_region = (gs->selected_region + 1) % NUM_REGIONS;
            gs->sfx_flags |= SFX_UI_MOVE;
        }
        if (any_l1r1 || any_circle || any_start) {
            gs->map_open = 0;
            gs->sfx_flags |= SFX_UI_MOVE;
        } else if (any_cross) {
            int dest = gs->selected_region;
            gs->map_open = 0;
            if (dest != gs->current_region) {
                game_travel_to(gs, dest, NULL);
            } else {
                gs->sfx_flags |= SFX_UI_OK;
            }
        }
        return;
    }

    /* 4. Open Pause / Map during gameplay */
    if (any_start) {
        gs->paused = 1;
        gs->pause_idx = 0;
        gs->sfx_flags |= SFX_PAUSE;
        return;
    }
    if (any_l1r1) {
        gs->map_open = 1;
        gs->selected_region = gs->current_region;
        gs->sfx_flags |= SFX_UI_MOVE;
        return;
    }

    /* Drop-in for inactive controllers + Select-hold drop-out + Talk to Bramble */
    for (int i = 0; i < MAX_PLAYERS; i++) {
        Player *p = &gs->players[i];
        const PadSample *ps = &pads[i];

        if (ps->connected && !p->active && start_edge[i]) {
            p->active = 1;
            p->is_ai = 0;
            p->hp = p->max_hp;
            p->revive_state = 0;
            warp_to_leader(gs, p);
            gs->sfx_flags |= SFX_UI_OK;
        }

        if (p->active && ps->select && i != CHAR_WALKER) {
            p->select_hold += dt;
            if (p->select_hold >= 1.5f) {
                p->active = 0;
                p->select_hold = 0.0f;
                p->is_ai = (i == CHAR_BUTTERCUP || i == CHAR_BRAMBLE) ? 1 : 0;
                burst_sparks(gs, p->pos, 10, p->ring_r, p->ring_g, p->ring_b);
            }
        } else {
            p->select_hold = 0.0f;
        }

        if (p->active && tri_edge[i]) {
            Player *br = &gs->players[CHAR_BRAMBLE];
            if (i != CHAR_BRAMBLE && dist2d(p->pos.x, p->pos.z, br->pos.x, br->pos.z) < 4.4f) {
                gs->dialogue_open = 1;
                gs->dialogue_idx = 0;
                gs->sfx_flags |= SFX_UI_OK;
            }
        }
    }

    gs->time += dt;
    if (gs->portal_cooldown > 0.0f) gs->portal_cooldown -= dt;
    if (gs->region_banner_timer > 0.0f) gs->region_banner_timer -= dt;

    if (gs->hitstop > 0.0f) {
        gs->hitstop -= dt;
        return;
    }

    int lead_idx = CHAR_WALKER;
    for (int i = 0; i < MAX_PLAYERS; i++) {
        if (gs->players[i].active) { lead_idx = i; break; }
    }
    Vec3 lead_pos = gs->players[lead_idx].pos;

    for (int i = 0; i < MAX_PLAYERS; i++) {
        Player *p = &gs->players[i];
        if (!p->active && !p->is_ai) continue;

        if (p->attack_timer > 0) p->attack_timer -= dt;
        if (p->attack_cooldown > 0) p->attack_cooldown -= dt;
        if (p->special_cooldown > 0) p->special_cooldown -= dt;
        if (p->speed_buff > 0) p->speed_buff -= dt;
        if (p->invuln_timer > 0) p->invuln_timer -= dt;

        /* Gentle out-of-combat health regen */
        if (!p->revive_state && p->hp < p->max_hp) {
            if (p->hurt_cooldown > 0.0f) {
                p->hurt_cooldown -= dt;
            } else {
                p->hp++;
                p->hurt_cooldown = 3.2f;
                gs->sfx_flags |= SFX_HEAL;
                burst_sparks(gs, (Vec3){ p->pos.x, p->pos.y + 0.9f, p->pos.z }, 5, 0.30f, 1.0f, 0.52f);
            }
        }

        if (p->revive_state) {
            p->revive_timer -= dt;
            for (int j = 0; j < MAX_PLAYERS; j++) {
                if (j != i && gs->players[j].active && !gs->players[j].revive_state) {
                    if (dist2d(p->pos.x, p->pos.z, gs->players[j].pos.x, gs->players[j].pos.z) < 2.0f) {
                        p->revive_timer = 0.0f;
                    }
                }
            }
            if (p->revive_timer <= 0.0f) {
                p->revive_state = 0;
                p->hp = p->max_hp;
                p->invuln_timer = 2.0f;
                gs->sfx_flags |= SFX_HEAL;
                burst_sparks(gs, p->pos, 18, p->ring_r, p->ring_g, p->ring_b);
            }
            continue;
        }

        float ix = 0.0f, iz = 0.0f;
        int jump_cmd = 0, atk_cmd = 0, spc_cmd = 0;

        if (p->active) {
            const PadSample *ps = &pads[i];
            ix = ps->lx;
            iz = ps->ly;
            if (ps->left)  ix -= 1.0f;
            if (ps->right) ix += 1.0f;
            if (ps->up)    iz -= 1.0f;
            if (ps->down)  iz += 1.0f;
            jump_cmd = ps->cross;
            atk_cmd  = ps->square;
            spc_cmd  = ps->circle;
        } else if (p->is_ai && i == CHAR_BUTTERCUP) {
            float d = dist2d(p->pos.x, p->pos.z, lead_pos.x, lead_pos.z);
            if (d > 2.5f) {
                ix = (lead_pos.x - p->pos.x) / d * 0.90f;
                iz = (lead_pos.z - p->pos.z) / d * 0.90f;
            }
            if (d > 14.0f) warp_to_leader(gs, p);
        } else if (p->is_ai && i == CHAR_BRAMBLE) {
            float d = dist2d(p->pos.x, p->pos.z, lead_pos.x, lead_pos.z);
            float dx = lead_pos.x - p->pos.x;
            float dz = lead_pos.z - p->pos.z;
            p->yaw = atan2f(dx, dz);
            if (d > 4.2f) {
                ix = dx / d * 0.72f;
                iz = dz / d * 0.72f;
            }
            if (d > 18.0f) warp_to_leader(gs, p);
        }

        float move_mag = sqrtf(ix * ix + iz * iz);
        if (move_mag > 1.0f) { ix /= move_mag; iz /= move_mag; move_mag = 1.0f; }

        /* Slightly brisker speeds so exploring 60x60 maps feels great */
        float spd = (i == CHAR_BUTTERCUP ? 7.6f : (i == CHAR_BRAMBLE ? 5.8f : 6.8f));
        if (p->speed_buff > 0.0f) spd *= 1.35f;

        p->vel.x += (ix * spd - p->vel.x) * clampf(dt * 12.0f, 0.0f, 1.0f);
        p->vel.z += (iz * spd - p->vel.z) * clampf(dt * 12.0f, 0.0f, 1.0f);
        if (move_mag > 0.15f) {
            p->yaw = atan2f(ix, iz);
            p->anim_phase += dt * 11.5f;
        }

        if (jump_cmd && p->grounded) {
            p->vel.y = 8.8f;
            p->grounded = 0;
            gs->sfx_flags |= SFX_JUMP;
        }
        if (atk_cmd) trigger_attack(gs, p);
        if (spc_cmd) trigger_special(gs, p);

        p->vel.y -= 22.0f * dt;
        p->pos.x += p->vel.x * dt;
        p->pos.z += p->vel.z * dt;
        p->pos.y += p->vel.y * dt;

        int on_water = 0;
        float gy = world_ground_height(p->pos.x, p->pos.z, &on_water, NULL);
        if (p->pos.y <= gy) { p->pos.y = gy; p->vel.y = 0.0f; p->grounded = 1; }
        else { p->grounded = 0; }

        for (int m = 0; m < MAX_MUSHROOM_PADS; m++) {
            MushroomPad *mp = &gs->pads[m];
            if (!mp->active) continue;
            if (dist2d(p->pos.x, p->pos.z, mp->pos.x, mp->pos.z) < mp->radius &&
                fabsf(p->pos.y - mp->pos.y) < 0.8f) {
                p->vel.y = 12.0f;
                p->grounded = 0;
                gs->sfx_flags |= SFX_BOUNCE;
                burst_sparks(gs, mp->pos, 10, 0.35f, 1.0f, 0.50f);
            }
        }

        int fell = 0;
        world_resolve_bounds(&p->pos, &fell);
        if ((fell || on_water) && p->pos.y < -0.55f) {
            Vec3 safe;
            world_get_region_spawn(gs->current_region, &safe);
            burst_sparks(gs, p->pos, 10, 0.45f, 0.85f, 1.0f);
            p->pos = (Vec3){ safe.x, safe.y + 0.5f, safe.z };
            p->vel = (Vec3){ 0, 0, 0 };
        }
    }

    /* Check physical portals */
    {
        int dest_r = 0;
        Vec3 dest_sp = { 0, 0, 0 };
        char prompt[48];
        prompt[0] = '\0';
        int entered = 0;

        for (int i = 0; i < MAX_PLAYERS; i++) {
            if (!gs->players[i].active) continue;
            char pbuf[48];
            int hit = world_check_portal(gs->players[i].pos, &dest_r, &dest_sp, pbuf, sizeof(pbuf));
            if (pbuf[0]) {
                strncpy(prompt, pbuf, sizeof(prompt) - 1);
                prompt[sizeof(prompt) - 1] = '\0';
            }
            if (hit && gs->portal_cooldown <= 0.0f) {
                entered = 1;
                break;
            }
        }
        strncpy(gs->portal_prompt, prompt, sizeof(gs->portal_prompt) - 1);
        gs->portal_prompt[sizeof(gs->portal_prompt) - 1] = '\0';
        if (entered) {
            game_travel_to(gs, dest_r, &dest_sp);
            return;
        }
    }

    /* Bonus floor switch */
    Vec3 sw;
    world_get_switch_pos(&sw);
    if (!gs->switch_pressed) {
        for (int i = 0; i < MAX_PLAYERS; i++) {
            if (gs->players[i].active &&
                dist2d(gs->players[i].pos.x, gs->players[i].pos.z, sw.x, sw.z) < 1.5f) {
                gs->switch_pressed = 1;
                gs->door_unlocked = 1;
                gs->total_shards += 30;
                gs->players[i].shards += 30;
                gs->sfx_flags |= (SFX_SWITCH | SFX_SHARD);
                game_spawn_popup(gs, (Vec3){ sw.x, sw.y + 1.5f, sw.z }, 30, 1, 0.40f, 1.0f, 0.72f);
                burst_sparks(gs, sw, 20, 0.25f, 1.0f, 0.65f);
                break;
            }
        }
    }

    /* Bolts */
    for (int i = 0; i < MAX_BOLTS; i++) {
        LightBolt *b = &gs->bolts[i];
        if (!b->active) continue;
        b->life -= dt;
        b->pos.x += b->vel.x * dt;
        b->pos.z += b->vel.z * dt;
        if (b->life <= 0.0f) { b->active = 0; continue; }
        for (int c_i = 0; c_i < MAX_CRITTERS; c_i++) {
            Critter *c = &gs->critters[c_i];
            if (!c->active) continue;
            if (dist2d(b->pos.x, b->pos.z, c->pos.x, c->pos.z) < 1.25f) {
                damage_critter(gs, c, &gs->players[b->owner], 32, b->vel.x * 0.4f, b->vel.z * 0.4f);
                b->active = 0;
                break;
            }
        }
    }

    /* Critters */
    for (int i = 0; i < MAX_CRITTERS; i++) {
        Critter *c = &gs->critters[i];
        if (!c->active) {
            c->respawn_timer -= dt;
            if (c->respawn_timer <= 0.0f) spawn_critter(c, c->home.x, c->home.z);
            continue;
        }
        if (c->hit_flash > 0.0f) c->hit_flash -= dt;
        if (c->stun_timer > 0.0f) {
            c->stun_timer -= dt;
        } else {
            Player *target = NULL;
            float best = 8.5f;
            for (int j = 0; j < MAX_PLAYERS; j++) {
                if (!gs->players[j].active || gs->players[j].revive_state) continue;
                float d = dist2d(c->pos.x, c->pos.z, gs->players[j].pos.x, gs->players[j].pos.z);
                if (d < best) { best = d; target = &gs->players[j]; }
            }
            if (target) {
                float dx = (target->pos.x - c->pos.x) / (best + 0.01f);
                float dz = (target->pos.z - c->pos.z) / (best + 0.01f);
                c->vel.x += (dx * 1.9f - c->vel.x) * clampf(dt * 4.0f, 0.0f, 1.0f);
                c->vel.z += (dz * 1.9f - c->vel.z) * clampf(dt * 4.0f, 0.0f, 1.0f);
                c->yaw = atan2f(dx, dz);
                if (best < 0.95f && target->invuln_timer <= 0.0f) {
                    target->hp--;
                    target->invuln_timer = 1.6f;
                    target->hurt_cooldown = 5.5f;
                    target->vel.x = dx * 5.0f;
                    target->vel.z = dz * 5.0f;
                    gs->sfx_flags |= SFX_HURT;
                    if (target->hp <= 0) {
                        target->revive_state = 1;
                        target->revive_timer = 5.0f;
                    }
                }
            } else {
                float dh = dist2d(c->pos.x, c->pos.z, c->home.x, c->home.z);
                if (dh > 2.5f) {
                    c->vel.x += ((c->home.x - c->pos.x) / dh * 1.1f - c->vel.x) * clampf(dt * 2.5f, 0.0f, 1.0f);
                    c->vel.z += ((c->home.z - c->pos.z) / dh * 1.1f - c->vel.z) * clampf(dt * 2.5f, 0.0f, 1.0f);
                } else {
                    c->vel.x *= 0.90f;
                    c->vel.z *= 0.90f;
                }
            }
        }
        c->hop_phase += dt * 5.0f;
        c->vel.y -= 20.0f * dt;
        c->pos.x += c->vel.x * dt;
        c->pos.z += c->vel.z * dt;
        c->pos.y += c->vel.y * dt;
        float gy = world_ground_height(c->pos.x, c->pos.z, NULL, NULL);
        if (c->pos.y <= gy) { c->pos.y = gy; c->vel.y = 0.0f; }
        world_resolve_bounds(&c->pos, NULL);
    }

    /* Particles & Popups */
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

    for (int i = 0; i < MAX_MUSHROOM_PADS; i++) {
        if (gs->pads[i].active) gs->pads[i].pulse += dt * 3.5f;
    }

    if ((rand() % 6) == 0) {
        Vec3 fp = {
            gs->cam_target.x - 14.0f + frand01() * 28.0f,
            0.8f + frand01() * 4.5f,
            gs->cam_target.z - 12.0f + frand01() * 24.0f
        };
        Vec3 fv = { -0.2f + frand01() * 0.4f, 0.25f + frand01() * 0.3f, -0.2f + frand01() * 0.4f };
        game_spawn_particle(gs, fp, fv, 0.65f, 1.0f, 0.55f, 0.11f, 2.2f);
    }

    /* Free-roaming camera across the full 60x60 world */
    float sum_x = 0, sum_y = 0, sum_z = 0;
    float min_x = 100, max_x = -100, min_z = 100, max_z = -100;
    int count = 0;
    for (int i = 0; i < MAX_PLAYERS; i++) {
        if (!gs->players[i].active) continue;
        Vec3 pp = gs->players[i].pos;
        sum_x += pp.x; sum_y += pp.y; sum_z += pp.z;
        if (pp.x < min_x) min_x = pp.x;
        if (pp.x > max_x) max_x = pp.x;
        if (pp.z < min_z) min_z = pp.z;
        if (pp.z > max_z) max_z = pp.z;
        count++;
    }
    if (count > 0) {
        float spread = fmaxf(max_x - min_x, max_z - min_z);
        float zoom = clampf(15.0f + spread * 0.48f, 14.2f, 22.5f);
        Vec3 desire_t = {
            clampf(sum_x / count, -23.0f, 23.0f),
            clampf(1.1f + (sum_y / count) * 0.55f, 0.8f, 5.2f),
            clampf(sum_z / count, -23.0f, 23.0f)
        };
        Vec3 desire_p = { desire_t.x, desire_t.y + zoom * 0.56f, desire_t.z + zoom };
        float lerp = clampf(dt * 5.2f, 0.0f, 1.0f);
        gs->cam_target.x += (desire_t.x - gs->cam_target.x) * lerp;
        gs->cam_target.y += (desire_t.y - gs->cam_target.y) * lerp;
        gs->cam_target.z += (desire_t.z - gs->cam_target.z) * lerp;
        gs->cam_pos.x    += (desire_p.x - gs->cam_pos.x) * lerp;
        gs->cam_pos.y    += (desire_p.y - gs->cam_pos.y) * lerp;
        gs->cam_pos.z    += (desire_p.z - gs->cam_pos.z) * lerp;
    }
}
