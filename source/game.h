#ifndef MIDNIGHT_MAP_GAME_H
#define MIDNIGHT_MAP_GAME_H

#include <ppu-types.h>

#define MAX_PLAYERS      4
#define MAX_CRITTERS     8
#define MAX_PARTICLES    96
#define MAX_POPUPS       24
#define MAX_BOLTS        12
#define MAX_MUSHROOM_PADS         4
#define MAX_STORY_LINES  24
#define MAX_STORY_TEXT   160

#define STORY_PATH_HDD   "/dev_hdd0/game/MMAP00001/USRDIR/story/ch01_moss_pool.txt"

typedef struct {
    float x, y, z;
} Vec3;

typedef enum {
    CHAR_WALKER = 0,
    CHAR_ROBERT = 1,
    CHAR_BUTTERCUP = 2,
    CHAR_BRAMBLE = 3
} CharacterId;

typedef struct {
    int active;
    int is_ai;
    int controller_idx;
    CharacterId id;
    Vec3 pos;
    Vec3 vel;
    float yaw;
    int grounded;
    int hp;
    int max_hp;
    int revive_state;
    float revive_timer;
    float attack_timer;
    float attack_cooldown;
    float special_cooldown;
    float speed_buff;
    float invuln_timer;
    float select_hold;
    float anim_phase;
    float ring_r, ring_g, ring_b;
    int shards;
} Player;

typedef struct {
    int active;
    Vec3 pos;
    Vec3 home;
    Vec3 vel;
    float yaw;
    int hp;
    int max_hp;
    float stun_timer;
    float hit_flash;
    float hop_phase;
    float respawn_timer;
} Critter;

typedef struct {
    int active;
    Vec3 pos;
    Vec3 vel;
    float r, g, b, a;
    float size;
    float life;
    float max_life;
} Particle;

typedef struct {
    int active;
    Vec3 pos;
    int value;
    int is_shard;
    float r, g, b;
    float life;
    float max_life;
} FloatPopup;

typedef struct {
    int active;
    Vec3 pos;
    Vec3 vel;
    int owner;
    float life;
} LightBolt;

typedef struct {
    int active;
    Vec3 pos;
    float radius;
    float pulse;
} MushroomPad;

typedef struct {
    char speaker[24];
    char text[MAX_STORY_TEXT];
} StoryLine;

typedef struct {
    float time;
    float dt;
    float hitstop;
    int total_shards;
    int critters_defeated;

    int switch_pressed;
    float switch_anim;
    int door_unlocked;
    float door_glow;

    Vec3 cam_pos;
    Vec3 cam_target;

    int story_count;
    StoryLine story_lines[MAX_STORY_LINES];
    int dialogue_open;
    int dialogue_idx;

    int map_open;
    int selected_region;

    Player players[MAX_PLAYERS];
    Critter critters[MAX_CRITTERS];
    Particle particles[MAX_PARTICLES];
    FloatPopup popups[MAX_POPUPS];
    LightBolt bolts[MAX_BOLTS];
    MushroomPad pads[MAX_MUSHROOM_PADS];

    u32 prev_start[MAX_PLAYERS];
    u32 prev_cross[MAX_PLAYERS];
    u32 prev_square[MAX_PLAYERS];
    u32 prev_circle[MAX_PLAYERS];
    u32 prev_triangle[MAX_PLAYERS];
    u32 prev_select[MAX_PLAYERS];
    u32 prev_l1[MAX_PLAYERS];
    u32 prev_r1[MAX_PLAYERS];
    u32 prev_left[MAX_PLAYERS];
    u32 prev_right[MAX_PLAYERS];
} GameState;

typedef struct {
    int connected;
    float lx, ly;
    u32 start, select;
    u32 cross, square, circle, triangle;
    u32 l1, r1;
    u32 up, down, left, right;
} PadSample;

void story_load(GameState *gs);

float world_ground_height(float x, float z, int *on_water, int *on_stairs);
int   world_is_walkable(float x, float z, float y);
void  world_resolve_bounds(Vec3 *pos, int *fell_in_pond);
void  world_get_switch_pos(Vec3 *out);
void  world_get_door_pos(Vec3 *out);
void  world_draw(const GameState *gs);

void game_init(GameState *gs);
void game_update(GameState *gs, const PadSample pads[MAX_PLAYERS], float dt);
void game_spawn_particle(GameState *gs, Vec3 pos, Vec3 vel, float r, float g, float b, float size, float life);
void game_spawn_popup(GameState *gs, Vec3 pos, int value, int is_shard, float r, float g, float b);

#endif
