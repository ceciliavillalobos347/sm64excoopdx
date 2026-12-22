#include "voice_chat.h"

bool gVoiceMicMuted = true;
bool gPlayerVoiceMuted[MAX_PLAYERS] = { false };
bool gPlayerSfxMuted[MAX_PLAYERS] = { false };

void voice_chat_init(void) {
    gVoiceMicMuted = true;
    for (int i = 0; i < MAX_PLAYERS; i++) {
        gPlayerVoiceMuted[i] = false;
        gPlayerSfxMuted[i] = false;
    }
}

void voice_chat_toggle_mic_mute(void) {
    gVoiceMicMuted = !gVoiceMicMuted;
}

void voice_chat_toggle_player_voice_mute(u8 localIndex) {
    if (localIndex < MAX_PLAYERS) {
        gPlayerVoiceMuted[localIndex] = !gPlayerVoiceMuted[localIndex];
    }
}

void voice_chat_toggle_player_sfx_mute(u8 localIndex) {
    if (localIndex < MAX_PLAYERS) {
        gPlayerSfxMuted[localIndex] = !gPlayerSfxMuted[localIndex];
    }
}
