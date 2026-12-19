-- name: RTX Look - Fake Path Tracing
-- description: Fake RTX / ray-traced look using every stock sm64coopdx Lua graphics API.\nBy combining Lighting Engine + global lighting + fog + skybox + shader post FX + vignette + dynamic follow-lights + Environment Tint & underwater camera filter.\n\nFor TRUE path tracing use RT64 fork or ReShade RTGI (see chat /rtxhelp).\n\nWorks on all renderers. Open pause -> Mods -> RTX Look to tune.

-- ============================================================================
--  RTX LOOK for sm64coopdx (Unified with Environment Tint + Auto Level Presets)
-- ============================================================================

local HAVE_LE = type(le_set_ambient_color) == "function"
local HAVE_MODE = type(le_set_mode) == "function"
local HAVE_TONE = type(le_set_tone_mapping) == "function"
local HAVE_ADD = type(le_add_light) == "function"

local function has_fn(n) return type(_G[n]) == "function" end
local function has_const(n) return _G[n] ~= nil end

local PRESETS = {
    day = {
        label = "RTX Day (clean GI)",
        ambient = {200, 200, 215},
        fog = {170, 195, 225}, fogI = 0.95,
        light = {245, 240, 228}, lightAmb = {200, 200, 215},
        lightDir = {0.35, -1.0, 0.4},
        sky = {170, 195, 225},
        exposure = 20, saturation = 108, contrast = 100, brightness = 12,
        tone = 1,
        marioLight = {255, 242, 215, 1200, 1.8},
        fill = {200, 215, 255, 3000, 1.0},
        flashlight = false, vignette = false, envfx = -1,
    },
    sunset = {
        label = "RTX Sunset Cinematic",
        ambient = {180, 120, 110},
        fog = {250, 150, 90}, fogI = 0.97,
        light = {235, 165, 115}, lightAmb = {170, 120, 100},
        lightDir = {0.9, -0.35, 0.2},
        sky = {250, 150, 90},
        exposure = 15, saturation = 112, contrast = 100, brightness = 10,
        tone = 1,
        marioLight = {255, 200, 140, 1100, 1.6},
        fill = {210, 200, 230, 2200, 0.7},
        flashlight = false, vignette = false, envfx = -1,
    },
    night = {
        label = "RTX Night Neon (visible!)",
        ambient = {95, 105, 150},
        fog = {45, 55, 95}, fogI = 0.98,
        light = {170, 195, 255}, lightAmb = {105, 115, 160},
        lightDir = {0.2, -1.0, -0.3},
        sky = {45, 55, 95},
        exposure = 25, saturation = 112, contrast = 100, brightness = 10,
        tone = 1,
        marioLight = {255, 235, 190, 1600, 2.2},
        fill = {170, 190, 255, 3500, 1.2},
        flashlight = true, vignette = false, envfx = -1,
    },
    horror = {
        label = "RTX Horror Interior",
        ambient = {75, 75, 95},
        fog = {35, 35, 50}, fogI = 0.99,
        light = {200, 200, 220}, lightAmb = {85, 85, 105},
        lightDir = {0.0, -1.0, 0.0},
        sky = {35, 35, 50},
        exposure = 22, saturation = 100, contrast = 100, brightness = 8,
        tone = 1,
        marioLight = {255, 240, 200, 1400, 2.4},
        fill = {190, 190, 220, 2500, 1.0},
        flashlight = true, vignette = false, envfx = -1,
    },
    bright = {
        label = "RTX EMERGENCY BRIGHT",
        ambient = {230, 230, 240},
        fog = {190, 210, 235}, fogI = 0.9,
        light = {250, 250, 245}, lightAmb = {230, 230, 240},
        lightDir = {0.35, -1.0, 0.4},
        sky = {190, 210, 235},
        exposure = 30, saturation = 105, contrast = 100, brightness = 18,
        tone = 2,
        marioLight = {255, 250, 230, 1800, 2.5},
        fill = {200, 215, 255, 4000, 1.4},
        flashlight = true, vignette = false, envfx = -1,
    },
}

local S = {
    enabled = true,
    preset = "day",
    ambient = {200, 200, 215},
    fog = {170, 195, 225},
    fogI = 95,
    exposure = 20,
    saturation = 108,
    contrast = 100,
    brightness = 12,
    tone = 1,
    marioLightOn = true,
    marioIntensity = 18,
    flashlight = false,
    vignette = false,
    infiniteDist = true,
    autoPreset = true,
    dynamicLevels = false,
    underwaterTint = true,
    fireGlow = true,
    postfx = false,
}

