#ifndef MIDNIGHT_MAP_GAME_H
#define MIDNIGHT_MAP_GAME_H

#include <ppu-types.h>

#define MAX_PLAYERS        4
#define MAX_CRITTERS       16
#define MAX_PARTICLES      128
#define MAX_POPUPS         32
#define MAX_BOLTS          12
#define MAX_MUSHROOM_PADS  8
#define MAX_STORY_LINES    24
#define MAX_STORY_TEXT     160

#define NUM_REGIONS        5
#define WORLD_HALF_SIZE    30.0f

#define STORY_PATH_HDD     "/dev_hdd0/game/MMAP00001/USRDIR/story/ch01_moss_pool.txt"

/* SFX event bitmask (emitted by game.c, consumed by audio.c) */
#define SFX_JUMP      (1u << 0)
#define SFX_ATTACK    (1u << 1)
#define SFX_HIT       (1u << 2)
#define SFX_DEFEAT    (1u << 3)
#define SFX_SHARD     (1u << 4)
#define SFX_HURT      (1u << 5)
#define SFX_BOUNCE    (1u << 6)
#define SFX_SWITCH    (1u << 7)
#define SFX_PORTAL    (1u << 8)
#define SFX_UI_MOVE   (1u << 9)
#define SFX_UI_OK     (1u << 10)
#define SFX_PAUSE     (1u << 11)
#define SFX_HEAL      (1u << 12)

typedef struct {
    float x, y, z;
} Vec3;

typedef enum {
    CHAR_WALKER = 0,
    CHAR_ROBERT = 1,
    CHAR_BUTTERCUP = 2,
    CHAR_BRAMBLE = 3
} CharacterId;

typedef enum {
    REGION_MOSS_POOL = 0,
    REGION_CHIMING_STREAMS = 1,
    REGION_CRYSTAL_FOREST = 2,
    REGION_TURTLE_COAST = 3,
    REGION_FARMSTEAD = 4
} RegionId;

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
    float hurt_cooldown;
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
    int current_region;
    float portal_cooldown;
    float region_banner_timer;
    char portal_prompt[48];

    int paused;
    int pause_idx;
    int sound_muted;
    u32 sfx_flags;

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
    u32 prev_up[MAX_PLAYERS];
    u32 prev_down[MAX_PLAYERS];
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

void        world_set_region(int region);
const char *world_region_name(int region);
void        world_get_region_spawn(int region, Vec3 *out);
int         world_check_portal(Vec3 pos, int *dest_region, Vec3 *dest_spawn,
                               char *prompt_out, int prompt_sz);
float       world_ground_height(float x, float z, int *on_water, int *on_stairs);
int         world_is_walkable(float x, float z, float y);
void        world_resolve_bounds(Vec3 *pos, int *fell_in_pond);
void        world_get_switch_pos(Vec3 *out);
void        world_get_door_pos(Vec3 *out);
void        world_draw(const GameState *gs);

void game_init(GameState *gs);
void game_travel_to(GameState *gs, int region, const Vec3 *opt_spawn);
void game_update(GameState *gs, const PadSample pads[MAX_PLAYERS], float dt);
void game_spawn_particle(GameState *gs, Vec3 pos, Vec3 vel,
                         float r, float g, float b, float size, float life);
void game_spawn_popup(GameState *gs, Vec3 pos, int value, int is_shard,
                      float r, float g, float b);

#endif
