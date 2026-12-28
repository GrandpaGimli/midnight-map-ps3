#include "game.h"
#include <math.h>
#include <stdint.h>
#include <string.h>
#include <audio/audio.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

#ifndef AUDIO_BLOCK_SAMPLES
#define AUDIO_BLOCK_SAMPLES 256
#endif

#define SAMPLE_RATE   48000.0f
#define MAX_VOICES    10

typedef struct {
    int active;
    int type;       /* bit index 0..12 */
    float age;
    float dur;
    float phase;
    float phase2;
    float freq0;
    float freq1;
    float gain;
} Voice;

static int             s_inited = 0;
static int             s_audio_ok = 0;
static u32             s_port = 0;
static audioPortConfig s_cfg;
static f32            *s_buf = NULL;
static u32             s_nblocks = 8;
static u32             s_nch = 2;
static u64             s_write_block = 0;
static int             s_started_fill = 0;

static Voice           s_voices[MAX_VOICES];
static u32             s_rng = 0x5A3C91E7u;
static float           s_lp_noise = 0.0f;
static float           s_amb_ph1 = 0.0f;
static float           s_amb_ph2 = 0.0f;
static float           s_lfo_ph = 0.0f;
static float           s_chime_timer = 1.8f;

static float noise_sym(void) {
    s_rng = s_rng * 1664525u + 1013904223u;
    return ((float)(s_rng >> 16) / 32767.5f) - 1.0f;
}

static float clamp_audio(float x) {
    if (x > 0.85f) return 0.85f;
    if (x < -0.85f) return -0.85f;
    return x;
}

static void spawn_voice(int type, float freq0, float freq1, float dur, float gain) {
    int slot = 0;
    float oldest = -1.0f;
    for (int i = 0; i < MAX_VOICES; i++) {
        if (!s_voices[i].active) { slot = i; break; }
        if (s_voices[i].age > oldest) { oldest = s_voices[i].age; slot = i; }
    }
    Voice *v = &s_voices[slot];
    memset(v, 0, sizeof(*v));
    v->active = 1;
    v->type = type;
    v->freq0 = freq0;
    v->freq1 = freq1;
    v->dur = dur;
    v->gain = gain;
}

static void queue_sfx(u32 flags) {
    if (flags & SFX_JUMP)    spawn_voice(0, 260.0f, 640.0f, 0.14f, 0.22f);
    if (flags & SFX_ATTACK)  spawn_voice(1, 440.0f, 140.0f, 0.11f, 0.20f);
    if (flags & SFX_HIT)     spawn_voice(2, 220.0f,  85.0f, 0.11f, 0.28f);
    if (flags & SFX_DEFEAT)  spawn_voice(3, 392.0f, 784.0f, 0.28f, 0.22f);
    if (flags & SFX_SHARD)   spawn_voice(4, 880.0f, 1320.0f, 0.26f, 0.20f);
    if (flags & SFX_HURT)    spawn_voice(5, 195.0f,  92.0f, 0.19f, 0.26f);
    if (flags & SFX_BOUNCE)  spawn_voice(6, 175.0f, 680.0f, 0.25f, 0.26f);
    if (flags & SFX_SWITCH)  spawn_voice(7, 523.25f, 783.99f, 0.36f, 0.20f);
    if (flags & SFX_PORTAL)  spawn_voice(8, 329.63f, 987.77f, 0.56f, 0.22f);
    if (flags & SFX_UI_MOVE) spawn_voice(9, 640.0f, 600.0f, 0.045f, 0.14f);
    if (flags & SFX_UI_OK)   spawn_voice(10, 523.25f, 783.99f, 0.13f, 0.18f);
    if (flags & SFX_PAUSE)   spawn_voice(11, 440.0f, 330.0f, 0.13f, 0.18f);
    if (flags & SFX_HEAL)    spawn_voice(12, 523.25f, 1046.5f, 0.32f, 0.16f);
}