local function load_saved()
    if not has_fn("mod_storage_load") then return end
    local p = mod_storage_load("rtx_preset", "day")
    if PRESETS[p] then S.preset = p end
    S.enabled = mod_storage_load_bool("rtx_enabled", true)
    S.exposure = mod_storage_load_integer("rtx_exposure", S.exposure)
    S.saturation = mod_storage_load_integer("rtx_saturation", S.saturation)
    S.contrast = mod_storage_load_integer("rtx_contrast", S.contrast)
    S.brightness = mod_storage_load_integer("rtx_brightness", S.brightness)
    S.vignette = mod_storage_load_bool("rtx_vignette", false)
    S.flashlight = mod_storage_load_bool("rtx_flashlight", false)
    S.marioLightOn = mod_storage_load_bool("rtx_mariolight", true)
    S.infiniteDist = mod_storage_load_bool("rtx_infinite", true)
    S.postfx = mod_storage_load_bool("rtx_postfx", false)
    S.autoPreset = mod_storage_load_bool("rtx_autopreset", true)
    S.dynamicLevels = mod_storage_load_bool("rtx_tint", false)
    S.underwaterTint = mod_storage_load_bool("rtx_underwater", true)
    S.fireGlow = mod_storage_load_bool("rtx_fireglow", true)
    if S.exposure < 10 then S.exposure = 20 end
    if S.brightness < 5 then S.brightness = 12 end
    if S.contrast > 108 then S.contrast = 100 end
    if S.contrast < 95 then S.contrast = 100 end
    if S.saturation < 80 then S.saturation = 108 end
end

local function save()
    if not has_fn("mod_storage_save") then return end
    mod_storage_save("rtx_preset", S.preset)
    mod_storage_save_bool("rtx_enabled", S.enabled)
    mod_storage_save_integer("rtx_exposure", S.exposure)
    mod_storage_save_integer("rtx_saturation", S.saturation)
    mod_storage_save_integer("rtx_contrast", S.contrast)
    mod_storage_save_integer("rtx_brightness", S.brightness)
    mod_storage_save_bool("rtx_vignette", S.vignette)
    mod_storage_save_bool("rtx_flashlight", S.flashlight)
    mod_storage_save_bool("rtx_mariolight", S.marioLightOn)
    mod_storage_save_bool("rtx_infinite", S.infiniteDist)
    mod_storage_save_bool("rtx_postfx", S.postfx)
    mod_storage_save_bool("rtx_autopreset", S.autoPreset)
    mod_storage_save_bool("rtx_tint", S.dynamicLevels)
    mod_storage_save_bool("rtx_underwater", S.underwaterTint)
    mod_storage_save_bool("rtx_fireglow", S.fireGlow)
end

local function apply_preset(name, silent)
    local p = PRESETS[name]
    if not p then return end
    S.preset = name
    S.ambient = {p.ambient[1], p.ambient[2], p.ambient[3]}
    S.fog = {p.fog[1], p.fog[2], p.fog[3]}
    S.fogI = math.floor(p.fogI * 100 + 0.5)
    S.exposure = p.exposure
    S.saturation = p.saturation
    S.contrast = p.contrast
    S.brightness = p.brightness
    S.tone = p.tone
    S.flashlight = p.flashlight
    S.vignette = p.vignette
    S._light = p.light
    S._lightAmb = p.lightAmb
    S._lightDir = p.lightDir
    S._sky = p.sky
    S.marioIntensity = math.floor(p.marioLight[5] * 10 + 0.5)
    S._marioCol = {p.marioLight[1], p.marioLight[2], p.marioLight[3]}
    S._marioRadius = p.marioLight[4]
    local fl = p.fill or {200, 215, 255, 3000, 1.0}
    S._fill = {fl[1], fl[2], fl[3], fl[4], fl[5]}
    save()
    if not silent and has_fn("djui_chat_message_create") then
        djui_chat_message_create("[RTX] preset: " .. p.label)
    end
end

load_saved()
local RTX_VER = "8-fire-auto"
local saved_ver = ""
if has_fn("mod_storage_load") then
    saved_ver = mod_storage_load("rtx_ver", "")
end
if saved_ver ~= RTX_VER then
    S.autoPreset = true
    S.fireGlow = true
    if has_fn("mod_storage_save") then
        mod_storage_save("rtx_ver", RTX_VER)
        mod_storage_save_bool("rtx_autopreset", true)
        mod_storage_save_bool("rtx_fireglow", true)
    end
end
local _savedPreset = S.preset
apply_preset(S.preset, true)
S.preset = _savedPreset

local marioLightId = nil
local fillLightId = nil
local flashLightId = nil
local appliedModeOnce = false
local lightRetryAt = 0

local function light_ok(id)
    if id == nil or type(id) ~= "number" or id < 0 then return false end
    local ok, exists = pcall(le_light_exists, id)
    return ok and exists
end

local firePool = {}
local MAX_FIRE_LIGHTS = 10
local fireGlowState = { cur = 0.0, timer = 0 }

local FIRE_BHVS = {
    id_bhvFlame,
    id_bhvFlameMovingForwardGrowing,
    id_bhvFlameBouncing,
    id_bhvSmallPiranhaFlame,
    id_bhvFlyGuyFlame,
    id_bhvFireSpitter,
    id_bhvBowserFlameSpawn,
    id_bhvBouncingFireball,
    id_bhvBouncingFireballFlame,
    id_bhvBlueBowserFlame,
    id_bhvFlameFloatingLanding,
    id_bhvFlameLargeBurningOut,
}

local EXP_BHVS = {
    id_bhvExplosion,
    id_bhvBobombExplosionBubble,
    id_bhvBobombExplosionBubble3600,
    id_bhvBowserBombExplosion,
}

