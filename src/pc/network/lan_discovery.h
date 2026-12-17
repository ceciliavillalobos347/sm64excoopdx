#ifndef LAN_DISCOVERY_H
#define LAN_DISCOVERY_H

#include <PR/ultratypes.h>
#include <stdbool.h>

#define LAN_DISCOVERY_PORT 7778
#define MAX_LAN_ROOMS 16
#define ROOM_PASS_LEN 4

struct LanRoomEntry {
    char hostName[64];
    char roomCode[ROOM_PASS_LEN + 1];
    char ipAddress[64];
    u16 gamePort;
    u8 playerCount;
    u8 maxPlayers;
    f32 lastSeenTimer;
    bool active;
};

extern struct LanRoomEntry gLanRooms[MAX_LAN_ROOMS];
extern char gLocalRoomPassword[ROOM_PASS_LEN + 1];

void lan_discovery_init(void);
void lan_discovery_update(void);
void lan_discovery_set_password(const char* pass4);
int lan_discovery_get_matching_rooms(const char* pass4, struct LanRoomEntry* outList, int maxOut);

#endif
