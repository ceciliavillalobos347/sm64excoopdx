#include "dynos.cpp.h"
extern "C" {
#include "pc/gfx/gfx_pc.h"
#include "game/custom_characters.h"
}

static String sActiveCustomSoundFolder = "";

extern "C" struct GraphNode* dynos_model_load_geo_from_file(const char* filePath) {
    if (!filePath || !fs_sys_file_exists(filePath)) return NULL;

    DataNode<GraphNode>* node = DynOS_Geo_LoadFromBinary(filePath, "custom_char_geo");
    if (node != NULL && node->mData != NULL) {
        return node->mData;
    }
    return NULL;
}

extern "C" void dynos_sound_load_folder(const char* folderPath) {
    if (!folderPath) return;
    sActiveCustomSoundFolder = folderPath;
    DynOS_Audio_LoadCustomFolder(folderPath);
}

extern "C" void dynos_sound_reset_folder(void) {
    sActiveCustomSoundFolder = "";
    DynOS_Audio_ResetCustomFolder();
}

extern "C" u8* dynos_texture_load_png(const char* pngPath) {
    if (!pngPath || !fs_sys_file_exists(pngPath)) return NULL;

    s32 w = 0, h = 0;
    return DynOS_Gfx_LoadTextureFromPng(pngPath, &w, &h);
}