local function clear_fire_pool()
    for i = 1, MAX_FIRE_LIGHTS do
        if light_ok(firePool[i]) then
            pcall(le_remove_light, firePool[i])
        end
        firePool[i] = nil
    end
    fireGlowState.cur = 0.0
    fireGlowState.timer = 0
end

local function update_fire_and_explosions(m)
    if not S.fireGlow then
        clear_fire_pool()
        return 0.0
    end

    local sources = {}
    local mx, my, mz = m.pos.x, m.pos.y, m.pos.z
    local maxStr = 0.0

    local function collect(list, isExp)
        if type(obj_get_first_with_behavior_id) ~= "function" then return end
        for _, bhv in ipairs(list) do
            if bhv ~= nil then
                local obj = obj_get_first_with_behavior_id(bhv)
                while obj ~= nil do
                    if obj.activeFlags ~= 0 then
                        local dx = obj.oPosX - mx
                        local dy = obj.oPosY - my
                        local dz = obj.oPosZ - mz
                        local dSq = dx * dx + dy * dy + dz * dz
                        local rad = isExp and 900 or 450

                        if dSq < rad * rad then
                            local f = 1.0 - (math.sqrt(dSq) / rad)
                            local st = f * (isExp and 1.0 or 0.75)
                            if st > maxStr then maxStr = st end
                            if isExp then fireGlowState.timer = 24 end
                        end

                        if dSq < 2500 * 2500 then
                            table.insert(sources, {
                                x = obj.oPosX,
                                y = obj.oPosY + 60,
                                z = obj.oPosZ,
                                dSq = dSq,
                                isExp = isExp
                            })
                        end
                    end
                    obj = obj_get_next_with_same_behavior_id(obj)
                end
            end
        end
    end

    collect(EXP_BHVS, true)
    collect(FIRE_BHVS, false)

    if m.action == ACT_BURNING_JUMP or m.action == ACT_BURNING_GROUND or m.action == ACT_BURNING_FALL then
        if 0.9 > maxStr then maxStr = 0.9 end
    end

    if fireGlowState.timer > 0 then
        fireGlowState.timer = fireGlowState.timer - 1
        local res = (fireGlowState.timer / 24) * 0.75
        if res > maxStr then maxStr = res end
    end

    local target = math.min(maxStr, 1.0)
    local spd = (target > fireGlowState.cur) and 0.45 or 0.12
    fireGlowState.cur = fireGlowState.cur + (target - fireGlowState.cur) * spd

    local now = get_global_timer and get_global_timer() or 0
    if HAVE_ADD then
        table.sort(sources, function(a, b) return a.dSq < b.dSq end)
        for i = 1, MAX_FIRE_LIGHTS do
            local src = sources[i]
            if src then
                local flk = math.sin(now * 0.55 + i * 1.9) * 0.4
                local r, g, b = 255, src.isExp and 115 or 90, 0
                local rad = src.isExp and 1100 or 550
                local inten = (src.isExp and 6.0 or 4.0) + flk

                if not light_ok(firePool[i]) then
                    local ok, nid = pcall(le_add_light, src.x, src.y, src.z, r, g, b, rad, inten)
                    if ok and type(nid) == "number" and nid >= 0 then
                        firePool[i] = nid
                        pcall(le_set_light_use_surface_normals, nid, false)
                    end
                else
                    pcall(le_set_light_pos, firePool[i], src.x, src.y, src.z)
                    pcall(le_set_light_color, firePool[i], r, g, b)
                    pcall(le_set_light_radius, firePool[i], rad)
                    pcall(le_set_light_intensity, firePool[i], inten)
                end
            else
                if light_ok(firePool[i]) then
                    pcall(le_remove_light, firePool[i])
                end
                firePool[i] = nil
            end
        end
    end

    if fireGlowState.cur > 0.01 then
        return math.min(fireGlowState.cur * (1.0 + math.sin(now * 0.6) * 0.08), 1.0)
    end
    return 0.0
end

local function ensure_lights(m)
    if not HAVE_ADD then return end
    local now = (get_global_timer and get_global_timer() or 0)
    if marioLightId == nil or not light_ok(marioLightId) then
        if now >= lightRetryAt then
            local ok, id = pcall(le_add_light, m.pos.x, m.pos.y + 150, m.pos.z,
                S._marioCol[1], S._marioCol[2], S._marioCol[3],
                S._marioRadius, S.marioIntensity / 10.0)
            if ok and type(id) == "number" and id >= 0 then
                marioLightId = id
                pcall(le_set_light_use_surface_normals, marioLightId, false)
            else
                marioLightId = nil
                lightRetryAt = now + 120
            end
        end
    end
    if fillLightId == nil or not light_ok(fillLightId) then
        if now >= lightRetryAt then
            local fc = S._fill or {200, 215, 255, 3000, 1.0}
            local ok, id = pcall(le_add_light, m.pos.x, m.pos.y + 800, m.pos.z,
                fc[1], fc[2], fc[3], fc[4], fc[5])
            if ok and type(id) == "number" and id >= 0 then
                fillLightId = id
                pcall(le_set_light_use_surface_normals, fillLightId, false)
            else
                fillLightId = nil
                lightRetryAt = now + 120
            end
        end
    end
    if S.flashlight then
        if flashLightId == nil or not light_ok(flashLightId) then
            if now >= lightRetryAt then
                local ok, id = pcall(le_add_light, m.pos.x, m.pos.y + 150, m.pos.z,
                    255, 250, 220, 2000, 2.8)
                if ok and type(id) == "number" and id >= 0 then
                    flashLightId = id
                    pcall(le_set_light_use_surface_normals, flashLightId, false)
                else
                    flashLightId = nil
                    lightRetryAt = now + 120
                end
            end
        end
    else
        if light_ok(flashLightId) then
            pcall(le_remove_light, flashLightId)
        end
        flashLightId = nil
    end
