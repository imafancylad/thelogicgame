#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

#include <sysmodule/sysmodule.h>
#include <audio/audio.h>

#include "audio.h"

#define NUM_BLOCKS    16
#define SAMPLE_RATE   48000

static u32  audio_port_num = 0;
static int  audio_ok = 0;
static int  audio_config_ok = 0;
static audioPortConfig port_config;
static uint32_t sample_counter = 0;
static u32 write_pos = 0;
static int init_filled = 0;
static int current_music = MUSIC_NORMAL;

static int mute_music = 0;
static int mute_sfx   = 0;

void audio_toggle_mute_music(void) { mute_music = !mute_music; }
void audio_toggle_mute_sfx(void)   { mute_sfx   = !mute_sfx; }
int  audio_is_music_muted(void)    { return mute_music; }
int  audio_is_sfx_muted(void)      { return mute_sfx; }

static const float NOTES[] = {
    220.00f, 233.08f, 246.94f,
    261.63f, 277.18f, 293.66f, 311.13f,
    329.63f, 349.23f, 369.99f,
    392.00f, 415.30f, 440.00f,
    466.16f, 493.88f, 523.25f,
    554.37f, 587.33f, 622.25f,
    659.25f, 698.46f, 739.99f,
    783.99f, 830.61f, 880.00f,
    932.33f, 987.77f, 1046.50f
};
#define NUM_NOTES ((int)(sizeof(NOTES)/sizeof(NOTES[0])))

static const float BASS_NOTES[] = {
    55.00f, 58.27f, 61.74f,
    65.41f, 69.30f, 73.42f, 77.78f,
    82.41f, 87.31f, 92.50f,
    98.00f, 103.83f, 110.00f,
    116.54f, 123.47f, 130.81f,
    138.59f, 146.83f, 155.56f,
    164.81f, 174.61f, 185.00f,
    196.00f, 207.65f, 220.00f
};
#define NUM_BASS_NOTES ((int)(sizeof(BASS_NOTES)/sizeof(BASS_NOTES[0])))

/* ================= PISTA 0: NORMAL (120 BPM) ================= */
static const int MELODY_0[] = {
    12, 15, 19, 24, 22, 19, 15, 19,
    20, 24, 27, 24, 22, 20, 19, 17,
    22, 26, 24, 22, 20, 19, 17, 15,
    12, 15, 19, 24, -1, 22, 19, -1,
};
#define MELODY_0_LEN ((int)(sizeof(MELODY_0)/sizeof(MELODY_0[0])))

static const int BASS_0[] = {
    12, 19, 12, 19,
     8, 15,  8, 15,
    10, 17, 10, 17,
    12, 19, 12, 19,
};
#define BASS_0_LEN ((int)(sizeof(BASS_0)/sizeof(BASS_0[0])))

static const int PAD_0[] = { 7, 3, 5, 7 };
#define PAD_0_LEN ((int)(sizeof(PAD_0)/sizeof(PAD_0[0])))

/* ================= PISTA 1: MISTERIO (90 BPM) ================= */
static const int MELODY_1[] = {
    12, 19, 20, 19, -1, 15, 14, -1,
    13, 17, 20, 19, -1, 17, 13, -1,
    12, 17, 20, 24, 23, 20, 18, -1,
    19, 23, 26, 27, 26, 23, 19, -1,
};
#define MELODY_1_LEN ((int)(sizeof(MELODY_1)/sizeof(MELODY_1[0])))

static const int BASS_1[] = {
    12, -1, 19, 12,
    13, -1, 20, 13,
     5, -1,  6, 12,
     7, -1, 11,  7,
};
#define BASS_1_LEN ((int)(sizeof(BASS_1)/sizeof(BASS_1[0])))

static const int PAD_1[] = { 14, 19, 20, 11 };
#define PAD_1_LEN ((int)(sizeof(PAD_1)/sizeof(PAD_1[0])))

/* ================= PISTA 2: FINAL / CLIMAX (135 BPM, Em - C - B7 - Em) ================= */
static const int MELODY_2[] = {
    /* Bar 1 (Em): E5 B4 G5 F#5 E5 B4 G5 B5 */
    19, 14, 22, 21, 19, 14, 22, 26,
    /* Bar 2 (Cmaj7): C6 B5 G5 E5 C5 E5 G5 B5 */
    27, 26, 22, 19, 15, 19, 22, 26,
    /* Bar 3 (B7): A5 G5 F#5 D#5 B4 D#5 F#5 A5 */
    24, 22, 21, 18, 14, 18, 21, 24,
    /* Bar 4 (Em -> B7): G5 F#5 E5 D#5 E5 -1 B5 -1 */
    22, 21, 19, 18, 19, -1, 26, -1,
};
#define MELODY_2_LEN ((int)(sizeof(MELODY_2)/sizeof(MELODY_2[0])))

