#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "djui.h"
#include "djui_panel.h"
#include "djui_panel_menu.h"
#include "djui_panel_join_message.h"
#include "pc/network/network.h"
#include "pc/network/socket/socket.h"
#include "pc/network/lan_discovery.h"
#include "pc/configfile.h"
#include "macros.h"

static struct DjuiInputbox* sInputboxPass = NULL;
static struct DjuiBase* sRoomListBody = NULL;
static char sCurrentSearchPass[ROOM_PASS_LEN + 1] = "1234";
static struct LanRoomEntry sVisibleRooms[MAX_LAN_ROOMS];
static int sVisibleRoomCount = 0;

static void djui_panel_join_direct_connect_to_room(struct DjuiBase* caller) {
    int idx = (int)caller->tag;
    if (idx < 0 || idx >= sVisibleRoomCount) return;

    struct LanRoomEntry* room = &sVisibleRooms[idx];
    snprintf(gGetHostName, MAX_CONFIG_STRING, "%s", room->ipAddress);
    snprintf(configJoinIp, MAX_CONFIG_STRING, "%s", room->ipAddress);
    configJoinPort = room->gamePort;

    network_reset_reconnect_and_rehost();
    network_set_system(NS_SOCKET);
    network_init(NT_CLIENT, false);
    djui_panel_join_message_create(caller);
}

static void djui_panel_join_direct_refresh_list(void) {
    if (sRoomListBody == NULL) return;

    // Limpiar botones anteriores de la lista
    djui_base_destroy_children(sRoomListBody);

    sVisibleRoomCount = lan_discovery_get_matching_rooms(sCurrentSearchPass, sVisibleRooms, MAX_LAN_ROOMS);

    if (strlen(sCurrentSearchPass) < ROOM_PASS_LEN) {
        struct DjuiText* info = djui_text_create(sRoomListBody, "Escribe 4 caracteres de contrasena...");
        djui_base_set_size_type(&info->base, DJUI_SVT_RELATIVE, DJUI_SVT_ABSOLUTE);
        djui_base_set_size(&info->base, 1.0f, 32.0f);
        djui_base_set_color(&info->base, 200, 200, 200, 255);
        return;
    }

    if (sVisibleRoomCount == 0) {
        char msg[128];
        snprintf(msg, sizeof(msg), "Buscando salas sin internet con clave [%s]...", sCurrentSearchPass);
        struct DjuiText* info = djui_text_create(sRoomListBody, msg);
        djui_base_set_size_type(&info->base, DJUI_SVT_RELATIVE, DJUI_SVT_ABSOLUTE);
        djui_base_set_size(&info->base, 1.0f, 32.0f);
        djui_base_set_color(&info->base, 255, 220, 120, 255);
        return;
    }

    for (int i = 0; i < sVisibleRoomCount; i++) {
        char btnLabel[128];
        snprintf(btnLabel, sizeof(btnLabel), "%s  (%u/%u jugadores)",
                 sVisibleRooms[i].hostName,
                 sVisibleRooms[i].playerCount,
                 sVisibleRooms[i].maxPlayers);

        struct DjuiButton* roomBtn = djui_button_create(sRoomListBody, btnLabel, DJUI_BUTTON_STYLE_NORMAL, djui_panel_join_direct_connect_to_room);
        djui_base_set_size_type(&roomBtn->base, DJUI_SVT_RELATIVE, DJUI_SVT_ABSOLUTE);
        djui_base_set_size(&roomBtn->base, 1.0f, 44.0f);
        roomBtn->base.tag = i;
    }
}

static void djui_panel_join_direct_pass_change(struct DjuiBase* caller) {
    struct DjuiInputbox* inputbox = (struct DjuiInputbox*)caller;
    char clean[ROOM_PASS_LEN + 1] = { 0 };
    int j = 0;
    for (int i = 0; inputbox->buffer[i] != '\0' && j < ROOM_PASS_LEN; i++) {
        char c = (char)toupper((unsigned char)inputbox->buffer[i]);
        if (isalnum((unsigned char)c)) {
            clean[j++] = c;
        }
    }
    clean[j] = '\0';

    if (strcmp(inputbox->buffer, clean) != 0) {
        djui_inputbox_set_text(inputbox, clean);
    }
    snprintf(sCurrentSearchPass, sizeof(sCurrentSearchPass), "%s", clean);
    djui_panel_join_direct_refresh_list();
}