end

-- ============================================================================
--  AUTO-PRESET PER LEVEL + CASTLE COORDINATE TRIGGER + ENVIRONMENT TINT
-- ============================================================================
local LEVEL_AUTO_PRESETS = {
    -- DAY
    [LEVEL_BOB]              = "day",
    [LEVEL_WF]               = "day",
    [LEVEL_CASTLE_GROUNDS]   = "day",
    [LEVEL_CASTLE]           = "day",
    [LEVEL_CASTLE_COURTYARD] = "day",
    [LEVEL_TTM]              = "day",
    [LEVEL_RR]               = "day",
    [LEVEL_WMOTR]            = "day",
    [LEVEL_TOTWC]            = "day",
    [LEVEL_BOWSER_3]         = "day",
    [LEVEL_THI]              = "day",

    -- SUNSET
    [LEVEL_PSS]              = "sunset",
    [LEVEL_LLL]              = "sunset",
    [LEVEL_TTC]              = "sunset",
    [LEVEL_SSL]              = "sunset",
    [LEVEL_BITFS]            = "sunset",
    [LEVEL_BOWSER_2]         = "sunset",
    [LEVEL_BITS]             = "sunset",

    -- NIGHT NEON
    [LEVEL_HMC]              = "night",
    [LEVEL_CCM]              = "night",
    [LEVEL_VCUTM]            = "night",
    [LEVEL_JRB]              = "night",
    [LEVEL_SA]               = "night",
    [LEVEL_DDD]              = "night",
    [LEVEL_WDW]              = "night",
    [LEVEL_SL]               = "night",
    [LEVEL_BITDW]            = "night",

    -- HORROR
    [LEVEL_BBH]              = "horror",
    [LEVEL_COTMC]            = "horror",
    [LEVEL_BOWSER_1]         = "horror",
}

local lastAutoLevel = nil
local lastInCastleZone = false

local function check_auto_preset()
    if not S.enabled or not S.autoPreset then return end
    local np = gNetworkPlayers and gNetworkPlayers[0]
    local m = gMarioStates and gMarioStates[0]
    if not np or not m then return end

    local lvl = np.currLevelNum

    if lvl == LEVEL_CASTLE then
        local dx = m.pos.x - 2705
        local dy = m.pos.y - 512
        local dz = m.pos.z - (-1521)
        local distSq = dx * dx + dy * dy + dz * dz
        local radio = 450

        if distSq <= (radio * radio) then
            if not lastInCastleZone then
                lastInCastleZone = true
                if S.preset ~= "sunset" then
                    apply_preset("sunset", true)
                end
            end
            return
        elseif lastInCastleZone then
            lastInCastleZone = false
            lastAutoLevel = nil
        end
    else
        lastInCastleZone = false
    end

    if lvl ~= lastAutoLevel then
        lastAutoLevel = lvl
        local target = LEVEL_AUTO_PRESETS[lvl]
        if target and PRESETS[target] then
            apply_preset(target, true)
        end
    end
end

local COLOR_WATER     = { r = 0,   g = 50,  b = 250 }
local COLOR_JRB_WATER = { r = 0,   g = 100, b = 130 }
local COLOR_LAVA      = { r = 255, g = 20,  b = 0   }
local COLOR_POISON    = { r = 150, g = 200, b = 0   }

local SKYBOX_TINTS = {
    [BACKGROUND_OCEAN_SKY]       = { 200, 230, 255 },
    [BACKGROUND_FLAMING_SKY]     = { 255, 110, 50  },
    [BACKGROUND_UNDERWATER_CITY] = { 130, 150, 255 },
    [BACKGROUND_BELOW_CLOUDS]    = { 210, 210, 255 },
    [BACKGROUND_SNOW_MOUNTAINS]  = { 160, 220, 255 },
    [BACKGROUND_DESERT]          = { 255, 200, 120 },
    [BACKGROUND_HAUNTED]         = { 180, 150, 255 },
    [BACKGROUND_GREEN_SKY]       = { 150, 210, 150 },
    [BACKGROUND_ABOVE_CLOUDS]    = { 120, 200, 200 },
    [BACKGROUND_PURPLE_SKY]      = { 255, 120, 255 },
}

local function color_mul_table(base, lightRgb)
    return {
        r = math.floor(base.r * (lightRgb[1] / 255.0)),
        g = math.floor(base.g * (lightRgb[2] / 255.0)),
        b = math.floor(base.b * (lightRgb[3] / 255.0)),
    }