/* Bajo pulsante rápido en octavas: E2-E3, C2-C3, B1-B2, E2-B2 */
static const int BASS_2[] = {
     7, 19,  7, 19,  7, 19,  7, 19,
     3, 15,  3, 15,  3, 15,  3, 15,
     2, 14,  2, 14,  2, 14,  2, 14,
     7, 19,  7, 19,  2, 14,  7, -1,
};
#define BASS_2_LEN ((int)(sizeof(BASS_2)/sizeof(BASS_2[0])))

/* Pad tenso: B4 (5ª de Em), G5 (5ª de C), F#5 (5ª de B7), E5 (tónica Em) */
static const int PAD_2[] = { 14, 22, 21, 19 };
#define PAD_2_LEN ((int)(sizeof(PAD_2)/sizeof(PAD_2[0])))

static float melody_phase = 0.0f;
static float bass_phase = 0.0f;
static float pad_phase = 0.0f;
static int   last_melody_note = -1;
static int   last_bass_note = -1;
static int   last_pad_note = -1;

/* === SFX === */
typedef struct {
    int      active;
    float    freq_start, freq_end;
    float    duration, elapsed;
    float    volume;
    int      waveform;
    float    phase;
    uint32_t noise_state;
} Sfx;

#define MAX_SFX 4
static Sfx sfx[MAX_SFX];

static float square_wave(float phase) { return (phase < 0.5f) ? 1.0f : -1.0f; }
static float triangle_wave(float phase) {
    if (phase < 0.25f)      return phase * 4.0f;
    else if (phase < 0.75f) return 2.0f - phase * 4.0f;
    else                    return phase * 4.0f - 4.0f;
}
static float noise_wave(uint32_t *state) {
    *state = *state * 1103515245u + 12345u;
    return ((*state >> 16) & 1) ? 1.0f : -1.0f;
}

void audio_set_music(int track)
{
    if (track < MUSIC_NORMAL || track > MUSIC_FINAL) return;
    if (current_music == track) return;

    current_music    = track;
    sample_counter   = 0;
    melody_phase     = 0.0f;
    bass_phase       = 0.0f;
    pad_phase        = 0.0f;
    last_melody_note = -1;
    last_bass_note   = -1;
    last_pad_note    = -1;
}