void djui_panel_join_direct_do_join(struct DjuiBase* caller) {
    djui_panel_join_direct_refresh_list();
    if (sVisibleRoomCount > 0) {
        caller->tag = 0;
        djui_panel_join_direct_connect_to_room(caller);
    } else if (sInputboxPass != NULL) {
        djui_interactable_set_input_focus(&sInputboxPass->base);
    }
}

void djui_panel_join_direct_create(struct DjuiBase* caller) {
    struct DjuiBase* defaultBase = NULL;
    struct DjuiThreePanel* panel = djui_panel_menu_create(DLANG(JOIN, JOIN_TITLE), false);
    struct DjuiBase* body = djui_three_panel_get_body(panel);
    {
        struct DjuiText* text1 = djui_text_create(body, "Conexion Directa sin Internet (LAN / Zona Wi-Fi)\nContrasena de sala (4 caracteres):");
        djui_base_set_size_type(&text1->base, DJUI_SVT_RELATIVE, DJUI_SVT_ABSOLUTE);
        djui_base_set_size(&text1->base, 1.0f, 52.0f);
        djui_base_set_color(&text1->base, 220, 220, 220, 255);

        struct DjuiInputbox* inputbox1 = djui_inputbox_create(body, ROOM_PASS_LEN + 1);
        djui_base_set_size_type(&inputbox1->base, DJUI_SVT_RELATIVE, DJUI_SVT_ABSOLUTE);
        djui_base_set_size(&inputbox1->base, 1.0f, 36.0f);
        djui_interactable_hook_value_change(&inputbox1->base, djui_panel_join_direct_pass_change);
        sInputboxPass = inputbox1;
        djui_inputbox_set_text(inputbox1, sCurrentSearchPass);

        // Contenedor con scroll para listar todos los jugadores con esa contrasena
        struct DjuiPaginated* paginated = djui_paginated_create(body, 6);
        sRoomListBody = paginated->layout;
        djui_panel_join_direct_refresh_list();

        struct DjuiRect* rect2 = djui_rect_container_create(body, 64);
#ifdef TOUCH_CONTROLS
        djui_base_set_size_type(&rect2->base, DJUI_SVT_RELATIVE, DJUI_SVT_ABSOLUTE);
        djui_base_set_size(&rect2->base, 1.0f, 400);
#endif
        {
            struct DjuiButton* button1 = djui_button_create(&rect2->base, DLANG(MENU, BACK), DJUI_BUTTON_STYLE_BACK, djui_panel_menu_back);
            djui_base_set_size(&button1->base, 0.31f, 64);
            djui_base_set_alignment(&button1->base, DJUI_HALIGN_LEFT, DJUI_VALIGN_TOP);

            struct DjuiButton* buttonRefresh = djui_button_create(&rect2->base, "Actualizar", DJUI_BUTTON_STYLE_NORMAL, (void (*)(struct DjuiBase*))djui_panel_join_direct_refresh_list);
            djui_base_set_size(&buttonRefresh->base, 0.31f, 64);
            djui_base_set_alignment(&buttonRefresh->base, DJUI_HALIGN_CENTER, DJUI_VALIGN_TOP);

            struct DjuiButton* button2 = djui_button_create(&rect2->base, DLANG(JOIN, JOIN), DJUI_BUTTON_STYLE_NORMAL, djui_panel_join_direct_do_join);
            djui_base_set_size(&button2->base, 0.31f, 64);
            djui_base_set_alignment(&button2->base, DJUI_HALIGN_RIGHT, DJUI_VALIGN_TOP);

            defaultBase = &button2->base;
        }
    }

    djui_panel_add(caller, panel, defaultBase);
}
