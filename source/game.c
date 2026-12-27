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
        game_spawn_particle(gs, center, v, r, g, b, 0.14f + frand01() * 0.12f, 0.45f + frand01() * 0.35f);
    }
}

static void setup_player_slot(Player *p, int slot) {
    memset(p, 0, sizeof(*p));
    p->controller_idx = slot;
    p->id = (CharacterId)slot;
    p->max_hp = 5;
    p->hp = 5;
    p->grounded = 1;

    if (slot == CHAR_WALKER) {
        p->active = 1; p->is_ai = 0;
        p->pos = (Vec3){ -1.8f, 0.1f, 2.0f };
        p->ring_r = 0.22f; p->ring_g = 0.92f; p->ring_b = 1.0f;
    } else if (slot == CHAR_ROBERT) {
        p->active = 0; p->is_ai = 0;
        p->pos = (Vec3){ 0.6f, 0.1f, 2.0f };
        p->ring_r = 1.0f; p->ring_g = 0.84f; p->ring_b = 0.22f;
    } else if (slot == CHAR_BUTTERCUP) {
        p->active = 0; p->is_ai = 1;
        p->pos = (Vec3){ -0.4f, 0.1f, 3.2f };
        p->ring_r = 1.0f; p->ring_g = 0.46f; p->ring_b = 0.72f;
    } else {
        p->active = 0; p->is_ai = 1;
        p->pos = (Vec3){ -6.0f, 3.3f, -3.5f };
        p->ring_r = 0.28f; p->ring_g = 0.98f; p->ring_b = 0.48f;
    }
}

static void spawn_critter(Critter *c, float x, float z) {
    memset(c, 0, sizeof(*c));
    c->active = 1;
    c->home = (Vec3){ x, world_ground_height(x, z, NULL, NULL), z };
    c->pos = c->home;
    c->max_hp = 60;
    c->hp = 60;
    c->hop_phase = frand01() * 6.28f;
}

void game_init(GameState *gs) {
    memset(gs, 0, sizeof(*gs));
    story_load(gs);

    for (int i = 0; i < MAX_PLAYERS; i++) {
        setup_player_slot(&gs->players[i], i);
    }

    spawn_critter(&gs->critters[0],  2.4f,  0.4f);
    spawn_critter(&gs->critters[1],  4.2f, -0.8f);
    spawn_critter(&gs->critters[2], -0.4f,  1.2f);
    spawn_critter(&gs->critters[3], -5.2f,  1.8f);
    spawn_critter(&gs->critters[4],  1.6f,  2.8f);
    spawn_critter(&gs->critters[5], -7.2f, -2.5f);

    gs->cam_target = (Vec3){ 0.0f, 1.2f, 0.2f };
    gs->cam_pos    = (Vec3){ 0.0f, 10.6f, 15.8f };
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
    gs->hitstop = 0.03f;

    if (c->hp <= 0) {
        c->active = 0;
        c->respawn_timer = 11.0f;
        gs->critters_defeated++;
        int reward = 15 + (rand() % 18);
        attacker->shards += reward;
        gs->total_shards += reward;
        game_spawn_popup(gs, (Vec3){ c->pos.x, c->pos.y + 1.55f, c->pos.z }, reward, 1, 1.0f, 0.94f, 0.35f);
        burst_sparks(gs, (Vec3){ c->pos.x, c->pos.y + 0.6f, c->pos.z }, 16, 1.0f, 0.92f, 0.32f);
    }
}