static void mix_block(f32 *out, const GameState *gs) {
    const float inv_sr = 1.0f / SAMPLE_RATE;
    const float two_pi = 2.0f * (float)M_PI;
    int region = gs->current_region;
    int muted = gs->sound_muted;
    int paused = gs->paused;

    /* Region ambience tuning */
    float drone1 = 110.0f, drone2 = 165.0f, breeze_gain = 0.032f, lp_cut = 0.045f;
    if (region == REGION_CHIMING_STREAMS)     { drone1 = 130.81f; drone2 = 196.00f; breeze_gain = 0.038f; lp_cut = 0.065f; }
    else if (region == REGION_CRYSTAL_FOREST) { drone1 = 146.83f; drone2 = 220.00f; breeze_gain = 0.022f; lp_cut = 0.035f; }
    else if (region == REGION_TURTLE_COAST)   { drone1 =  98.00f; drone2 = 146.83f; breeze_gain = 0.055f; lp_cut = 0.032f; }
    else if (region == REGION_FARMSTEAD)      { drone1 = 123.47f; drone2 = 185.00f; breeze_gain = 0.028f; lp_cut = 0.040f; }

    float amb_scale = paused ? 0.35f : 1.0f;

    /* Gentle ambient chimes every couple seconds */
    if (!muted && !paused) {
        s_chime_timer -= (float)AUDIO_BLOCK_SAMPLES * inv_sr;
        if (s_chime_timer <= 0.0f) {
            static const float pent[5] = { 523.25f, 587.33f, 659.25f, 783.99f, 880.00f };
            int idx = (int)((s_rng >> 12) % 5);
            float f = pent[idx];
            if (region == REGION_CRYSTAL_FOREST) f *= 1.5f;
            else if (region == REGION_FARMSTEAD) f *= 0.75f;
            spawn_voice(4, f, f * 1.005f, 0.55f, 0.032f);
            s_chime_timer = (region == REGION_CHIMING_STREAMS) ? 1.4f : 2.6f;
        }
    }

    for (u32 i = 0; i < AUDIO_BLOCK_SAMPLES; i++) {
        float sample = 0.0f;

        if (!muted) {
            /* Filtered water / breeze bed */
            float n = noise_sym();
            s_lp_noise += (n - s_lp_noise) * lp_cut;

            s_lfo_ph += two_pi * (region == REGION_TURTLE_COAST ? 0.16f : 0.25f) * inv_sr;
            if (s_lfo_ph > two_pi) s_lfo_ph -= two_pi;
            float swell = 0.65f + 0.35f * sinf(s_lfo_ph);

            s_amb_ph1 += two_pi * drone1 * inv_sr;
            s_amb_ph2 += two_pi * drone2 * inv_sr;
            if (s_amb_ph1 > two_pi) s_amb_ph1 -= two_pi;
            if (s_amb_ph2 > two_pi) s_amb_ph2 -= two_pi;

            sample += (s_lp_noise * breeze_gain * swell
                       + (sinf(s_amb_ph1) + 0.55f * sinf(s_amb_ph2)) * 0.018f) * amb_scale;

            /* Active SFX voices */
            for (int v_i = 0; v_i < MAX_VOICES; v_i++) {
                Voice *v = &s_voices[v_i];
                if (!v->active) continue;

                float t = v->age / v->dur;
                if (t >= 1.0f) { v->active = 0; continue; }

                float env = (t < 0.06f) ? (t / 0.06f) : (1.0f - t) * (1.0f - t);
                float freq = v->freq0 + (v->freq1 - v->freq0) * t;
                float sig = 0.0f;

                if (v->type == 1) {
                    /* Attack whoosh */
                    v->phase += two_pi * freq * inv_sr;
                    sig = 0.55f * sinf(v->phase) + 0.45f * noise_sym();
                } else if (v->type == 2 || v->type == 5) {
                    /* Hit / Hurt */
                    v->phase += two_pi * freq * inv_sr;
                    sig = sinf(v->phase) + (t < 0.15f ? 0.35f * noise_sym() : 0.0f);
                } else if (v->type == 3) {
                    /* Defeat pop + chime */
                    float stepf = (t < 0.35f) ? 392.0f : (t < 0.68f ? 523.25f : 783.99f);
                    v->phase += two_pi * stepf * inv_sr;
                    sig = sinf(v->phase);
                } else if (v->type == 4) {
                    /* Shard / sparkle */
                    v->phase += two_pi * freq * inv_sr;
                    v->phase2 += two_pi * (freq * 1.5f) * inv_sr;
                    sig = 0.65f * sinf(v->phase) + 0.35f * sinf(v->phase2);
                } else if (v->type == 6) {
                    /* Mushroom boing */
                    float wob = freq * (1.0f + 0.14f * sinf(v->age * 52.0f));
                    v->phase += two_pi * wob * inv_sr;
                    sig = sinf(v->phase);
                } else if (v->type == 7 || v->type == 12) {
                    /* Switch / Heal triad */
                    float stepf = (t < 0.33f) ? 523.25f : (t < 0.66f ? 659.25f : 783.99f);
                    if (v->type == 12 && t >= 0.66f) stepf = 1046.50f;
                    v->phase += two_pi * stepf * inv_sr;
                    sig = sinf(v->phase);
                } else if (v->type == 8) {
                    /* Portal shimmer */
                    float stepf = (t < 0.25f) ? 329.63f : (t < 0.50f ? 493.88f : (t < 0.75f ? 659.25f : 987.77f));
                    v->phase += two_pi * stepf * inv_sr;
                    v->phase2 += two_pi * (stepf * 1.5f) * inv_sr;
                    sig = 0.62f * sinf(v->phase) + 0.38f * sinf(v->phase2);
                } else if (v->type == 10 || v->type == 11) {
                    /* UI confirm / pause two-step */
                    float stepf = (t < 0.45f) ? v->freq0 : v->freq1;
                    v->phase += two_pi * stepf * inv_sr;
                    sig = sinf(v->phase);
                } else {
                    /* Jump / UI tick */
                    v->phase += two_pi * freq * inv_sr;
                    sig = sinf(v->phase);
                }

                if (v->phase > two_pi) v->phase -= two_pi;
                if (v->phase2 > two_pi) v->phase2 -= two_pi;

                sample += sig * env * v->gain;
                v->age += inv_sr;
            }
        }

        sample = clamp_audio(sample);
        f32 *frame = out + i * s_nch;
        frame[0] = sample;
        if (s_nch > 1) frame[1] = sample;
        for (u32 ch = 2; ch < s_nch; ch++) frame[ch] = 0.0f;
    }
}

