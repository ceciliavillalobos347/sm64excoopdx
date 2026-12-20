#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <curl/curl.h>
#include "djui.h"
#include "djui_panel.h"
#include "djui_panel_menu.h"
#include "djui_panel_mod_store.h"
#include "pc/network/account_system.h"
#include "pc/fs/fs.h"
#include "pc/configfile.h"

#define BOT_API_BASE_URL "https://ex-coop-central-bot-2.onrender.com"
#define MAX_STORE_MODS 32

struct StoreModEntry {
    char name[64];
    char author[64];
    char fileName[128];
    char downloadUrl[256];
};

static struct StoreModEntry sStoreMods[MAX_STORE_MODS];
static int sStoreModCount = 0;
static struct DjuiText* sBanTimerText = NULL;
static struct DjuiBase* sStoreListBody = NULL;

// --- PANTALLA DE TEMPORIZADOR DE BAN EN VIVO ---
static void djui_panel_ban_screen_on_render_pre(struct DjuiBase* base, UNUSED bool* skipRender) {
    int64_t rem = account_system_get_ban_remaining_seconds(gLocalNumericId);
    if (rem == 0) {
        djui_panel_menu_back(base);
        return;
    }
    if (sBanTimerText != NULL) {
        char buf[220];
        if (rem < 0) {
            snprintf(buf, sizeof(buf), "BANEADO PERMANENTEMENTE EN EX COOP CENTRAL\nTu ID: %s (Revisa canal #bans en Discord)", gLocalAccountId);
        } else {
            int64_t days = rem / 86400;
            int64_t hours = (rem % 86400) / 3600;
            int64_t mins = (rem % 3600) / 60;
            int64_t secs = rem % 60;
            snprintf(buf, sizeof(buf), "BANEADO EN EX COOP CENTRAL (%s)\nTiempo restante: %02lldd : %02lldh : %02lldm : %02llds",
                     gLocalAccountId, (long long)days, (long long)hours, (long long)mins, (long long)secs);
        }
        djui_text_set_text(sBanTimerText, buf);
    }
}

void djui_panel_ban_screen_create(struct DjuiBase* caller) {
    struct DjuiThreePanel* panel = djui_panel_menu_create("CUENTA SUSPENDIDA", false);
    panel->base.on_render_pre = djui_panel_ban_screen_on_render_pre;
    struct DjuiBase* body = djui_three_panel_get_body(panel);

    sBanTimerText = djui_text_create(body, "Calculando tiempo de baneo...");
    djui_base_set_size_type(&sBanTimerText->base, DJUI_SVT_RELATIVE, DJUI_SVT_ABSOLUTE);
    djui_base_set_size(&sBanTimerText->base, 1.0f, 95.0f);
    djui_base_set_color(&sBanTimerText->base, 255, 80, 80, 255);

    djui_panel_add(caller, panel, NULL);
}

// --- DESCARGA E INSTALACION DE MODS EN user/mods/ ---
static size_t curl_write_file_cb(void* ptr, size_t size, size_t nmemb, void* stream) {
    return fwrite(ptr, size, nmemb, (FILE*)stream);
}

static void mod_store_download_click(struct DjuiBase* caller) {
    int idx = (int)caller->tag;
    if (idx < 0 || idx >= sStoreModCount) return;

    char outPath[512];
    snprintf(outPath, sizeof(outPath), "%s/mods/%s", fs_get_write_path(""), sStoreMods[idx].fileName);

    CURL* curl = curl_easy_init();
    if (!curl) return;
    FILE* fp = fopen(outPath, "wb");
    if (!fp) {
        curl_easy_cleanup(curl);
        return;
    }

    curl_easy_setopt(curl, CURLOPT_URL, sStoreMods[idx].downloadUrl);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, curl_write_file_cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, fp);
    CURLcode res = curl_easy_perform(curl);
    fclose(fp);
    curl_easy_cleanup(curl);

    if (res == CURLE_OK) {
        djui_popup_create("Mod instalado en user/mods/! Activalo en Mods.", 3);
    } else {
        djui_popup_create("Error al descargar el mod.", 3);
    }
}