static void trigger_attack(GameState *gs, Player *p) {
    if (p->attack_cooldown > 0.0f || p->revive_state) return;
    p->attack_timer = 0.28f;
    p->attack_cooldown = 0.36f;

    float range = (p->id == CHAR_WALKER) ? 2.6f : (p->id == CHAR_BRAMBLE ? 2.9f : 2.1f);
    int dmg = (p->id == CHAR_BRAMBLE) ? 31 : (p->id == CHAR_WALKER ? 28 : 22);

    burst_sparks(gs, (Vec3){ p->pos.x + sinf(p->yaw) * 1.1f, p->pos.y + 0.6f, p->pos.z + cosf(p->yaw) * 1.1f },
                 6, p->ring_r, p->ring_g, p->ring_b);

    for (int i = 0; i < MAX_CRITTERS; i++) {
        Critter *c = &gs->critters[i];
        if (!c->active) continue;
        float d = dist2d(p->pos.x, p->pos.z, c->pos.x, c->pos.z);
        if (d <= range && fabsf(p->pos.y - c->pos.y) < 1.8f) {
            float dx = (c->pos.x - p->pos.x) / (d + 0.01f);
            float dz = (c->pos.z - p->pos.z) / (d + 0.01f);
            damage_critter(gs, c, p, dmg, dx * 6.5f, dz * 6.5f);
            if (p->id == CHAR_BRAMBLE) c->stun_timer = 2.0f;
        }
    }
}