end

local function mix_rgb(c1, c2, t)
    return {
        math.floor(c1[1] + (c2[1] - c1[1]) * t),
        math.floor(c1[2] + (c2[2] - c1[2]) * t),
        math.floor(c1[3] + (c2[3] - c1[3]) * t),
    }
end

local function in_vanilla_level(levelNum)
    local np = gNetworkPlayers and gNetworkPlayers[0]
    if not np or np.currLevelNum ~= levelNum then return false end
    if has_fn("level_is_vanilla_level") then
        return level_is_vanilla_level(levelNum)
    end
    return true
end

local function level_tint()
    if not S.dynamicLevels then return nil end
    local np = gNetworkPlayers and gNetworkPlayers[0]
    if not np then return nil end
    local lvl = np.currLevelNum
    if lvl == LEVEL_LLL or lvl == LEVEL_BITFS then
        return { amb = {185, 115, 85}, fog = {210, 110, 60}, flash = true }
    elseif lvl == LEVEL_BBH or lvl == LEVEL_HMC then
        return { amb = {120, 120, 160}, fog = {70, 70, 105}, flash = true }
    end
    local sky = has_fn("get_skybox") and get_skybox() or nil
    local envCol = sky and SKYBOX_TINTS[sky] or nil
    if envCol == nil then
        if in_vanilla_level(LEVEL_CASTLE) then envCol = {180, 210, 255}
        elseif in_vanilla_level(LEVEL_CCM) or in_vanilla_level(LEVEL_SL) then envCol = {160, 220, 255}
        elseif in_vanilla_level(LEVEL_JRB) or in_vanilla_level(LEVEL_DDD) or in_vanilla_level(LEVEL_THI) then envCol = {200, 230, 255}
        elseif in_vanilla_level(LEVEL_WDW) then envCol = {130, 150, 255}
        elseif in_vanilla_level(LEVEL_SSL) then envCol = {255, 200, 120}
        elseif in_vanilla_level(LEVEL_TTC) then envCol = {200, 255, 255}
        elseif in_vanilla_level(LEVEL_PSS) then envCol = {255, 180, 120}
        end
    end
    if envCol then
        return { amb = mix_rgb(S.ambient, envCol, 0.55), fog = mix_rgb(S.fog, envCol, 0.55) }
    end
    return nil
end

local MIN_CH = 110
local function clamp_ch(v)
    v = math.floor(v or MIN_CH)
    if v < MIN_CH then return MIN_CH end
    if v > 255 then return 255 end
    return v
end

