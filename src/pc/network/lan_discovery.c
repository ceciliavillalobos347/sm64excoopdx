#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "lan_discovery.h"
#include "network.h"
#include "pc/configfile.h"

#define LAN_MAGIC "SM64DX_LAN"

struct LanRoomEntry gLanRooms[MAX_LAN_ROOMS];
char gLocalRoomPassword[ROOM_PASS_LEN + 1] = "1234";

static int sDiscoverySock = -1;
static f32 sBroadcastTimer = 0.0f;

void lan_discovery_init(void) {
    if (sDiscoverySock >= 0) return;

    sDiscoverySock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sDiscoverySock < 0) return;

    int broadcastEnable = 1;
    setsockopt(sDiscoverySock, SOL_SOCKET, SO_BROADCAST, &broadcastEnable, sizeof(broadcastEnable));

    int reuseAddr = 1;
    setsockopt(sDiscoverySock, SOL_SOCKET, SO_REUSEADDR, &reuseAddr, sizeof(reuseAddr));

    int flags = fcntl(sDiscoverySock, F_GETFL, 0);
    fcntl(sDiscoverySock, F_SETFL, flags | O_NONBLOCK);

    struct sockaddr_in bindAddr;
    memset(&bindAddr, 0, sizeof(bindAddr));
    bindAddr.sin_family = AF_INET;
    bindAddr.sin_addr.s_addr = htonl(INADDR_ANY);
    bindAddr.sin_port = htons(LAN_DISCOVERY_PORT);

    bind(sDiscoverySock, (struct sockaddr*)&bindAddr, sizeof(bindAddr));
    memset(gLanRooms, 0, sizeof(gLanRooms));
}

void lan_discovery_set_password(const char* pass4) {
    if (!pass4) return;
    memset(gLocalRoomPassword, 0, sizeof(gLocalRoomPassword));
    strncpy(gLocalRoomPassword, pass4, ROOM_PASS_LEN);
}

static void lan_discovery_send_beacon(void) {
    if (sDiscoverySock < 0 || gNetworkType != NT_SERVER) return;
    if (strlen(gLocalRoomPassword) != ROOM_PASS_LEN) return;

    char packet[256];
    u8 count = 0;
    for (int i = 0; i < MAX_PLAYERS; i++) {
        if (gNetworkPlayers[i].connected) count++;
    }

    snprintf(packet, sizeof(packet), "%s|%s|%s|%u|%u|%u",
             LAN_MAGIC,
             gLocalRoomPassword,
             configPlayerName,
             (unsigned int)configHostPort,
             (unsigned int)count,
             (unsigned int)gServerSettings.maxPlayers);

    struct sockaddr_in bcastAddr;
    memset(&bcastAddr, 0, sizeof(bcastAddr));
    bcastAddr.sin_family = AF_INET;
    bcastAddr.sin_addr.s_addr = htonl(INADDR_BROADCAST);
    bcastAddr.sin_port = htons(LAN_DISCOVERY_PORT);

    sendto(sDiscoverySock, packet, strlen(packet), 0, (struct sockaddr*)&bcastAddr, sizeof(bcastAddr));
}

void lan_discovery_update(void) {
    if (sDiscoverySock < 0) {
        lan_discovery_init();
        if (sDiscoverySock < 0) return;
    }

    // Enviar anuncio cada 1 segundo si somos anfitrión de una sala
    sBroadcastTimer += 1.0f / 30.0f;
    if (sBroadcastTimer >= 1.0f) {
        sBroadcastTimer = 0.0f;
        lan_discovery_send_beacon();
    }

    // Reducir tiempo de vida de salas detectadas y limpiar las que cerraron
    for (int i = 0; i < MAX_LAN_ROOMS; i++) {
        if (gLanRooms[i].active) {
            gLanRooms[i].lastSeenTimer -= 1.0f / 30.0f;
            if (gLanRooms[i].lastSeenTimer <= 0.0f) {
                gLanRooms[i].active = false;
            }
        }
    }

    // Escuchar paquetes UDP entrantes de salas cercanas sin internet
    char buf[256];
    struct sockaddr_in senderAddr;
    socklen_t addrLen = sizeof(senderAddr);

    while (true) {
        int len = recvfrom(sDiscoverySock, buf, sizeof(buf) - 1, 0, (struct sockaddr*)&senderAddr, &addrLen);
        if (len <= 0) break;
        buf[len] = '\0';

        if (strncmp(buf, LAN_MAGIC "|", strlen(LAN_MAGIC) + 1) != 0) continue;

        char* savePtr = NULL;
        strtok_r(buf, "|", &savePtr); // magic
        char* code = strtok_r(NULL, "|", &savePtr);
        char* hostName = strtok_r(NULL, "|", &savePtr);
        char* portStr = strtok_r(NULL, "|", &savePtr);
        char* countStr = strtok_r(NULL, "|", &savePtr);
        char* maxStr = strtok_r(NULL, "|", &savePtr);

        if (!code || !hostName || !portStr || !countStr || !maxStr) continue;

        const char* senderIp = inet_ntoa(senderAddr.sin_addr);
        u16 gamePort = (u16)atoi(portStr);

        int slot = -1;
        for (int i = 0; i < MAX_LAN_ROOMS; i++) {
            if (gLanRooms[i].active && strcmp(gLanRooms[i].ipAddress, senderIp) == 0 && gLanRooms[i].gamePort == gamePort) {
                slot = i;
                break;
            }
            if (!gLanRooms[i].active && slot == -1) {
                slot = i;
            }
        }

        if (slot != -1) {
            gLanRooms[slot].active = true;
            strncpy(gLanRooms[slot].roomCode, code, ROOM_PASS_LEN);
            gLanRooms[slot].roomCode[ROOM_PASS_LEN] = '\0';
            strncpy(gLanRooms[slot].hostName, hostName, sizeof(gLanRooms[slot].hostName) - 1);
            strncpy(gLanRooms[slot].ipAddress, senderIp, sizeof(gLanRooms[slot].ipAddress) - 1);
            gLanRooms[slot].gamePort = gamePort;
            gLanRooms[slot].playerCount = (u8)atoi(countStr);
            gLanRooms[slot].maxPlayers = (u8)atoi(maxStr);
            gLanRooms[slot].lastSeenTimer = 3.5f;
        }
    }
}

int lan_discovery_get_matching_rooms(const char* pass4, struct LanRoomEntry* outList, int maxOut) {
    if (!pass4 || strlen(pass4) != ROOM_PASS_LEN) return 0;
    int found = 0;
    for (int i = 0; i < MAX_LAN_ROOMS && found < maxOut; i++) {
        if (gLanRooms[i].active && strcasecmp(gLanRooms[i].roomCode, pass4) == 0) {
            outList[found++] = gLanRooms[i];
        }
    }
    return found;
}