static void trigger_special(GameState *gs, Player *p) {
    if (p->special_cooldown > 0.0f || p->revive_state) return;
    p->special_cooldown = 1.6f;

    if (p->id == CHAR_ROBERT) {
        for (int i = 0; i < MAX_BOLTS; i++) {
            LightBolt *b = &gs->bolts[i];
            if (!b->active) {
                b->active = 1;
                b->owner = p->id;
                b->pos = (Vec3){ p->pos.x, p->pos.y + 0.75f, p->pos.z };
                b->vel = (Vec3){ sinf(p->yaw) * 12.0f, 0.0f, cosf(p->yaw) * 12.0f };
                b->life = 1.25f;
                break;
            }
        }
    } else if (p->id == CHAR_BUTTERCUP) {
        p->vel.x += sinf(p->yaw) * 9.0f;
        p->vel.z += cosf(p->yaw) * 9.0f;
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
                damage_critter(gs, c, p, 18,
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
        mp->radius = 1.0f;
        mp->pulse = 0.0f;
        burst_sparks(gs, mp->pos, 12, 0.30f, 1.0f, 0.45f);
    } else {
        p->vel.y = 6.2f;
        trigger_attack(gs, p);
    }
}

static void warp_to_leader(GameState *gs, Player *p) {
    for (int j = 0; j < MAX_PLAYERS; j++) {
        Player *lead = &gs->players[j];
        if (lead != p && lead->active && !lead->revive_state) {
            p->pos = (Vec3){ lead->pos.x + 0.9f, lead->pos.y + 0.5f, lead->pos.z + 0.4f };
            p->vel = (Vec3){ 0, 0, 0 };
            burst_sparks(gs, p->pos, 12, p->ring_r, p->ring_g, p->ring_b);
            return;
        }
    }
    p->pos = (Vec3){ -1.0f, 0.6f, 2.0f };
    p->vel = (Vec3){ 0, 0, 0 };
}

void game_update(GameState *gs, const PadSample pads[MAX_PLAYERS], float dt) {
    gs->time += dt;
    gs->dt = dt;

    for (int i = 0; i < MAX_PLAYERS; i++) {
        Player *p = &gs->players[i];
        const PadSample *ps = &pads[i];

        int start_edge  = ps->start && !gs->prev_start[i];
        int cross_edge  = ps->cross && !gs->prev_cross[i];
        int tri_edge    = ps->triangle && !gs->prev_triangle[i];
        int l1_edge     = ps->l1 && !gs->prev_l1[i];
        int r1_edge     = ps->r1 && !gs->prev_r1[i];
        int left_edge   = ps->left && !gs->prev_left[i];
        int right_edge  = ps->right && !gs->prev_right[i];

        if (gs->dialogue_open && (cross_edge || start_edge)) {
            gs->dialogue_idx++;
            if (gs->dialogue_idx >= gs->story_count) {
                gs->dialogue_open = 0;
                gs->dialogue_idx = 0;
            }
            gs->prev_start[i] = ps->start;
            gs->prev_cross[i] = ps->cross;
            continue;
        }

        if (p->active && (l1_edge || r1_edge)) gs->map_open = !gs->map_open;
        if (gs->map_open) {
            if (left_edge)  gs->selected_region = (gs->selected_region + 4) % 5;
            if (right_edge) gs->selected_region = (gs->selected_region + 1) % 5;
            if (cross_edge || start_edge) gs->map_open = 0;
        }

        if (ps->connected && !p->active && start_edge) {
            p->active = 1;
            p->is_ai = 0;
            p->hp = p->max_hp;
            p->revive_state = 0;
            warp_to_leader(gs, p);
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

        if (p->active && tri_edge && !gs->dialogue_open && !gs->map_open) {
            Player *br = &gs->players[CHAR_BRAMBLE];
            if (i != CHAR_BRAMBLE && dist2d(p->pos.x, p->pos.z, br->pos.x, br->pos.z) < 3.6f) {
                gs->dialogue_open = 1;
                gs->dialogue_idx = 0;
            }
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
        gs->prev_left[i]     = pads[i].left;
        gs->prev_right[i]    = pads[i].right;
    }

    if (gs->dialogue_open || gs->map_open) return;

    if (gs->hitstop > 0.0f) {
        gs->hitstop -= dt;
        return;
    }

    Vec3 lead_pos = gs->players[CHAR_WALKER].pos;
    for (int i = 0; i < MAX_PLAYERS; i++) {
        Player *p = &gs->players[i];
        if (!p->active && !p->is_ai) continue;

        if (p->attack_timer > 0) p->attack_timer -= dt;
        if (p->attack_cooldown > 0) p->attack_cooldown -= dt;
        if (p->special_cooldown > 0) p->special_cooldown -= dt;
        if (p->speed_buff > 0) p->speed_buff -= dt;
        if (p->invuln_timer > 0) p->invuln_timer -= dt;

        if (p->revive_state) {
            p->revive_timer -= dt;
            for (int j = 0; j < MAX_PLAYERS; j++) {
                if (j != i && gs->players[j].active && !gs->players[j].revive_state) {
                    if (dist2d(p->pos.x, p->pos.z, gs->players[j].pos.x, gs->players[j].pos.z) < 1.8f) {
                        p->revive_timer = 0.0f;
                    }
                }
            }
            if (p->revive_timer <= 0.0f) {
                p->revive_state = 0;
                p->hp = p->max_hp;
                p->invuln_timer = 2.0f;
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
            if (d > 2.4f) {
                ix = (lead_pos.x - p->pos.x) / d * 0.88f;
                iz = (lead_pos.z - p->pos.z) / d * 0.88f;
            }
            if (d > 10.0f) warp_to_leader(gs, p);
        } else if (p->is_ai && i == CHAR_BRAMBLE) {
            float dx = lead_pos.x - p->pos.x;
            float dz = lead_pos.z - p->pos.z;
            p->yaw = atan2f(dx, dz);
        }

        float move_mag = sqrtf(ix * ix + iz * iz);
        if (move_mag > 1.0f) { ix /= move_mag; iz /= move_mag; move_mag = 1.0f; }

        float spd = (i == CHAR_BUTTERCUP ? 6.4f : (i == CHAR_BRAMBLE ? 4.8f : 5.6f));
        if (p->speed_buff > 0.0f) spd *= 1.35f;

        p->vel.x += (ix * spd - p->vel.x) * clampf(dt * 12.0f, 0.0f, 1.0f);
        p->vel.z += (iz * spd - p->vel.z) * clampf(dt * 12.0f, 0.0f, 1.0f);
        if (move_mag > 0.15f) {
            p->yaw = atan2f(ix, iz);
            p->anim_phase += dt * 11.0f;
        }

        if (jump_cmd && p->grounded) { p->vel.y = 8.4f; p->grounded = 0; }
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
            if (dist2d(p->pos.x, p->pos.z, mp->pos.x, mp->pos.z) < mp->radius && fabsf(p->pos.y - mp->pos.y) < 0.7f) {
                p->vel.y = 11.2f;
                p->grounded = 0;
                burst_sparks(gs, mp->pos, 10, 0.35f, 1.0f, 0.50f);
            }
        }

        int fell = 0;
        world_resolve_bounds(&p->pos, &fell);
        if ((fell || on_water) && p->pos.y < -0.55f) {
            burst_sparks(gs, p->pos, 10, 0.45f, 0.85f, 1.0f);
            p->pos = (Vec3){ -1.8f, 0.6f, 3.0f };
            p->vel = (Vec3){ 0, 0, 0 };
        }
    }

    Vec3 sw;
    world_get_switch_pos(&sw);
    if (!gs->switch_pressed) {
        for (int i = 0; i < MAX_PLAYERS; i++) {
            if (gs->players[i].active && dist2d(gs->players[i].pos.x, gs->players[i].pos.z, sw.x, sw.z) < 1.1f) {
                gs->switch_pressed = 1;
                gs->door_unlocked = 1;
                Vec3 dp;
                world_get_door_pos(&dp);
                burst_sparks(gs, sw, 20, 0.25f, 1.0f, 0.65f);
                burst_sparks(gs, (Vec3){ dp.x, dp.y + 1.0f, dp.z }, 24, 0.38f, 1.0f, 0.90f);
                break;
            }
        }
    }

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
            if (dist2d(b->pos.x, b->pos.z, c->pos.x, c->pos.z) < 1.15f) {
                damage_critter(gs, c, &gs->players[b->owner], 30, b->vel.x * 0.4f, b->vel.z * 0.4f);
                b->active = 0;
                break;
            }
        }
    }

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
            float best = 6.0f;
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
                    target->invuln_timer = 1.4f;
                    target->vel.x = dx * 5.0f;
                    target->vel.z = dz * 5.0f;
                    if (target->hp <= 0) {
                        target->revive_state = 1;
                        target->revive_timer = 5.0f;
                    }
                }
            } else {
                c->vel.x *= 0.90f;
                c->vel.z *= 0.90f;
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
        Vec3 fp = { -9.0f + frand01() * 18.0f, 0.8f + frand01() * 4.5f, -5.0f + frand01() * 11.0f };
        Vec3 fv = { -0.2f + frand01() * 0.4f, 0.25f + frand01() * 0.3f, -0.2f + frand01() * 0.4f };
        game_spawn_particle(gs, fp, fv, 0.65f, 1.0f, 0.55f, 0.11f, 2.2f);
    }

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
        float zoom = clampf(14.6f + spread * 0.45f, 13.8f, 20.5f);
        Vec3 desire_t = { clampf(sum_x / count * 0.42f, -3.5f, 3.5f),
                          clampf(1.2f + (sum_y / count) * 0.35f, 0.8f, 2.6f),
                          clampf(sum_z / count * 0.30f, -1.8f, 2.2f) };
        Vec3 desire_p = { desire_t.x, desire_t.y + zoom * 0.58f, desire_t.z + zoom };
        float lerp = clampf(dt * 4.5f, 0.0f, 1.0f);
        gs->cam_target.x += (desire_t.x - gs->cam_target.x) * lerp;
        gs->cam_target.y += (desire_t.y - gs->cam_target.y) * lerp;
        gs->cam_target.z += (desire_t.z - gs->cam_target.z) * lerp;
        gs->cam_pos.x    += (desire_p.x - gs->cam_pos.x) * lerp;
        gs->cam_pos.y    += (desire_p.y - gs->cam_pos.y) * lerp;
        gs->cam_pos.z    += (desire_p.z - gs->cam_pos.z) * lerp;
    }
}
