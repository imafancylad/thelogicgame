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

/* Notas de la melodía: A3 (220Hz) a C6 (1046Hz), cromático.
   Índices útiles: 12=A4, 15=C5, 19=E5, 22=G5, 24=A5, 26=B5, 27=C6 */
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

/* Notas de bajo: A1 (55Hz) a A3 (220Hz), cromático.
   Índices: 8=F2, 10=10=G2, 12=A2, 15=C3, 17=D3, 19=E3 */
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

/* Melodía: 4 compases de 8 corcheas. Am - F - G - Am. Loop de 8s. */
static const int MELODY[] = {
    /* Bar 1 (Am): A4 C5 E5 A5 G5 E5 C5 E5 */
    12, 15, 19, 24, 22, 19, 15, 19,
    /* Bar 2 (F):  F5 A5 C6 A5 G5 F5 E5 D5 */
    20, 24, 27, 24, 22, 20, 19, 17,
    /* Bar 3 (G):  G5 B5 A5 G5 F5 E5 D5 C5 */
    22, 26, 24, 22, 20, 19, 17, 15,
    /* Bar 4 (Am): A4 C5 E5 A5 _ G5 E5 _ (resolución con silencios) */
    12, 15, 19, 24, -1, 22, 19, -1,
};
#define MELODY_LEN ((int)(sizeof(MELODY)/sizeof(MELODY[0])))

/* Bajo: patrón tónica-quinta (A2-E3, F2-C3, G2-D3, A2-E3). Loop de 8s. */
static const int BASS[] = {
    12, 19, 12, 19,   /* Am */
     8, 15,  8, 15,   /* F  */
    10, 17, 10, 17,   /* G  */
    12, 19, 12, 19,   /* Am */
};
#define BASS_LEN ((int)(sizeof(BASS)/sizeof(BASS[0])))

/* Pad: quintas sostenidas de cada acorde (E4, C4, D4, E4). 2s cada una. */
static const int PAD[] = { 7, 3, 5, 7 };
#define PAD_LEN ((int)(sizeof(PAD)/sizeof(PAD[0])))

#define MELODY_DURATION  12000   /* 0.25s = corchea a 120 BPM */
#define BASS_DURATION    24000   /* 0.5s  = negra a 120 BPM */
#define PAD_DURATION     96000   /* 2.0s  = compás entero */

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

static float synth_sample(void)
{
    float out = 0.0f;

    /* === MELODÍA (square, corcheas) === */
    {
        uint32_t note_idx = sample_counter / MELODY_DURATION;
        int idx = (int)(note_idx % MELODY_LEN);
        if (idx != last_melody_note) {
            melody_phase = 0.0f;
            last_melody_note = idx;
        }
        int note = MELODY[idx];
        if (note >= 0 && note < NUM_NOTES) {
            float freq = NOTES[note];
            melody_phase += freq / (float)SAMPLE_RATE;
            if (melody_phase >= 1.0f) melody_phase -= 1.0f;
            uint32_t note_pos = sample_counter % MELODY_DURATION;
            float env = 1.0f - (float)note_pos / (float)MELODY_DURATION;
            env = env * env;
            out += square_wave(melody_phase) * env * 0.11f;
        }
    }

    /* === BAJO (triangle, negras) === */
    {
        uint32_t note_idx = sample_counter / BASS_DURATION;
        int idx = (int)(note_idx % BASS_LEN);
        if (idx != last_bass_note) {
            bass_phase = 0.0f;
            last_bass_note = idx;
        }
        int note = BASS[idx];
        if (note >= 0 && note < NUM_BASS_NOTES) {
            float freq = BASS_NOTES[note];
            bass_phase += freq / (float)SAMPLE_RATE;
            if (bass_phase >= 1.0f) bass_phase -= 1.0f;
            uint32_t note_pos = sample_counter % BASS_DURATION;
            float env = 1.0f - (float)note_pos / (float)BASS_DURATION;
            env = env * env;
            out += triangle_wave(bass_phase) * env * 0.14f;
        }
    }

    /* === PAD (triangle, sostenido, quintas del acorde) === */
    {
        uint32_t note_idx = sample_counter / PAD_DURATION;
        int idx = (int)(note_idx % PAD_LEN);
        if (idx != last_pad_note) {
            pad_phase = 0.0f;
            last_pad_note = idx;
        }
        int note = PAD[idx];
        if (note >= 0 && note < NUM_NOTES) {
            float freq = NOTES[note];
            pad_phase += freq / (float)SAMPLE_RATE;
            if (pad_phase >= 1.0f) pad_phase -= 1.0f;
            uint32_t note_pos = sample_counter % PAD_DURATION;
            float env = 1.0f;
            if (note_pos < 24000)
                env = (float)note_pos / 24000.0f;
            if (note_pos > PAD_DURATION - 24000)
                env = (float)(PAD_DURATION - note_pos) / 24000.0f;
            out += triangle_wave(pad_phase) * env * 0.07f;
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