void audio_init(void) {
    memset(s_voices, 0, sizeof(s_voices));
    if (audioInit() != 0) return;
    s_inited = 1;

    audioPortParam params;
    memset(&params, 0, sizeof(params));
    params.numChannels = AUDIO_PORT_2CH;
#ifdef AUDIO_BLOCK_16
    params.numBlocks = AUDIO_BLOCK_16;
#else
    params.numBlocks = AUDIO_BLOCK_8;
#endif
#ifdef AUDIO_PORT_INITLEVEL
    params.attrib = AUDIO_PORT_INITLEVEL;
    params.level = 1.0f;
#endif

    if (audioPortOpen(&params, &s_port) != 0) return;
    if (audioGetPortConfig(s_port, &s_cfg) != 0) {
        audioPortClose(s_port);
        return;
    }
    if (s_cfg.readIndex == 0 || s_cfg.audioDataStart == 0 || s_cfg.numBlocks < 4) {
        audioPortClose(s_port);
        return;
    }

    s_buf = (f32 *)(uintptr_t)s_cfg.audioDataStart;
    s_nblocks = (u32)s_cfg.numBlocks;
    s_nch = (u32)s_cfg.channelCount;
    if (s_nch < 2) s_nch = 2;

    if (audioPortStart(s_port) != 0) {
        audioPortClose(s_port);
        return;
    }
    s_audio_ok = 1;
    s_started_fill = 0;
}

void audio_update(GameState *gs) {
    u32 pending = gs->sfx_flags;
    gs->sfx_flags = 0;

    if (!s_audio_ok) return;
    if (pending && !gs->sound_muted) queue_sfx(pending);
    if (gs->sound_muted) memset(s_voices, 0, sizeof(s_voices));

    u64 cur = (*(volatile u64 *)(uintptr_t)s_cfg.readIndex) % s_nblocks;
    u32 target_ahead = (s_nblocks >= 16) ? 10 : (s_nblocks - 2);

    if (!s_started_fill) {
        s_write_block = (cur + 1) % s_nblocks;
        s_started_fill = 1;
    }

    u32 ahead = (u32)((s_write_block + s_nblocks - cur) % s_nblocks);
    if (ahead == 0 || ahead >= s_nblocks - 1) {
        s_write_block = (cur + 2) % s_nblocks;
        ahead = 2;
    }

    while (ahead < target_ahead) {
        mix_block(s_buf + (u32)s_write_block * AUDIO_BLOCK_SAMPLES * s_nch, gs);
        s_write_block = (s_write_block + 1) % s_nblocks;
        ahead++;
    }
}

void audio_shutdown(void) {
    if (s_audio_ok) {
        audioPortStop(s_port);
        audioPortClose(s_port);
        s_audio_ok = 0;
    }
    if (s_inited) {
        audioQuit();
        s_inited = 0;
    }
}
