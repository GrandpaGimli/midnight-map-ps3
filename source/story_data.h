#ifndef STORY_DATA_H
#define STORY_DATA_H

#define STORY_CHAPTER_COUNT   12
#define STORY_WHISPER_COUNT   10

#define STORY_RELIC_MAP        (1 << 0)
#define STORY_RELIC_FEATHER    (1 << 1)
#define STORY_RELIC_GOLD_STONE (1 << 2)
#define STORY_RELIC_HELMET     (1 << 3)

typedef struct {
    const char *speaker;
    const char *text;
    int cond;  /* 0=always, 1=fork A (High Path), 2=fork B (Root Tunnel) */
} StoryBeat;

typedef struct {
    const char *prompt;
    const char *opt_a;
    const char *opt_b;
    const char *reply_a_speaker;
    const char *reply_a_text;
    const char *reply_b_speaker;
    const char *reply_b_text;
    int slot;    /* 1=fork_choice, 2=wolf_choice, 3=troll_choice */
    int bonus_a;
    int bonus_b;
} StoryChoice;

typedef struct {
    const char *prompt;
    const char *button_label;
    int target_taps;
    const char *complete_speaker;
    const char *complete_text;
    int sfx_kind; /* 0=chime, 1=bounce, 2=hammer, 3=magic */
} StoryTask;

typedef struct {
    int chapter_num;
    int book_num;
    const char *book_title;
    const char *title;
    const char *objective;
    int region;
    float wx, wz;
    float col_r, col_g, col_b;
    const StoryBeat *beats;
    int beat_count;
    const StoryChoice *choice;
    const StoryTask *task;
    int reward_shards;
    int relic_mask;
    int heal_party;
    int prop_kind; /* 0=lantern/map, 1=beetle, 2=wolf/feather, 3=turtle, 4=forge, 5=ice, 6=pillar */
} StoryChapter;

typedef struct {
    int region;
    float wx, wz;
    const char *label;
    const char *speaker;
    const char *text;
} StoryWhisper;

extern const StoryChapter g_story_chapters[STORY_CHAPTER_COUNT];
extern const StoryWhisper g_story_whispers[STORY_WHISPER_COUNT];

#endif
