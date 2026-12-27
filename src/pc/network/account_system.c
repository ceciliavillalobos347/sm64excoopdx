#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <curl/curl.h>
#include "account_system.h"
#include "pc/fs/fs.h"
#include "pc/configfile.h"

u32 gLocalNumericId = 1000;
char gLocalAccountId[MAX_ACCOUNT_ID_LEN] = "ID-1000";
bool gLocalIsAdmin = false;
bool gLocalCanPublishMods = false;

static struct BanRecord sBanRecords[MAX_BANNED_ACCOUNTS];
static int sBanCount = 0;

// Cambia esta URL cuando enciendas tu bot de Discord
#define BOT_API_BASE_URL "https://ex-coop-central-bot-2.onrender.com"

static u32 fnv1a_hash(const char* str) {
    u32 hash = 2166136261u;
    while (*str) {
        hash ^= (u8)(*str++);
        hash *= 16777619u;
    }
    return hash;
}

static u32 compute_persistent_user_id(const char* seed) {
    u32 h = fnv1a_hash(seed);
    u32 id = (h % 899900u) + 100u;
    if (id == ADMIN_RESERVED_ID) id = 11;
    return id;
}

static void account_system_save_bans(void) {
    char path[512];
    snprintf(path, sizeof(path), "%s/banned_ids.txt", fs_get_write_path(""));
    FILE* f = fopen(path, "w");
    if (!f) return;

    int64_t now = (int64_t)time(NULL);
    for (int i = 0; i < sBanCount; i++) {
        if (sBanRecords[i].expireUnixTimestamp == 0 || sBanRecords[i].expireUnixTimestamp > now) {
            fprintf(f, "%u:%lld\n", sBanRecords[i].numericId, (long long)sBanRecords[i].expireUnixTimestamp);
        }
    }
    fclose(f);
}

static void account_system_load_bans(void) {
    sBanCount = 0;
    char path[512];
    snprintf(path, sizeof(path), "%s/banned_ids.txt", fs_get_write_path(""));
    FILE* f = fopen(path, "r");
    if (!f) return;

    char line[128];
    int64_t now = (int64_t)time(NULL);
    while (fgets(line, sizeof(line), f) && sBanCount < MAX_BANNED_ACCOUNTS) {
        u32 id = 0;
        long long expTs = 0;
        if (sscanf(line, "%u:%lld", &id, &expTs) == 2 && id >= 100) {
            if (expTs == 0 || expTs > now) {
                sBanRecords[sBanCount].numericId = id;
                sBanRecords[sBanCount].expireUnixTimestamp = (int64_t)expTs;
                sBanCount++;
            }
        }
    }
    fclose(f);
}

static void account_system_save_state(void) {
    char path[512];
    snprintf(path, sizeof(path), "%s/.account_state", fs_get_write_path(""));
    FILE* f = fopen(path, "w");
    if (!f) return;
    fprintf(f, "%u\n%d\n", gLocalNumericId, gLocalIsAdmin ? 1 : 0);
    fclose(f);
}

void account_system_init(void) {
    account_system_load_bans();

    char path[512];
    snprintf(path, sizeof(path), "%s/.account_state", fs_get_write_path(""));
    FILE* f = fopen(path, "r");
    if (f) {
        char line[64];
        if (fgets(line, sizeof(line), f)) gLocalNumericId = (u32)strtoul(line, NULL, 10);
        if (fgets(line, sizeof(line), f)) gLocalIsAdmin = (atoi(line) == 1);
        fclose(f);
    } else {
    if (gLocalNumericId == 0) {
        gLocalNumericId = 100 + (rand() % 90000);
        gLocalIsAdmin = false;
        gLocalCanPublishMods = false;
    }
    if (gLocalNumericId == 10) {
        gLocalIsAdmin = true;
        gLocalCanPublishMods = true;
    }
        char randSeed[64];
        snprintf(randSeed, sizeof(randSeed), "SM64DX_%08X_%08X", (unsigned int)rand(), (unsigned int)rand());
        gLocalNumericId = compute_persistent_user_id(randSeed);
        gLocalIsAdmin = false;
        account_system_save_state();
    }

    if (!gLocalIsAdmin && gLocalNumericId == ADMIN_RESERVED_ID) {
        gLocalNumericId = 1001;
    }
    if (gLocalIsAdmin) {
        gLocalCanPublishMods = true;
    }
    snprintf(gLocalAccountId, sizeof(gLocalAccountId), "ID-%u", gLocalNumericId);
}