// --- PUBLICAR CARPETA DE MOD ---
static void mod_store_publish_folder_click(struct DjuiBase* caller) {
    struct DjuiButton* btn = (struct DjuiButton*)caller;
    const char* folderName = btn->text->message;

    CURL* curl = curl_easy_init();
    if (curl) {
        char url[512];
        char* escMod = curl_easy_escape(curl, folderName, 0);
        char* escAuthor = curl_easy_escape(curl, configPlayerName, 0);
        snprintf(url, sizeof(url), "%s/publish_mod?id=%u&author=%s&mod=%s",
                 BOT_API_BASE_URL, gLocalNumericId,
                 escAuthor ? escAuthor : "Creator",
                 escMod ? escMod : "Mod");
        if (escMod) curl_free(escMod);
        if (escAuthor) curl_free(escAuthor);

        curl_easy_setopt(curl, CURLOPT_URL, url);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, 5L);
        CURLcode res = curl_easy_perform(curl);
        curl_easy_cleanup(curl);

        if (res == CURLE_OK) {
            djui_popup_create("Mod publicado en la Tienda de Ex coop central!", 3);
        } else {
            djui_popup_create("No se pudo conectar con el servidor de mods.", 3);
        }
    }
}

static void mod_store_open_publish_picker(struct DjuiBase* caller) {
    if (!gLocalCanPublishMods && !gLocalIsAdmin) {
        djui_popup_create("Sin permiso. Pide acceso en #permisos-mods de Ex coop central.", 4);
        return;
    }

    struct DjuiThreePanel* panel = djui_panel_menu_create("ELIGE CARPETA DE TU MOD", false);
    struct DjuiBase* body = djui_three_panel_get_body(panel);

    char modsDir[512];
    snprintf(modsDir, sizeof(modsDir), "%s/mods", fs_get_write_path(""));
    DIR* dir = opendir(modsDir);
    if (dir != NULL) {
        struct dirent* ent;
        while ((ent = readdir(dir)) != NULL) {
            if (ent->d_name[0] == '.') continue;
            struct DjuiButton* b = djui_button_create(body, ent->d_name, DJUI_BUTTON_STYLE_NORMAL, mod_store_publish_folder_click);
            djui_base_set_size_type(&b->base, DJUI_SVT_RELATIVE, DJUI_SVT_ABSOLUTE);
            djui_base_set_size(&b->base, 1.0f, 40.0f);
        }
        closedir(dir);
    }

    struct DjuiButton* back = djui_button_create(body, DLANG(MENU, BACK), DJUI_BUTTON_STYLE_BACK, djui_panel_menu_back);
    djui_base_set_size_type(&back->base, DJUI_SVT_RELATIVE, DJUI_SVT_ABSOLUTE);
    djui_base_set_size(&back->base, 1.0f, 48.0f);

    djui_panel_add(caller, panel, &back->base);
}

static size_t curl_catalog_cb(void* ptr, size_t size, size_t nmemb, void* userdata) {
    size_t total = size * nmemb;
    char* buf = (char*)malloc(total + 1);
    if (!buf) return total;
    memcpy(buf, ptr, total);
    buf[total] = '\0';

    sStoreModCount = 0;
    char* savePtr = NULL;
    char* line = strtok_r(buf, "\r\n", &savePtr);
    while (line != NULL && sStoreModCount < MAX_STORE_MODS) {
        char* p1 = strtok(line, "|");
        char* p2 = strtok(NULL, "|");
        char* p3 = strtok(NULL, "|");
        char* p4 = strtok(NULL, "|");
        if (p1 && p2 && p3 && p4) {
            snprintf(sStoreMods[sStoreModCount].name, 64, "%s", p1);
            snprintf(sStoreMods[sStoreModCount].author, 64, "%s", p2);
            snprintf(sStoreMods[sStoreModCount].fileName, 128, "%s", p3);
            snprintf(sStoreMods[sStoreModCount].downloadUrl, 256, "%s", p4);
            sStoreModCount++;
        }
        line = strtok_r(NULL, "\r\n", &savePtr);
    }
    free(buf);
    return total;
}