local function apply_frame()
    if not S.enabled then return end
    local m = gMarioStates and gMarioStates[0]
    if not m then return end

    local glow = update_fire_and_explosions(m)

    if HAVE_MODE then
        local want = LE_MODE_AFFECT_ALL_SHADED_AND_COLORED
        if not appliedModeOnce or le_get_mode() ~= want then
            le_set_mode(want)
            appliedModeOnce = true
        end
    end
    if HAVE_TONE and has_const("LE_TONE_MAPPING_WEIGHTED") then
        local map = {
            [0] = LE_TONE_MAPPING_TOTAL_WEIGHTED,
            [1] = LE_TONE_MAPPING_WEIGHTED,
            [2] = LE_TONE_MAPPING_CLAMP,
            [3] = LE_TONE_MAPPING_REINHARD
        }
        if map[S.tone] ~= nil then le_set_tone_mapping(map[S.tone]) end
    end
    if type(le_set_max_lights_per_vertex) == "function" then pcall(le_set_max_lights_per_vertex, 8) end
    if type(le_set_enabled) == "function" then pcall(le_set_enabled, true) end

    local amb = {S.ambient[1], S.ambient[2], S.ambient[3]}
    local fog = {S.fog[1], S.fog[2], S.fog[3]}
    local tint = level_tint()
    if tint then
        if tint.amb then amb = tint.amb end
        if tint.fog then fog = tint.fog end
    end

    local isCamSubmerged = false
    if S.underwaterTint and gLakituState and m.waterLevel and gLakituState.pos.y < m.waterLevel then
        isCamSubmerged = true
        if in_vanilla_level(LEVEL_LLL) then
            fog = mix_rgb(fog, {255, 110, 60}, 0.65)
            amb = mix_rgb(amb, {255, 130, 90}, 0.45)
        elseif in_vanilla_level(LEVEL_JRB) then
            fog = mix_rgb(fog, {110, 175, 195}, 0.65)
            amb = mix_rgb(amb, {130, 190, 210}, 0.45)
        else
            fog = mix_rgb(fog, {110, 165, 255}, 0.65)
            amb = mix_rgb(amb, {130, 180, 255}, 0.45)
        end
    end

    amb = {clamp_ch(amb[1]), clamp_ch(amb[2]), clamp_ch(amb[3])}
    fog = {clamp_ch(fog[1]), clamp_ch(fog[2]), clamp_ch(fog[3])}
    if HAVE_LE then le_set_ambient_color(amb[1], amb[2], amb[3]) end

    if has_fn("set_lighting_dir") and S._lightDir then
        pcall(set_lighting_dir, 0, S._lightDir[1])
        pcall(set_lighting_dir, 1, S._lightDir[2])
        pcall(set_lighting_dir, 2, S._lightDir[3])
    end

    local lc = S._light or {255, 255, 250}
    lc = {clamp_ch(lc[1]), clamp_ch(lc[2]), clamp_ch(lc[3])}
    local la = S._lightAmb or {220, 220, 230}
    la = {clamp_ch(la[1]), clamp_ch(la[2]), clamp_ch(la[3])}
    local vc = {255, 255, 255}

    if glow > 0.01 then
        lc[1] = math.min(255, math.floor(lc[1] * (1 - glow * 0.50) + 255 * glow))
        lc[2] = math.min(255, math.floor(lc[2] * (1 - glow * 0.65) + 115 * glow))
        lc[3] = math.min(255, math.floor(lc[3] * (1 - glow * 0.85) + 10 * glow))

        la[1] = math.min(255, math.floor(la[1] * (1 - glow * 0.45) + 230 * glow))
        la[2] = math.min(255, math.floor(la[2] * (1 - glow * 0.60) + 95 * glow))
        la[3] = math.min(255, math.floor(la[3] * (1 - glow * 0.80) + 10 * glow))

        vc[1] = math.min(255, math.floor(255 * (1 - glow * 0.40) + 255 * glow))
        vc[2] = math.min(255, math.floor(255 * (1 - glow * 0.55) + 120 * glow))
        vc[3] = math.min(255, math.floor(255 * (1 - glow * 0.75) + 15 * glow))
    end

    if has_fn("set_lighting_color") then
        pcall(set_lighting_color, 0, lc[1])
        pcall(set_lighting_color, 1, lc[2])
        pcall(set_lighting_color, 2, lc[3])
    end
    if has_fn("set_lighting_color_ambient") then
        pcall(set_lighting_color_ambient, 0, la[1])
        pcall(set_lighting_color_ambient, 1, la[2])
        pcall(set_lighting_color_ambient, 2, la[3])
    end
    if has_fn("set_vertex_color") then
        pcall(set_vertex_color, 0, vc[1])
        pcall(set_vertex_color, 1, vc[2])
        pcall(set_vertex_color, 2, vc[3])
    end
    if has_fn("set_fog_color") then
        pcall(set_fog_color, 0, fog[1])
        pcall(set_fog_color, 1, fog[2])
        pcall(set_fog_color, 2, fog[3])
    end
    if has_fn("set_fog_intensity") then
        local fi = S.fogI / 100.0
        if isCamSubmerged then fi = math.max(fi, 0.96) end
        pcall(set_fog_intensity, math.min(1.0, math.max(0.8, fi)))
    end
    if has_fn("set_skybox_color") and S._sky then
        pcall(set_skybox_color, 0, clamp_ch(S._sky[1]))
        pcall(set_skybox_color, 1, clamp_ch(S._sky[2]))
        pcall(set_skybox_color, 2, clamp_ch(S._sky[3]))
    end

    if S.postfx then
        if has_fn("set_global_shader_flags_enabled") then pcall(set_global_shader_flags_enabled, true) end
        local function set_flag(name, val)
            if has_fn("set_shader_flag_enabled") and has_fn("set_shader_flag_value") and has_const(name) then
                pcall(set_shader_flag_enabled, _G[name], true)
                pcall(set_shader_flag_value, _G[name], val)
            end
        end
        set_flag("SHADER_FLAG_EXPOSURE", math.max(0.10, S.exposure / 100.0))
        set_flag("SHADER_FLAG_SATURATION", S.saturation / 100.0)
        set_flag("SHADER_FLAG_CONTRAST", math.min(1.10, math.max(0.90, S.contrast / 100.0)))
        set_flag("SHADER_FLAG_BRIGHTNESS", math.max(0.05, S.brightness / 100.0))
    else
        if has_fn("set_global_shader_flags_enabled") then pcall(set_global_shader_flags_enabled, false) end
        if has_fn("clear_all_shader_flags") then pcall(clear_all_shader_flags) end
    end

    if gBehaviorValues and S.infiniteDist then gBehaviorValues.InfiniteRenderDistance = 1 end

    if HAVE_ADD then
        ensure_lights(m)
        local isBurning = S.fireGlow and (m.action == ACT_BURNING_JUMP or m.action == ACT_BURNING_GROUND or m.action == ACT_BURNING_FALL)
        if light_ok(marioLightId) then
            if isBurning or glow > 0.25 then
                le_set_light_pos(marioLightId, m.pos.x, m.pos.y + 130, m.pos.z)
                le_set_light_color(marioLightId, 255, 105, 10)
                pcall(le_set_light_radius, marioLightId, 850)
                pcall(le_set_light_intensity, marioLightId, isBurning and 4.0 or (2.0 + glow * 2.5))
            elseif S.marioLightOn then
                le_set_light_pos(marioLightId, m.pos.x, m.pos.y + 150, m.pos.z)
                if isCamSubmerged and not in_vanilla_level(LEVEL_LLL) then
                    le_set_light_color(marioLightId, 130, 210, 255)
                else
                    le_set_light_color(marioLightId, S._marioCol[1], S._marioCol[2], S._marioCol[3])
                end
                pcall(le_set_light_radius, marioLightId, S._marioRadius)
                pcall(le_set_light_intensity, marioLightId, S.marioIntensity / 10.0)
            else
                pcall(le_set_light_intensity, marioLightId, 0.0)
            end
        end
        if light_ok(fillLightId) then
            local cx, cy, cz = m.pos.x, m.pos.y + 800, m.pos.z
            if gLakituState and gLakituState.curPos then cx, cy, cz = gLakituState.curPos.x, gLakituState.curPos.y + 400, gLakituState.curPos.z end
            le_set_light_pos(fillLightId, cx, cy, cz)
            local fc = S._fill or {200, 215, 255, 3000, 1.0}
            le_set_light_color(fillLightId, fc[1], fc[2], fc[3])
            pcall(le_set_light_radius, fillLightId, fc[4])
            pcall(le_set_light_intensity, fillLightId, glow > 0.2 and (fc[5] * 0.35) or fc[5])
        end
        if light_ok(flashLightId) then
            local r = (m.faceAngle and m.faceAngle.y or 0) * math.pi / 32768.0
            le_set_light_pos(flashLightId, m.pos.x + math.sin(r) * 350, m.pos.y + 150, m.pos.z + math.cos(r) * 350)
        end
    end