static float synth_sample(void)
{
    float out = 0.0f;

    if (!mute_music) {
        const int *mel_arr = MELODY_0;
        int mel_len        = MELODY_0_LEN;
        uint32_t mel_dur   = 12000;

        const int *bas_arr = BASS_0;
        int bas_len        = BASS_0_LEN;
        uint32_t bas_dur   = 24000;

        const int *pad_arr = PAD_0;
        int pad_len        = PAD_0_LEN;
        uint32_t pad_dur   = 96000;

        if (current_music == MUSIC_MYSTERY) {
            mel_arr = MELODY_1; mel_len = MELODY_1_LEN; mel_dur = 16000;
            bas_arr = BASS_1;   bas_len = BASS_1_LEN;   bas_dur = 32000;
            pad_arr = PAD_1;    pad_len = PAD_1_LEN;    pad_dur = 128000;
        } else if (current_music == MUSIC_FINAL) {
            mel_arr = MELODY_2; mel_len = MELODY_2_LEN; mel_dur = 10666;
            bas_arr = BASS_2;   bas_len = BASS_2_LEN;   bas_dur = 10666;
            pad_arr = PAD_2;    pad_len = PAD_2_LEN;    pad_dur = 85328;
        }

        /* === MELODÍA === */
    {
        uint32_t note_idx = sample_counter / mel_dur;
        int idx = (int)(note_idx % mel_len);
        if (idx != last_melody_note) {
            melody_phase = 0.0f;
            last_melody_note = idx;
        }
        int note = mel_arr[idx];
        if (note >= 0 && note < NUM_NOTES) {
            float freq = NOTES[note];
            melody_phase += freq / (float)SAMPLE_RATE;
            if (melody_phase >= 1.0f) melody_phase -= 1.0f;
            uint32_t note_pos = sample_counter % mel_dur;
            float env = 1.0f - (float)note_pos / (float)mel_dur;
            env = env * env;

            if (current_music == MUSIC_MYSTERY) {
                out += triangle_wave(melody_phase) * env * 0.14f;
            } else {
                out += square_wave(melody_phase) * env * 0.11f;
            }
        }
    }

    /* === BAJO === */
    {
        uint32_t note_idx = sample_counter / bas_dur;
        int idx = (int)(note_idx % bas_len);
        if (idx != last_bass_note) {
            bass_phase = 0.0f;
            last_bass_note = idx;
        }
        int note = bas_arr[idx];
        if (note >= 0 && note < NUM_BASS_NOTES) {
            float freq = BASS_NOTES[note];
            bass_phase += freq / (float)SAMPLE_RATE;
            if (bass_phase >= 1.0f) bass_phase -= 1.0f;
            uint32_t note_pos = sample_counter % bas_dur;
            float env = 1.0f - (float)note_pos / (float)bas_dur;
            if (current_music == MUSIC_NORMAL) env = env * env;
            out += triangle_wave(bass_phase) * env * 0.14f;
        }
    }

    /* === PAD === */
    {
        uint32_t note_idx = sample_counter / pad_dur;
        int idx = (int)(note_idx % pad_len);
        if (idx != last_pad_note) {
            pad_phase = 0.0f;
            last_pad_note = idx;
        }
        int note = pad_arr[idx];
        if (note >= 0 && note < NUM_NOTES) {
            float freq = NOTES[note];
            pad_phase += freq / (float)SAMPLE_RATE;
            if (pad_phase >= 1.0f) pad_phase -= 1.0f;
            uint32_t note_pos = sample_counter % pad_dur;
            uint32_t fade = pad_dur / 4;
            float env = 1.0f;
            if (note_pos < fade)
                env = (float)note_pos / (float)fade;
            if (note_pos > pad_dur - fade)
                env = (float)(pad_dur - note_pos) / (float)fade;
            out += triangle_wave(pad_phase) * env * 0.075f;
        }
    }
}

    /* === SFX === */
    for (int i = 0; i < MAX_SFX; i++) {
        if (!sfx[i].active) continue;
        float progress = sfx[i].elapsed / sfx[i].duration;
        float freq = sfx[i].freq_start + (sfx[i].freq_end - sfx[i].freq_start) * progress;
        float env  = 1.0f - progress;
        sfx[i].phase += freq / (float)SAMPLE_RATE;
        if (sfx[i].phase >= 1.0f) sfx[i].phase -= 1.0f;
        float w = (sfx[i].waveform == 0) ? square_wave(sfx[i].phase) :
                  (sfx[i].waveform == 1) ? triangle_wave(sfx[i].phase) :
                                           noise_wave(&sfx[i].noise_state);
        out += w * env * sfx[i].volume;
        sfx[i].elapsed += 1.0f / (float)SAMPLE_RATE;
        if (sfx[i].elapsed >= sfx[i].duration) sfx[i].active = 0;
    }

    if (out >  1.0f) out =  1.0f;
    if (out < -1.0f) out = -1.0f;
    return out;
}

int audio_init(void)
{
    if (audio_ok) return 0;

    if (sysModuleLoad(SYSMODULE_AUDIO) < 0) {
        printf("audio: sysModuleLoad failed\n");
        return -1;
    }
    if (audioInit() < 0) {
        printf("audio: audioInit failed\n");
        return -1;
    }

    audioPortParam param;
    memset(&param, 0, sizeof(param));
    param.numChannels = AUDIO_PORT_2CH;
    param.numBlocks   = NUM_BLOCKS;
    param.attrib      = AUDIO_PORT_INITLEVEL;
    param.level       = 1.0f;

    if (audioPortOpen(&param, &audio_port_num) < 0) {
        printf("audio: audioPortOpen failed\n");
        audioQuit();
        return -1;
    }
    if (audioGetPortConfig(audio_port_num, &port_config) < 0) {
        printf("audio: audioGetPortConfig failed\n");
        audioPortClose(audio_port_num);
        audioQuit();
        return -1;
    }
    audio_config_ok = 1;

    printf("audio: config blocks=%llu chans=%llu portSize=%u\n",
           (unsigned long long)port_config.numBlocks,
           (unsigned long long)port_config.channelCount,
           port_config.portSize);

    if (audioPortStart(audio_port_num) < 0) {
        printf("audio: audioPortStart failed\n");
        audioPortClose(audio_port_num);
        audioQuit();
        return -1;
    }

    audio_ok = 1;
    write_pos = 0;
    init_filled = 0;
    printf("audio: OK (port %u)\n", audio_port_num);
    return 0;
}