static void mod_store_fetch_catalog(void) {
    CURL* curl = curl_easy_init();
    if (!curl) return;
    char url[256];
    snprintf(url, sizeof(url), "%s/mods_catalog.txt", BOT_API_BASE_URL);
    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 3L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, curl_catalog_cb);
    curl_easy_perform(curl);
    curl_easy_cleanup(curl);
}

void djui_panel_mod_store_create(struct DjuiBase* caller) {
    account_system_sync_with_discord_bot();
    mod_store_fetch_catalog();

    struct DjuiThreePanel* panel = djui_panel_menu_create("TIENDA DE MODS - EX COOP", false);
    struct DjuiBase* body = djui_three_panel_get_body(panel);

    char headerInfo[128];
    snprintf(headerInfo, sizeof(headerInfo), "Tu Cuenta: %s %s",
             gLocalAccountId, gLocalIsAdmin ? "[ADMIN]" : (gLocalCanPublishMods ? "[CREADOR]" : ""));
    struct DjuiText* txtId = djui_text_create(body, headerInfo);
    djui_base_set_size_type(&txtId->base, DJUI_SVT_RELATIVE, DJUI_SVT_ABSOLUTE);
    djui_base_set_size(&txtId->base, 1.0f, 30.0f);

    struct DjuiPaginated* pag = djui_paginated_create(body, 6);
    sStoreListBody = pag->layout;

    if (sStoreModCount == 0) {
        struct DjuiText* empty = djui_text_create(sStoreListBody, "No hay mods en la tienda todavia.");
        djui_base_set_size_type(&empty->base, DJUI_SVT_RELATIVE, DJUI_SVT_ABSOLUTE);
        djui_base_set_size(&empty->base, 1.0f, 32.0f);
    } else {
        for (int i = 0; i < sStoreModCount; i++) {
            char label[160];
            snprintf(label, sizeof(label), "%s (por %s) - DESCARGAR", sStoreMods[i].name, sStoreMods[i].author);
            struct DjuiButton* b = djui_button_create(sStoreListBody, label, DJUI_BUTTON_STYLE_NORMAL, mod_store_download_click);
            djui_base_set_size_type(&b->base, DJUI_SVT_RELATIVE, DJUI_SVT_ABSOLUTE);
            djui_base_set_size(&b->base, 1.0f, 42.0f);
            b->base.tag = i;
        }
    }

    const char* pubLabel = (gLocalCanPublishMods || gLocalIsAdmin) ? "+ Publicar Carpeta de Mod" : "Publicar Mod (Pide acceso en Discord)";
    struct DjuiButton* btnPublish = djui_button_create(body, pubLabel, DJUI_BUTTON_STYLE_NORMAL, mod_store_open_publish_picker);
    djui_base_set_size_type(&btnPublish->base, DJUI_SVT_RELATIVE, DJUI_SVT_ABSOLUTE);
    djui_base_set_size(&btnPublish->base, 1.0f, 44.0f);

    struct DjuiButton* btnBack = djui_button_create(body, DLANG(MENU, BACK), DJUI_BUTTON_STYLE_BACK, djui_panel_menu_back);
    djui_base_set_size_type(&btnBack->base, DJUI_SVT_RELATIVE, DJUI_SVT_ABSOLUTE);
    djui_base_set_size(&btnBack->base, 1.0f, 48.0f);

    djui_panel_add(caller, panel, &btnBack->base);
}
