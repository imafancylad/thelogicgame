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

/* --- Notas y melodía --- */
static const float NOTES[] = {
    523.25f, 554.37f, 587.33f, 622.25f, 659.25f, 698.46f, 739.99f, 783.99f,
    830.61f, 880.00f, 932.33f, 987.77f,
    1046.50f, 1108.73f, 1174.66f, 1244.51f, 1318.51f
};
#define NUM_NOTES ((int)(sizeof(NOTES)/sizeof(NOTES[0])))

static const int MELODY[] = { 0, 4, 7, 12, 7, 4, 0, 4, 7, 12, 7, 4, 0, -1, -1, -1 };
#define MELODY_LEN ((int)(sizeof(MELODY)/sizeof(MELODY[0])))

static const int BASS[] = { 0, 0, 0, 0, -5, -5, -5, -5 };
#define BASS_LEN ((int)(sizeof(BASS)/sizeof(BASS[0])))

#define NOTE_DURATION 12000

static float melody_phase = 0.0f;
static float bass_phase = 0.0f;
static int   last_melody_note = -1;
static int   last_bass_note = -1;
static float bass_freq = 130.81f;

/* --- SFX --- */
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

    /* Melodía */
    {
        uint32_t note_idx = sample_counter / NOTE_DURATION;
        int mel_idx = (int)(note_idx % MELODY_LEN);
        int note = MELODY[mel_idx];
        if (note >= 0 && note < NUM_NOTES) {
            if (mel_idx != last_melody_note) {
                melody_phase = 0.0f;
                last_melody_note = mel_idx;
            }
            float freq = NOTES[note];
            melody_phase += freq / (float)SAMPLE_RATE;
            if (melody_phase >= 1.0f) melody_phase -= 1.0f;
            uint32_t note_pos = sample_counter % NOTE_DURATION;
            float env = 1.0f - (float)note_pos / (float)NOTE_DURATION;
            env = env * env;
            out += square_wave(melody_phase) * env * 0.12f;
        }
    }

    /* Bajo */
    {
        uint32_t bass_idx = sample_counter / (NOTE_DURATION * 2);
        int bidx = (int)(bass_idx % BASS_LEN);
        int bnote = BASS[bidx];
        if (bidx != last_bass_note) {
            bass_freq = NOTES[0] * powf(2.0f, (float)bnote / 12.0f) * 0.25f;
            last_bass_note = bidx;
        }
        bass_phase += bass_freq / (float)SAMPLE_RATE;
        if (bass_phase >= 1.0f) bass_phase -= 1.0f;
        out += triangle_wave(bass_phase) * 0.10f;
    }

    /* SFX */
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
    printf("audio: OK (port %u, level=1.0)\n", audio_port_num);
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

    /* Primera llamada: llenar todo el buffer */
    if (!init_filled) {
        for (u32 b = 0; b < num_blocks; b++) {
            fill_block(b);
        }
        write_pos = 0;
        init_filled = 1;
        return;
    }

    /* Leer el índice de lectura como u64 (dirección almacenada en readIndex) */
    u64 read_block = *(u64*)(uintptr_t)port_config.readIndex;

    /* Escribir hasta 3 bloques, sin adelantar al bloque que lee el mixer */
    for (int i = 0; i < 3; i++) {
        if ((u64)write_pos == read_block) break;   /* buffer lleno */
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