void audio_shutdown(void)
{
    if (!audio_ok) return;
    audioPortStop(audio_port_num);
    audioPortClose(audio_port_num);
    audioQuit();
    sysModuleUnload(SYSMODULE_AUDIO);
    audio_ok = 0;
}

static void fill_block(u32 block_idx)
{
    u32 chans = (u32)port_config.channelCount;
    u32 block_bytes = AUDIO_BLOCK_SAMPLES * chans * sizeof(float);
    u32 addr = port_config.audioDataStart + block_idx * block_bytes;
    float *buf = (float*)(uintptr_t)addr;

    for (u32 s = 0; s < AUDIO_BLOCK_SAMPLES; s++) {
        float v = synth_sample();
        buf[s * chans + 0] = v;
        if (chans >= 2) buf[s * chans + 1] = v;
        sample_counter++;
    }
}

void audio_update(void)
{
    if (!audio_ok || !audio_config_ok) return;
    u32 num_blocks = (u32)port_config.numBlocks;

    if (!init_filled) {
        for (u32 b = 0; b < num_blocks; b++) fill_block(b);
        write_pos = 0;
        init_filled = 1;
        return;
    }

    u64 read_block = *(u64*)(uintptr_t)port_config.readIndex;
    for (int i = 0; i < 3; i++) {
        if ((u64)write_pos == read_block) break;
        fill_block(write_pos);
        write_pos = (write_pos + 1) % num_blocks;
    }
}

void audio_play_sfx(int id)
{
    if (!audio_ok) return;
    if (mute_sfx) return;
    if (id == SFX_NONE) return;

    for (int i = 0; i < MAX_SFX; i++) {
        if (sfx[i].active) continue;
        sfx[i].active      = 1;
        sfx[i].elapsed     = 0.0f;
        sfx[i].phase       = 0.0f;
        sfx[i].noise_state = (uint32_t)(sample_counter + i * 12345 + 1);

        switch (id) {
            case SFX_MOVE:
                sfx[i].freq_start = 660.0f;  sfx[i].freq_end = 880.0f;
                sfx[i].duration = 0.05f;     sfx[i].volume   = 0.35f;
                sfx[i].waveform = 0; break;
            case SFX_PUSH:
                sfx[i].freq_start = 220.0f;  sfx[i].freq_end = 220.0f;
                sfx[i].duration = 0.10f;     sfx[i].volume   = 0.50f;
                sfx[i].waveform = 2; break;
            case SFX_UNDO:
                sfx[i].freq_start = 880.0f;  sfx[i].freq_end = 440.0f;
                sfx[i].duration = 0.15f;     sfx[i].volume   = 0.40f;
                sfx[i].waveform = 1; break;
            case SFX_WIN:
                sfx[i].freq_start = 523.25f; sfx[i].freq_end = 1046.5f;
                sfx[i].duration = 0.50f;     sfx[i].volume   = 0.50f;
                sfx[i].waveform = 0; break;
            case SFX_KILL:
                sfx[i].freq_start = 440.0f;  sfx[i].freq_end = 55.0f;
                sfx[i].duration = 0.40f;     sfx[i].volume   = 0.50f;
                sfx[i].waveform = 2; break;
            case SFX_RESET:
                sfx[i].freq_start = 523.25f; sfx[i].freq_end = 261.63f;
                sfx[i].duration = 0.20f;     sfx[i].volume   = 0.35f;
                sfx[i].waveform = 1; break;
            case SFX_RULE_ON:
                sfx[i].freq_start = 660.0f;  sfx[i].freq_end = 880.0f;
                sfx[i].duration = 0.20f;     sfx[i].volume   = 0.40f;
                sfx[i].waveform = 0; break;
            case SFX_RULE_OFF:
                sfx[i].freq_start = 880.0f;  sfx[i].freq_end = 660.0f;
                sfx[i].duration = 0.20f;     sfx[i].volume   = 0.40f;
                sfx[i].waveform = 0; break;
            default:
                sfx[i].active = 0; return;
        }
        return;
    }
}