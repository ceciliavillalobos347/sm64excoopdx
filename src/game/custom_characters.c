#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>

#include "custom_characters.h"
#include "characters.h"
#include "pc/fs/fs.h"
#include "pc/platform.h"
#include "pc/configfile.h"
#include "game/level_update.h"
#include "game/object_list_processor.h"
#include "engine/graph_node.h"
#include "data/dynos.cpp.h"

struct GraphNode* dynos_model_load_geo_from_file(const char* filePath);
void dynos_sound_load_folder(const char* folderPath);
void dynos_sound_reset_folder(void);
u8* dynos_texture_load_png(const char* pngPath);
struct CustomCharacterEntry gCustomCharacterList[MAX_CUSTOM_CHARACTERS];
int gCustomCharacterCount = 0;
int gSelectedCustomCharacterIndex = 0;

static const char* sVanillaFolders[CT_MAX] = {
    "mario",
    "luigi",
    "toad",
    "waluigi",
    "wario"
};

static void ensure_dir_exists(const char* path) {
    struct stat st = { 0 };
    if (stat(path, &st) == -1) {
        fs_sys_mkdir(path);
    }
}

static bool file_exists(const char* path) {
    struct stat st;
    return (stat(path, &st) == 0 && S_ISREG(st.st_mode));
}

static void register_character_folder(const char* rootDir, const char* folderName, bool isVanilla, enum CharacterType baseType) {
    if (gCustomCharacterCount >= MAX_CUSTOM_CHARACTERS) return;

    struct CustomCharacterEntry* entry = &gCustomCharacterList[gCustomCharacterCount];
    memset(entry, 0, sizeof(struct CustomCharacterEntry));

    snprintf(entry->folderName, sizeof(entry->folderName), "%s", folderName);
    snprintf(entry->basePath, sizeof(entry->basePath), "%s/%s", rootDir, folderName);
    snprintf(entry->geoPath, sizeof(entry->geoPath), "%s/actors/geo.bin", entry->basePath);
    snprintf(entry->soundPath, sizeof(entry->soundPath), "%s/sound", entry->basePath);
    snprintf(entry->iconPath, sizeof(entry->iconPath), "%s/textures/guston_player.rgba16.png", entry->basePath);

    if (isVanilla) {
        char subDir[512];
        ensure_dir_exists(entry->basePath);
        snprintf(subDir, sizeof(subDir), "%s/actors", entry->basePath);
        ensure_dir_exists(subDir);
        snprintf(subDir, sizeof(subDir), "%s/sound", entry->basePath);
        ensure_dir_exists(subDir);
        snprintf(subDir, sizeof(subDir), "%s/textures", entry->basePath);
        ensure_dir_exists(subDir);
    }

    entry->isVanillaBase = isVanilla;
    entry->baseType = baseType;
    entry->hasGeo = file_exists(entry->geoPath);
    entry->hasIcon = file_exists(entry->iconPath);

    struct stat stSound = { 0 };
    entry->hasSound = (stat(entry->soundPath, &stSound) == 0 && S_ISDIR(stSound.st_mode));

    gCustomCharacterCount++;
}

void custom_characters_init(void) {
    gCustomCharacterCount = 0;

    char rootDir[512];
    snprintf(rootDir, sizeof(rootDir), "%s/.characters", fs_get_write_path(""));
    ensure_dir_exists(rootDir);

    for (int i = 0; i < CT_MAX; i++) {
        register_character_folder(rootDir, sVanillaFolders[i], true, (enum CharacterType)i);
    }

    DIR* dir = opendir(rootDir);
    if (dir != NULL) {
        struct dirent* ent;
        while ((ent = readdir(dir)) != NULL) {
            if (ent->d_name[0] == '.') continue;

            bool isBase = false;
            for (int i = 0; i < CT_MAX; i++) {
                if (strcasecmp(ent->d_name, sVanillaFolders[i]) == 0) {
                    isBase = true;
                    break;
                }
            }
            if (isBase) continue;

            char fullFolder[512];
            snprintf(fullFolder, sizeof(fullFolder), "%s/%s", rootDir, ent->d_name);
            struct stat st = { 0 };
            if (stat(fullFolder, &st) == 0 && S_ISDIR(st.st_mode)) {
                register_character_folder(rootDir, ent->d_name, false, CT_MARIO);
            }
        }
        closedir(dir);
    }
}

void custom_characters_apply(int index) {
    if (index < 0 || index >= gCustomCharacterCount) index = 0;
    gSelectedCustomCharacterIndex = index;

    struct CustomCharacterEntry* entry = &gCustomCharacterList[index];
    configPlayerModel = entry->baseType;

    if (entry->hasGeo) {
        entry->customGeoNode = dynos_model_load_geo_from_file(entry->geoPath);
    } else {
        entry->customGeoNode = NULL;
    }

    if (entry->hasSound) {
        dynos_sound_load_folder(entry->soundPath);
    } else {
        dynos_sound_reset_folder();
    }

    if (entry->hasIcon) {
        entry->customIconTexture = NULL;
    } else {
        entry->customIconTexture = NULL;
    }

    if (gMarioState != NULL && gMarioState->marioObj != NULL && entry->customGeoNode != NULL) {
        gMarioState->marioObj->header.gfx.sharedChild = entry->customGeoNode;
    }
}

const u8* custom_characters_get_active_life_icon(void) {
    if (gSelectedCustomCharacterIndex >= 0 && gSelectedCustomCharacterIndex < gCustomCharacterCount) {
        return gCustomCharacterList[gSelectedCustomCharacterIndex].customIconTexture;
    }
    return NULL;
}

struct GraphNode* custom_characters_get_active_geo(void) {
    if (gSelectedCustomCharacterIndex >= 0 && gSelectedCustomCharacterIndex < gCustomCharacterCount) {
        return gCustomCharacterList[gSelectedCustomCharacterIndex].customGeoNode;
    }
    return NULL;
}