void account_system_set_hardware_id(const char* androidHwId) {
    if (!androidHwId || strlen(androidHwId) < 4) return;

    // Pega aquí el ANDROID_ID de 16 caracteres de tu tablet para ser Admin (ID 10)
    if (strcasecmp(androidHwId, "192.168.1.45") == 0) {
        gLocalIsAdmin = true;
        gLocalCanPublishMods = true;
        gLocalNumericId = ADMIN_RESERVED_ID;
        snprintf(gLocalAccountId, sizeof(gLocalAccountId), "ID-10");
    } else {
        gLocalIsAdmin = false;
        gLocalNumericId = compute_persistent_user_id(androidHwId);
        snprintf(gLocalAccountId, sizeof(gLocalAccountId), "ID-%u", gLocalNumericId);
    }
    account_system_save_state();
}

void account_system_ban_id_duration(u32 numericId, int64_t durationSeconds) {
    if (numericId == ADMIN_RESERVED_ID) return;
    int64_t expTs = (durationSeconds <= 0) ? 0 : ((int64_t)time(NULL) + durationSeconds);

    for (int i = 0; i < sBanCount; i++) {
        if (sBanRecords[i].numericId == numericId) {
            sBanRecords[i].expireUnixTimestamp = expTs;
            account_system_save_bans();
            return;
        }
    }
    if (sBanCount < MAX_BANNED_ACCOUNTS) {
        sBanRecords[sBanCount].numericId = numericId;
        sBanRecords[sBanCount].expireUnixTimestamp = expTs;
        sBanCount++;
        account_system_save_bans();
    }
}

void account_system_unban_id(u32 numericId) {
    for (int i = 0; i < sBanCount; i++) {
        if (sBanRecords[i].numericId == numericId) {
            for (int j = i; j < sBanCount - 1; j++) {
                sBanRecords[j] = sBanRecords[j + 1];
            }
            sBanCount--;
            account_system_save_bans();
            break;
        }
    }
}

int64_t account_system_get_ban_remaining_seconds(u32 numericId) {
    if (numericId == ADMIN_RESERVED_ID) return 0;
    int64_t now = (int64_t)time(NULL);

    for (int i = 0; i < sBanCount; i++) {
        if (sBanRecords[i].numericId == numericId) {
            if (sBanRecords[i].expireUnixTimestamp == 0) return -1;
            int64_t rem = sBanRecords[i].expireUnixTimestamp - now;
            if (rem <= 0) {
                account_system_unban_id(numericId);
                return 0;
            }
            return rem;
        }
    }
    return 0;
}

bool account_system_is_banned(u32 numericId) {
    return (account_system_get_ban_remaining_seconds(numericId) != 0);
}

static size_t curl_ban_sync_cb(void* ptr, size_t size, size_t nmemb, void* userdata) {
    size_t total = size * nmemb;
    char* buf = (char*)malloc(total + 1);
    if (!buf) return total;
    memcpy(buf, ptr, total);
    buf[total] = '\0';

    char* savePtr = NULL;
    char* line = strtok_r(buf, "\r\n", &savePtr);
    while (line != NULL) {
        if (strncmp(line, "MOD_PERM:", 9) == 0) {
            gLocalCanPublishMods = (atoi(line + 9) == 1) || gLocalIsAdmin;
            line = strtok_r(NULL, "\r\n", &savePtr);
            continue;
        }
        u32 id = 0;
        long long remSec = 0;
        if (sscanf(line, "%u:%lld", &id, &remSec) == 2 && id >= 100) {
            if (remSec == 0) {
                account_system_unban_id(id);
            } else if (remSec < 0) {
                account_system_ban_id_duration(id, 0);
            } else {
                account_system_ban_id_duration(id, (int64_t)remSec);
            }
        }
        line = strtok_r(NULL, "\r\n", &savePtr);
    }
    free(buf);
    return total;
}

void account_system_sync_with_discord_bot(void) {
    CURL* curl = curl_easy_init();
    if (!curl) return;

    char url[512];
    char* escapedName = curl_easy_escape(curl, configPlayerName, 0);
    snprintf(url, sizeof(url), "%s/sync?id=%u&name=%s",
             BOT_API_BASE_URL,
             gLocalNumericId,
             escapedName ? escapedName : "Player");
    if (escapedName) curl_free(escapedName);

    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 3L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, curl_ban_sync_cb);
    curl_easy_perform(curl);
    curl_easy_cleanup(curl);
}
