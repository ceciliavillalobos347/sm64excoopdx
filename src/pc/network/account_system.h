#ifndef ACCOUNT_SYSTEM_H
#define ACCOUNT_SYSTEM_H

#include <PR/ultratypes.h>
#include <stdbool.h>
#include <stdint.h>

#define ADMIN_RESERVED_ID 10
#define MAX_ACCOUNT_ID_LEN 64
#define MAX_BANNED_ACCOUNTS 512

struct BanRecord {
    u32 numericId;
    int64_t expireUnixTimestamp;
};

extern u32 gLocalNumericId;
extern char gLocalAccountId[MAX_ACCOUNT_ID_LEN];
extern bool gLocalIsAdmin;
extern bool gLocalCanPublishMods;

void account_system_init(void);
void account_system_set_hardware_id(const char* androidHwId);
void account_system_sync_with_discord_bot(void);
bool account_system_is_banned(u32 numericId);
int64_t account_system_get_ban_remaining_seconds(u32 numericId);
void account_system_ban_id_duration(u32 numericId, int64_t durationSeconds);
void account_system_unban_id(u32 numericId);

#endif