end

local function disable_rtx()
    if type(le_set_enabled) == "function" then pcall(le_set_enabled, false) end
    if has_fn("set_global_shader_flags_enabled") then pcall(set_global_shader_flags_enabled, false) end
    if has_fn("clear_all_shader_flags") then pcall(clear_all_shader_flags) end
    if light_ok(marioLightId) then pcall(le_remove_light, marioLightId) end
    if light_ok(fillLightId) then pcall(le_remove_light, fillLightId) end
    if light_ok(flashLightId) then pcall(le_remove_light, flashLightId) end
    marioLightId, fillLightId, flashLightId = nil, nil, nil
    clear_fire_pool()
    if gBehaviorValues then gBehaviorValues.InfiniteRenderDistance = 0 end
    pcall(function()
        if has_fn("set_lighting_color") then set_lighting_color(0, 255) set_lighting_color(1, 255) set_lighting_color(2, 255) end
        if has_fn("set_lighting_color_ambient") then set_lighting_color_ambient(0, 255) set_lighting_color_ambient(1, 255) set_lighting_color_ambient(2, 255) end
        if has_fn("set_fog_intensity") then set_fog_intensity(1.0) end
        if has_fn("set_vertex_color") then set_vertex_color(0, 255) set_vertex_color(1, 255) set_vertex_color(2, 255) end
    end)
end

local function on_hud_behind()
    if not S.enabled or not has_fn("djui_hud_set_resolution") then return end
    pcall(function()
        local np = gNetworkPlayers and gNetworkPlayers[0]
        if np and np.currActNum == 99 then return end
        local m = gMarioStates and gMarioStates[0]
        if not m or not gLakituState then return end
        djui_hud_set_resolution(RESOLUTION_DJUI)
        local w, h = djui_hud_get_screen_width(), djui_hud_get_screen_height()

        if S.underwaterTint then
            local camY = gLakituState.pos.y
            local lightRgb = has_fn("get_lighting_color") and {get_lighting_color(0), get_lighting_color(1), get_lighting_color(2)} or {255, 255, 255}
            if m.waterLevel and camY < m.waterLevel then
                local baseCol, alpha = COLOR_WATER, 100
                if in_vanilla_level(LEVEL_JRB) then baseCol = COLOR_JRB_WATER
                elseif in_vanilla_level(LEVEL_LLL) then baseCol, alpha = COLOR_LAVA, 175 end
                local finalCol = color_mul_table(baseCol, lightRgb)
                djui_hud_set_color(finalCol.r, finalCol.g, finalCol.b, alpha)
                djui_hud_render_rect(0, 0, w, h)
            elseif has_fn("find_poison_gas_level") and camY < find_poison_gas_level(m.pos.x, m.pos.z) then
                djui_hud_set_color(COLOR_POISON.r, COLOR_POISON.g, COLOR_POISON.b, 100)
                djui_hud_render_rect(0, 0, w, h)
            end
        end

        if S.fireGlow and fireGlowState.cur > 0.04 then
            local alpha = math.floor(fireGlowState.cur * 65)
            djui_hud_set_color(255, 115, 20, alpha)
            djui_hud_render_rect(0, 0, w, h)
        end

        if S.vignette then
            for _, b in ipairs({{a=35,d=0.05},{a=22,d=0.09},{a=12,d=0.14}}) do
                local th, tw = h * b.d, w * b.d
                djui_hud_set_color(0, 0, 0, b.a)
                djui_hud_render_rect(0, 0, w, th)
                djui_hud_render_rect(0, h - th, w, th)
                djui_hud_render_rect(0, 0, tw, h)
                djui_hud_render_rect(w - tw, 0, tw, h)
            end
        end
        djui_hud_set_color(255, 255, 255, 255)
    end)
end

