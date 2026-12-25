#include "dynos.cpp.h"

extern "C" {
#include "pc/gfx/gfx_pc.h"
#include "game/custom_characters.h"
}

extern "C" struct GraphNode* dynos_model_load_geo_from_file(UNUSED const char* filePath) {
    return NULL;
}

extern "C" void dynos_sound_load_folder(UNUSED const char* folderPath) {
}

extern "C" void dynos_sound_reset_folder(void) {
}

extern "C" u8* dynos_texture_load_png(UNUSED const char* pngPath) {
    return NULL;
}
