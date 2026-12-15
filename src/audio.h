#ifndef AUDIO_H_
#define AUDIO_H_

#include <stdint.h>

int  audio_init(void);
void audio_shutdown(void);
void audio_update(void);
void audio_play_sfx(int id);

/* IDs de SFX */
#define SFX_NONE    0
#define SFX_MOVE    1
#define SFX_PUSH    2
#define SFX_UNDO    3
#define SFX_WIN     4
#define SFX_KILL    5
#define SFX_RESET   6
#define SFX_RULE_ON 7
#define SFX_RULE_OFF 8

#endif