#ifndef CUSTOM_CHARACTERS_H
#define CUSTOM_CHARACTERS_H

#include <PR/ultratypes.h>
#include <stdbool.h>
#include "characters.h"

#define MAX_CUSTOM_CHARACTERS 32

struct CustomCharacterEntry {
    char folderName[64];
    char basePath[512];
    char geoPath[512];
    char soundPath[512];
    char iconPath[512];
    bool hasGeo;
    bool hasSound;
    bool hasIcon;
    bool isVanillaBase;
    enum CharacterType baseType;
    struct GraphNode* customGeoNode;
    u8* customIconTexture;
};

extern struct CustomCharacterEntry gCustomCharacterList[MAX_CUSTOM_CHARACTERS];
extern int gCustomCharacterCount;
extern int gSelectedCustomCharacterIndex;

void custom_characters_init(void);
void custom_characters_apply(int index);
const u8* custom_characters_get_active_life_icon(void);
struct GraphNode* custom_characters_get_active_geo(void);

#endif
