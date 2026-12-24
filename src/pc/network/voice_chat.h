#ifndef VOICE_CHAT_H
#define VOICE_CHAT_H

#include <PR/ultratypes.h>
#include <stdbool.h>

#ifndef MAX_PLAYERS
#define MAX_PLAYERS 16
#endif

extern bool gVoiceMicMuted;
extern bool gPlayerVoiceMuted[MAX_PLAYERS];
extern bool gPlayerSfxMuted[MAX_PLAYERS];

void voice_chat_init(void);
void voice_chat_toggle_mic_mute(void);
void voice_chat_toggle_player_voice_mute(u8 localIndex);
void voice_chat_toggle_player_sfx_mute(u8 localIndex);

#endif