local wasEnabled = true
hook_event(HOOK_UPDATE, function()
    if S.enabled then
        wasEnabled = true
        check_auto_preset()
        pcall(apply_frame)
    elseif wasEnabled then
        disable_rtx()
        wasEnabled = false
    end
end)

local function on_level_init()
    appliedModeOnce = false
    lastAutoLevel = nil
    lastInCastleZone = false
    clear_fire_pool()
    check_auto_preset()
    if S.enabled and HAVE_LE then
        le_set_ambient_color(clamp_ch(S.ambient[1]), clamp_ch(S.ambient[2]), clamp_ch(S.ambient[3]))
    end
end
hook_event(HOOK_ON_LEVEL_INIT, on_level_init)
hook_event(HOOK_ON_WARP, on_level_init)
if type(HOOK_ON_HUD_RENDER_BEHIND) ~= "nil" then
    hook_event(HOOK_ON_HUD_RENDER_BEHIND, on_hud_behind)
end

hook_mod_menu_checkbox("RTX Enabled", S.enabled, function(_, v) S.enabled = v if not v then disable_rtx() end save() end)
hook_mod_menu_checkbox("Auto-Preset per Level", S.autoPreset, function(_, v) S.autoPreset = v lastAutoLevel = nil save() end)
hook_mod_menu_checkbox("Fire & Explosion Glow", S.fireGlow, function(_, v) S.fireGlow = v if not v then clear_fire_pool() end save() end)
hook_mod_menu_checkbox("Underwater & Hazard Tint", S.underwaterTint, function(_, v) S.underwaterTint = v save() end)
hook_mod_menu_checkbox("Mario GI Light (follow)", S.marioLightOn, function(_, v) S.marioLightOn = v save() end)
hook_mod_menu_checkbox("Flashlight", S.flashlight, function(_, v) S.flashlight = v save() end)
hook_mod_menu_checkbox("Cinematic Vignette", S.vignette, function(_, v) S.vignette = v save() end)
hook_mod_menu_checkbox("Infinite Render Distance", S.infiniteDist, function(_, v) S.infiniteDist = v if gBehaviorValues then gBehaviorValues.InfiniteRenderDistance = v and 1 or 0 end save() end)
hook_mod_menu_checkbox("Extra Skybox Tint Blend", S.dynamicLevels, function(_, v) S.dynamicLevels = v save() end)
hook_mod_menu_checkbox("Post FX flags (risky, can darken)", S.postfx, function(_, v) S.postfx = v save() end)

hook_mod_menu_slider("Exposure (-50..50)", S.exposure + 50, 0, 100, function(_, v) S.exposure = v - 50 save() end)
hook_mod_menu_slider("Saturation (0..200%)", S.saturation, 0, 200, function(_, v) S.saturation = v save() end)
hook_mod_menu_slider("Contrast (0..200%)", S.contrast, 0, 200, function(_, v) S.contrast = v save() end)
hook_mod_menu_slider("Brightness (-50..50)", S.brightness + 50, 0, 100, function(_, v) S.brightness = v - 50 save() end)
hook_mod_menu_slider("Fog Density (85..110)", S.fogI - 80, 5, 30, function(_, v) S.fogI = v + 80 save() end)
hook_mod_menu_slider("Mario Light Power (0..40)", S.marioIntensity, 0, 40, function(_, v) S.marioIntensity = v save() end)
hook_mod_menu_slider("ToneMap 0=TotW 1=W 2=Clamp 3=Reinh", S.tone, 0, 3, function(_, v) S.tone = v save() end)

hook_mod_menu_button("!!! FIX DARKNESS (Emergency Bright)", function() S.autoPreset = false apply_preset("bright") end)
hook_mod_menu_button("Preset: RTX Day", function() S.autoPreset = false apply_preset("day") end)
hook_mod_menu_button("Preset: RTX Sunset", function() S.autoPreset = false apply_preset("sunset") end)
hook_mod_menu_button("Preset: RTX Night Neon", function() S.autoPreset = false apply_preset("night") end)
hook_mod_menu_button("Preset: RTX Horror", function() S.autoPreset = false apply_preset("horror") end)

if type(hook_chat_command) == "function" then
    hook_chat_command("rtx", "auto|bright|day|sunset|night|horror|on|off|diag", function(msg)
        msg = (msg or ""):lower():gsub("^%s+", ""):gsub("%s+$", "")
        if msg == "auto" then S.autoPreset = true lastAutoLevel = nil check_auto_preset() save() return true end
        if PRESETS[msg] then S.autoPreset = false apply_preset(msg) return true end
        if msg == "on" then S.enabled = true save() return true end
        if msg == "off" then S.enabled = false disable_rtx() save() return true end
        if msg == "fix" or msg == "bright" then S.autoPreset = false apply_preset("bright") return true end
        if msg == "diag" then
            if has_fn("djui_chat_message_create") then
                djui_chat_message_create("[RTX] preset=" .. tostring(S.preset) .. " auto=" .. tostring(S.autoPreset) .. " lvl=" .. tostring(gNetworkPlayers[0].currLevelNum))
            end
            return true
        end
        return true
    end)
end

print("[RTX] Fake path-tracing + Castle Zone + Auto Level Presets loaded.")

