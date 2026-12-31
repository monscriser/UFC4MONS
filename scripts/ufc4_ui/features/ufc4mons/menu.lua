-- UFC4MONS in the game's own menus:
-- - "UFC4MONS" in the place of "Online", whose servers this port does not use, with the options that
--   apply at once and the game's own settings; "Quit game" in the place of "Settings";
-- - the fighter selection asks for the fighter without the game's wait of 15 frames.
-- The game loads this file as a requirement of its menu (mainmenuhelper.lreq, a name it looks for
-- and does not have); none of its files is changed or copied. Every change is made through pcall:
-- with another version of the menus, they stay as the game has them.
-- This Lua has no "io". The runtime (src/ufc4_menu.c) answers json.load of
-- /features/ufc4mons/call/<number>_<request>.json with the options as they are then.
local G = getfenv(0)
if G.ufc4mons_menu then return G.ufc4mons_menu end
local Menu = { state = {}, page = "root", own = {} }
G.ufc4mons_menu = Menu

local TEXT = {
    en = {
        cheats = "CHEATS", cheatsHover = "Points, money, fighters and save", save = "SAVE", evo = "EVOLUTION POINTS", money = "CAREER MONEY", brightness = "PICTURE BRIGHTNESS", atRestart = "Done when the game restarts",
        undo = "RESTORE THE SAVE FROM BEFORE THE CHANGE", undoHover = "The save as it was before the change", undoNone = "No change to undo", undoTitle = "RESTORE THE OLD SAVE?", undoBody = "Do you really want to restore the old save? What you played in Career after the change is lost, and the game restarts.", undoYes = "RESTORE", cancel = "CANCEL",
        saved = "In the save: ", skip = "SKIP OPENING VIDEO", skipHover = "The video when the game opens", entrance = "SKIP FIGHTERS' ENTRANCE", entranceHover = "Straight to the octagon",
        hover = "Options, trophies and extras", quit = "QUIT GAME", quitHover = "Close UFC 4", sure = "ARE YOU SURE?", quitBody = "Are you sure? UFC 4 will be closed.",
        on = "ON", off = "OFF", none = "UNLIMITED", low = "LOW", medium = "MEDIUM", high = "HIGH", custom = "CUSTOM",
        window = "WINDOW", full = "FULL SCREEN", now = "Applies at once", needsRestart = "Applies when the game starts again", restart = "RESTART THE GAME", restartHover = "Close and open UFC 4 again",
        visual = "VISUAL", controls = "CONTROLS", audio = "AUDIO", game = "GAME", trophies = "TROPHIES",
        options = "OPTIONS", leave = "QUIT",
        restartTitle = "RESTART THE GAME?", restartBody = "Some changes only apply after a restart. Restart the game now?", restartNow = "RESTART NOW", later = "LATER", back = "BACK", backHover = "To the first page of UFC4MONS", image = "IMAGE", display = "DISPLAY", effects = "EFFECTS", extras = "EXTRAS",
        lens = "LENS", visualHover = "Display, image and effects", controlsHover = "Controller, keyboard and mouse",
        audioHover = "Volume, music and trophy sound", gameHover = "Gameplay, hints and language",
        trophiesHover = "Your trophies in this game",
        calibration = "BRIGHTNESS AND CALIBRATION", gameControls = "FIGHT CONTROLS", mix = "SOUND PRESETS",
        match = "FIGHT", fight = "IN THE FIGHT", fightHover = "Camera, indicators and accessibility", hud = "INDICATORS", more = "MORE",
        master = "MAIN VOLUME", volume = "VOLUME", voices = "MUSIC AND COMMENTARY",
        level = "GRAPHICS LEVEL", aa = "ANTI-ALIASING", aniso = "TEXTURE FILTER", limit = "FPS LIMIT", fps = "FPS COUNTER",
        scene = "RESOLUTION", screen = "SCREEN MODE",
        shadows = "SHADOWS", crowd = "CROWD", bloom = "BLOOM", blur = "MOTION BLUR", grain = "FILM GRAIN", vignette = "VIGNETTE",
        rumble = "VIBRATION", xbox = "BUTTON ICONS", mouse = "MOUSE AS STICKS", sound = "TROPHY SOUND",
        dlc = "UNLOCK FIGHTERS", lang = "LANGUAGE",
        bronze = "BRONZE", silver = "SILVER", gold = "GOLD", done = "COMPLETED", career = "CAREER",
        wins = "WINS", nextFight = "NEXT FIGHT", champion = "CHAMPION", rank = "RANKING", fans = "FANS",
    },
    pt = {
        cheats = "CHEATS", cheatsHover = "Pontos, dinheiro, lutadores e save", save = "SAVE", evo = "PONTOS DE EVOLUÇÃO", money = "DINHEIRO DA CARREIRA", brightness = "BRILHO DA IMAGEM", atRestart = "Feito ao reiniciar o jogo",
        undo = "RESTAURAR SAVE ANTES DA ALTERAÇÃO", undoHover = "Volta o save de antes da alteração", undoNone = "Nenhuma alteração para desfazer", undoTitle = "RESTAURAR O SAVE ANTIGO?", undoBody = "Quer realmente restaurar o save antigo? O que você jogou na Carreira depois da alteração se perde, e o jogo reinicia.", undoYes = "RESTAURAR", cancel = "CANCELAR",
        saved = "No save: ", skip = "PULAR ABERTURA DO JOGO", skipHover = "O vídeo que toca quando o jogo abre", entrance = "PULAR ENTRADA DOS LUTADORES", entranceHover = "Direto para o octógono",
        hover = "Opções, conquistas e extras", quit = "SAIR DO JOGO", quitHover = "Fechar o UFC 4", sure = "CERTEZA?", quitBody = "Certeza? O UFC 4 será fechado.",
        on = "LIGADO", off = "DESLIGADO", none = "SEM LIMITE", low = "BAIXO", medium = "MÉDIO", high = "ALTO", custom = "PERSONALIZADO",
        window = "JANELA", full = "TELA CHEIA", now = "Vale na hora", needsRestart = "Vale quando o jogo abrir de novo", restart = "REINICIAR O JOGO", restartHover = "Fechar e abrir o UFC 4 de novo",
        visual = "VISUAL", controls = "CONTROLES", audio = "ÁUDIO", game = "JOGO", trophies = "CONQUISTAS",
        options = "OPÇÕES", leave = "SAIR",
        restartTitle = "REINICIAR O JOGO?", restartBody = "Algumas alterações só valem depois de reiniciar. Reiniciar o jogo agora?", restartNow = "REINICIAR AGORA", later = "DEPOIS", back = "VOLTAR", backHover = "Para o início do UFC4MONS", image = "IMAGEM", display = "TELA", effects = "EFEITOS", extras = "EXTRAS",
        lens = "LENTE", visualHover = "Tela, imagem e efeitos", controlsHover = "Controle, teclado e mouse",
        audioHover = "Volume, música e som de conquista", gameHover = "Jogabilidade, dicas e idioma",
        trophiesHover = "Suas conquistas neste jogo",
        calibration = "BRILHO E CALIBRAÇÃO", gameControls = "COMANDOS DA LUTA", mix = "MIXAGENS PRONTAS",
        match = "LUTA", fight = "VISUAL DA LUTA", fightHover = "Câmera, indicadores e acessibilidade", hud = "INDICADORES", more = "MAIS",
        master = "VOLUME GERAL", volume = "VOLUME", voices = "MÚSICA E NARRAÇÃO",
        level = "NÍVEL GRÁFICO", aa = "SUAVIZAÇÃO", aniso = "FILTRO DE TEXTURA", limit = "LIMITE DE FPS", fps = "CONTADOR DE FPS",
        scene = "RESOLUÇÃO", screen = "MODO DE TELA",
        shadows = "SOMBRAS", crowd = "PLATEIA", bloom = "BRILHO DAS LUZES", blur = "DESFOQUE DE MOVIMENTO", grain = "GRANULADO", vignette = "BORDAS ESCURAS",
        rumble = "VIBRAÇÃO", xbox = "ÍCONES DOS BOTÕES", mouse = "MOUSE COMO ANALÓGICO", sound = "SOM DE CONQUISTA",
        dlc = "LIBERAR LUTADORES", lang = "IDIOMA",
        bronze = "BRONZE", silver = "PRATA", gold = "OURO", done = "COMPLETO", career = "CARREIRA",
        wins = "VITÓRIAS", nextFight = "PRÓXIMA LUTA", champion = "CAMPEÃO", rank = "RANKING", fans = "FÃS",
    },
    es = {
        cheats = "TRUCOS", cheatsHover = "Puntos, dinero, peleadores y partida", save = "PARTIDA", evo = "PUNTOS DE EVOLUCIÓN", money = "DINERO DE LA CARRERA", brightness = "BRILLO DE LA IMAGEN", atRestart = "Se hace al reiniciar el juego",
        undo = "RESTAURAR PARTIDA ANTES DEL CAMBIO", undoHover = "Vuelve a la partida de antes del cambio", undoNone = "Ningún cambio que deshacer", undoTitle = "¿RESTAURAR LA PARTIDA ANTIGUA?", undoBody = "¿Quieres restaurar la partida antigua? Lo jugado en Carrera después del cambio se pierde, y el juego se reinicia.", undoYes = "RESTAURAR", cancel = "CANCELAR",
        saved = "En la partida: ", skip = "SALTAR VÍDEO DE APERTURA", skipHover = "El vídeo al abrir el juego", entrance = "SALTAR ENTRADA DE PELEADORES", entranceHover = "Directo al octágono",
        hover = "Opciones, trofeos y extras", quit = "SALIR DEL JUEGO", quitHover = "Cerrar UFC 4", sure = "¿SEGURO?", quitBody = "¿Seguro? UFC 4 se cerrará.",
        on = "ACTIVADO", off = "DESACTIVADO", none = "SIN LÍMITE", low = "BAJO", medium = "MEDIO", high = "ALTO", custom = "PERSONALIZADO",
        window = "VENTANA", full = "PANTALLA COMPLETA", now = "Se aplica al momento", needsRestart = "Se aplica al abrir de nuevo el juego", restart = "REINICIAR EL JUEGO", restartHover = "Cerrar y abrir UFC 4 de nuevo",
        visual = "VISUAL", controls = "CONTROLES", audio = "AUDIO", game = "JUEGO", trophies = "TROFEOS",
        options = "OPCIONES", leave = "SALIR",
        restartTitle = "¿REINICIAR EL JUEGO?", restartBody = "Algunos cambios solo se aplican al reiniciar. ¿Reiniciar el juego ahora?", restartNow = "REINICIAR AHORA", later = "DESPUÉS", back = "VOLVER", backHover = "Al inicio de UFC4MONS", image = "IMAGEN", display = "PANTALLA", effects = "EFECTOS", extras = "EXTRAS",
        lens = "LENTE", visualHover = "Pantalla, imagen y efectos", controlsHover = "Mando, teclado y ratón",
        audioHover = "Volumen, música y sonido de trofeo", gameHover = "Jugabilidad, consejos e idioma",
        trophiesHover = "Tus trofeos en este juego",
        calibration = "BRILLO Y CALIBRACIÓN", gameControls = "MANDOS DE LA PELEA", mix = "MEZCLAS LISTAS",
        match = "PELEA", fight = "VISUAL DE LA PELEA", fightHover = "Cámara, indicadores y accesibilidad", hud = "INDICADORES", more = "MÁS",
        master = "VOLUMEN GENERAL", volume = "VOLUMEN", voices = "MÚSICA Y NARRACIÓN",
        level = "NIVEL GRÁFICO", aa = "SUAVIZADO", aniso = "FILTRO DE TEXTURAS", limit = "LÍMITE DE FPS", fps = "CONTADOR DE FPS",
        scene = "RESOLUCIÓN", screen = "MODO DE PANTALLA",
        shadows = "SOMBRAS", crowd = "PÚBLICO", bloom = "BRILLO DE LAS LUCES", blur = "DESENFOQUE DE MOVIMIENTO", grain = "GRANO", vignette = "BORDES OSCUROS",
        rumble = "VIBRACIÓN", xbox = "ICONOS DE BOTONES", mouse = "RATÓN COMO PALANCA", sound = "SONIDO DE TROFEO",
        dlc = "DESBLOQUEAR PELEADORES", lang = "IDIOMA",
        bronze = "BRONCE", silver = "PLATA", gold = "ORO", done = "COMPLETO", career = "CARRERA",
        wins = "VICTORIAS", nextFight = "PRÓXIMA PELEA", champion = "CAMPEÓN", rank = "RANKING", fans = "FANS",
    },
}

-- The pages of UFC4MONS. The menu's art shows the lines in three groups of 5, 3 and 3, each with its
-- heading, and keeps on the screen the lines a shorter page does not have: every page has the 11, the last
-- ones empty. A line is an option (its name in the runtime's state), "page:<name>", "own:<id of the game's
-- entry>[:<text>]", "set:<a setting of the game>", "undo", "trophies", "restart", "back" or "quit".
local PAGES = {
    root = { "options", "extras", "leave",
        "page:visual", "page:controls", "page:audio", "page:game", "trophies",
        "page:cheats", "own:settingsManual", "own:settingsCredits",
        "back", "restart", "quit" },
    cheats = { "cheats", "save", "",
        "evo", "money", "dlc", "skip", "entrance",
        "undo", "back" },
    visual = { "display", "image", "effects",
        "scene", "screen", "limit", "fps", "own:settingsVisuals:calibration",
        "level", "aa", "aniso" },
    effects = { "effects", "lens", "match",
        "shadows", "crowd", "bloom", "set:global_momentary_stun_visual_effects_enabled", "brightness",
        "blur", "grain", "vignette",
        "page:fight" },
    fight = { "fight", "hud", "more",
        "set:global_camera_style", "set:hudopacity_setting", "set:mainmenu_show_clock",
        "set:render_turn_off_flashes", "set:render_colour_blind",
        "set:mainmenu_show_fighter_hud", "set:mainmenu_show_ground_hud", "set:mainmenu_show_defensive_hud",
        "set:mainmenu_show_advantage_meter_hud", "back" },
    controls = { "controls", "", "",
        "own:settingsControls:gameControls", "rumble", "set:setting_haptic_feedback", "xbox", "mouse" },
    audio = { "volume", "voices", "more",
        "set:audio_master_volume", "set:audio_commentary_volume", "set:audio_trainers_volume",
        "set:audio_crowds_volume", "set:audio_sfx_volume",
        "set:audio_music_volume", "set:audio_commentary_language", "set:subtitles_enabled",
        "sound", "own:settingsMusic", "own:settingsAudio:mix" },
    game = { "game", "", "",
        "set:mainmenugameplay_round_length", "set:mainmenu_grapple_assist_type",
        "set:mainmenu_show_user_recommendations", "lang", "own:settingsLegalAgreements" },
}
local LINES = {} -- of each page, without the empty ones
for name, page in pairs(PAGES) do
    LINES[name] = #page - 3
    for i = #page + 1, 14 do page[i] = "" end
end
local PARENT = { fight = "effects" }
-- "visual" has more lines than the art: it goes on in "effects", reached by going down past its last line and
-- left by going up from the first. For the player it is one page.
local NEXT, BEFORE = { visual = "effects" }, { effects = "visual" }
-- The categories of the game's own settings that hold the "set:" lines (its service "Settings").
local CATEGORIES = { "mainmenugamplaysettings", "hudopacity", "render", "audio" }
local VOLUMES = { "audio_master_volume", "audio_commentary_volume", "audio_trainers_volume",
    "audio_crowds_volume", "audio_sfx_volume", "audio_music_volume" }
local VOLUME_DATA = { "Audio_Master_Volume", "Commentary_Volume", "Trainers_Volume", "Crowds_Volume",
    "SFX_Volume", "Music_Volume" }
local LIVE = { brightness = true, aa = true, aniso = true, limit = true, fps = true, rumble = true, mouse = true, sound = true, skip = true, entrance = true }
local PREFIX = "ufc4mons:"

local calls = 0
local function call(request, done)
    calls = calls + 1
    request = string.sub(request, 1, 60) -- a long path overruns a buffer of the game, which closes it
    json.load(function(reply) if reply and done then pcall(done, reply) end end,
        string.format("/features/ufc4mons/call/%05d_%s.json", calls, request))
end

-- Runs `f`; a problem goes to the runtime's log and never to the game.
local function safely(f)
    local ok, problem = pcall(f)
    if not ok then pcall(call, "error-" .. string.gsub(string.gsub(tostring(problem), "^.*menu.lua%p*", ""), "[^%w%.:]", "-")) end
end

local function grouped(value) -- 1250000: 1.250.000, with a comma in English
    local mark = Menu.text == TEXT.en and "," or "."
    local text = string.gsub(string.reverse(value), "(%d%d%d)", "%1" .. mark)
    return (string.gsub(string.reverse(text), "^%p", ""))
end

local function valueText(name)
    local t, value = Menu.text, tostring(Menu.state[name])
    if name == "limit" then return value == "0" and t.none or value .. " FPS" end
    if name == "aniso" then return value == "0" and t.off or value .. "X" end
    if name == "aa" then return value == "0" and t.off or value end
    if name == "level" then return ({ ["0"] = t.low, ["1"] = t.medium, ["2"] = t.high })[value] or t.custom end
    if name == "scene" then return ({ ["1"] = "1080P", ["2"] = "1440P", ["3"] = "4K", ["4"] = "720P", ["5"] = "540P" })[value] or "900P" end
    if name == "brightness" then return value .. "%" end
    if name == "evo" then return grouped(value) end
    if name == "money" then return "$ " .. grouped(value) end
    if name == "screen" then return value == "1" and t.full or t.window end
    if name == "xbox" then return value == "1" and "XBOX" or "PLAYSTATION" end
    if name == "lang" then return ({ ["0"] = "PORTUGUÊS", ["1"] = "ENGLISH", ["2"] = "ESPAÑOL" })[value] or value end
    if name == "rumble" then return Menu.rumbleOn() and t.on or t.off end
    return value == "1" and t.on or t.off
end

-- The game's own settings: their names, values and descriptions come translated from its service.
local function ownIndex(setting)
    local key = setting.unique_key
    for i, value in ipairs(setting.setting_values or {}) do
        if value == setting.value then return i end
        if key and type(value) == "table" and type(setting.value) == "table" and value[key] == setting.value[key] then
            return i
        end
    end
    return 1
end

local function ownLabel(menu, setting)
    if (setting.label or "") == "" then return Menu.text.master end -- the main volume has no name
    return (string.gsub(menu.loc.ToUpper(setting.label), "%s+$", ""))
end

local function ownText(menu, setting)
    if string.find(setting.name, "^audio_.*_volume$") then return tostring(math.floor(setting.value + 0.5)) end
    return menu.loc.ToUpper(tostring((setting.setting_labels or {})[ownIndex(setting)] or "-"))
end

function Menu.rumbleOn()
    local own = Menu.own.setting_controller_vibration
    return Menu.state.rumble == "1" and (not own or own.value == 1)
end

-- What a volume leaves in the game's settings, like its own screen: the levels, as the preset "custom".
local function volumes()
    local all, levels = {}, {}
    for i, name in ipairs(VOLUMES) do
        levels[i] = Menu.own[name].value
        all[i] = { name = name, value = levels[i] }
    end
    table.insert(all, { name = "audio_tabs_data", value = { true, false, false, false, false } })
    table.insert(all, { name = "audio_custom_preset", value = levels })
    return all
end

-- The game writes its own settings to the profile only when its settings screen closes: the same request is made
-- here on the way out of a page. `after` runs when nothing is left to write.
local waiting = {}
local function saveOwn(menu, after)
    if after then waiting[#waiting + 1] = after end
    if Menu.saving then return end
    local function done()
        Menu.saving = false
        if Menu.unsaved then return saveOwn(menu) end
        local all = waiting
        waiting = {}
        for _, f in ipairs(all) do safely(f) end
    end
    if not Menu.unsaved then return done() end
    Menu.unsaved, Menu.saving = false, true
    if not pcall(function() menu.api("SaveLoad").RequestSave(-1, { "PROFILE" }, nil, function() done() end) end) then done() end
end

local function changeOwn(menu, name, step)
    local setting = Menu.own[name]
    local changed = { setting }
    if string.find(name, "^audio_.*_volume$") then
        setting.value = math.max(0, math.min(100, (math.floor(setting.value / 5 + 0.5) + step) * 5))
        changed = volumes()
    else
        local count = #setting.setting_values
        setting.value = setting.setting_values[(ownIndex(setting) - 1 + step) % count + 1]
        changed = { { name = name, value = setting.value } }
    end
    menu.api("Settings").SetSettings(function() end, changed)
    Menu.unsaved = true
    call("set-" .. name .. "-" .. string.gsub(tostring(setting.value), "[^%w%.]", "-"))
end

local function quitEntry(id)
    return { id = id, hoverType = "typeBasic", hasSubMenu = false, navigate = PREFIX .. "quit",
        title = Menu.sure and Menu.text.sure or Menu.text.quit, hoverString = Menu.text.quitHover, enabled = true }
end

local function line(menu, what)
    local t = Menu.text
    local kind, name, title = string.match(what, "^(%w+):(%w+):?(%w*)$")
    if kind == "own" then
        local own = menu.ufc4monsOwn[name]
        if own and title ~= "" then own.title = t[title] end
        return own
    end
    if what == "" then
        return { id = "ufc4mons_blank", hoverType = "typeBasic", title = "", hoverString = "", enabled = false }
    end
    if what == "quit" then return quitEntry("ufc4mons_quit") end
    local entry = { id = "ufc4mons_" .. what, hoverType = "typeBasic", navigate = PREFIX .. what, enabled = true }
    local setting = Menu.own[string.match(what, "^set:(.*)$") or ""]
    if string.find(what, "^set:") then
        entry.enabled = setting ~= nil
        entry.title = setting and ownLabel(menu, setting) .. ":  < " .. ownText(menu, setting) .. " >" or "-"
        local text = setting and setting.description or ""
        entry.hoverString = #text > 0 and #text <= 40 and text or t.now -- a longer one covers other lines
    elseif what == "back" or what == "restart" then
        entry.title, entry.hoverString = t[what], t[what .. "Hover"]
    elseif what == "undo" then
        entry.enabled = Menu.state.undo == "1"
        entry.title, entry.hoverString = t.undo, entry.enabled and t.undoHover or t.undoNone
    elseif (what == "evo" or what == "money") and not Menu.state[what] then -- no career, or one this cannot read
        entry.title, entry.hoverString, entry.enabled = t[what] .. ":  -", "", false
    elseif kind == "page" or what == "trophies" then
        entry.title, entry.hoverString = t[name or what], t[(name or what) .. "Hover"]
    else
        entry.title = t[what] .. ":  < " .. valueText(what) .. " >"
        entry.hoverString = (what == "skip" or what == "entrance") and t[what .. "Hover"] or LIVE[what] and t.now or t.needsRestart
        local saved = Menu.state[what .. "saved"]
        if saved then entry.hoverString = saved == Menu.state[what] and t.atRestart or t.saved .. grouped(saved) end
        entry.enabled = Menu.state[what] ~= nil
    end
    return entry
end

-- Puts the entries in a menu's data; called again whenever something changes. The ids that stay are
-- those of the art of each entry.
local function decorate(menu)
    if not Menu.text or not menu.mMenuWidgetData then return end
    local top, settings = menu.mMenuWidgetData.topTierData.list, menu.mMenuWidgetData.settingsData
    if not menu.ufc4monsOwn then
        local online, original
        for _, entry in ipairs(top) do
            if entry.id == "competitive" then online = entry elseif entry.id == "settings" then original = entry end
        end
        for i, entry in ipairs(top) do
            if entry == original then table.remove(top, i) break end
        end
        online.title, online.hoverString = "UFC4MONS", Menu.text.hover
        online.child, online.navigate, online.enabled = original.child, original.navigate, true
        local own = {}
        for _, entry in ipairs(settings.list) do
            own[entry.id] = entry
            if original.enabled == false then entry.enabled = false end
        end
        table.insert(top, quitEntry("settings"))
        menu.ufc4monsOwn = own
    end
    local page, list = PAGES[Menu.page], {}
    for i = 4, #page do
        table.insert(list, line(menu, page[i]))
    end
    settings.title = Menu.page == "root" and "UFC4MONS" or "UFC4MONS / " .. Menu.text[BEFORE[Menu.page] or Menu.page]
    for i = 1, 3 do settings["tierHeader_" .. (i - 1)] = Menu.text[page[i]] or "" end
    settings.list = list
    top[#top] = quitEntry("settings")
end

-- After a choice the menu's art leaves the screen, as for a mode of the game. This brings it back
-- the way the game does when a screen closes. `line`: of the submenu; nil: the last of the main menu, or the entry UFC4MONS (`onEntry`).
local function reopen(menu, line, onEntry)
    decorate(menu)
    local data = menu.mMenuWidgetData
    local top = data.topTierData
    top.index = #top.list - 1
    for i, entry in ipairs(top.list) do
        if onEntry and entry.id == "competitive" then top.index = i - 1 end
    end
    if line then
        for i, entry in ipairs(top.list) do
            if entry.id == "competitive" then
                top.index, top.subMenuActive, top.currentChild, top.childEvent = i - 1, true, entry.child, entry.navigate
            end
        end
        data.settingsData.index = line - 1
    end
    menu.iPublish(menu.BINDINGS.HOMEPAGE_DATA, data)
    top.subMenuActive = false
end

local function takeState(reply)
    Menu.state, Menu.text = reply, TEXT[reply.text] or TEXT.en
    local menu = Menu.current
    if not menu or not menu.mMenuWidgetData then return end
    if Menu.line then
        safely(function() reopen(menu, Menu.line) end)
    else
        safely(function() decorate(menu) menu.iPublish(menu.BINDINGS.HOMEPAGE_DATA, menu.mMenuWidgetData) end)
    end
end

-- The keys that mean something else on this line (runtime_pad_menu_arrows, src/runtime_pad.c); nil: none.
local function arrows(index)
    local what, flags = index and PAGES[Menu.page][index + 4], 0
    if what and what ~= "" then
        if what ~= "back" and what ~= "restart" and what ~= "trophies" and what ~= "quit" and what ~= "undo"
            and (string.find(what, "^set:") or not string.find(what, ":", 1, true)) then flags = 1 end
        local lines, list = LINES[Menu.page], Menu.current and Menu.current.mMenuWidgetData.settingsData.list
        if lines < 11 and index + 1 == lines and not NEXT[Menu.page] then flags = flags + 2 end
        if lines < 11 and index == 0 and not BEFORE[Menu.page] then flags = flags + 8 end
        -- a line that is off takes no Cross: there Circle stays the game's
        if Menu.page ~= "root" and list and list[index + 1] and list[index + 1].enabled ~= false then flags = flags + 4 end
    end
    if flags ~= Menu.arrows then
        Menu.arrows = flags
        safely(function() call("arrows-" .. flags) end)
    end
end

-- Opens a page of the submenu, on the line of `from` (a page), on `at` or on the first one.
local function show(menu, page, from, at)
    Menu.page, Menu.line = page, at or 1
    from = BEFORE[from] or from
    for i = 4, #PAGES[page] do
        if PAGES[page][i] == "page:" .. tostring(from) then Menu.line = i - 3 end
    end
    reopen(menu, Menu.line)
    arrows(Menu.line - 1)
end

-- Back to the save from before the last change: asked first, and done by the launcher at the restart.
local function askRestore(menu)
    local t = Menu.text
    arrows()
    menu.nav.Event(nil, "show_homepage_error_popup", {
        title = t.undoTitle, body = t.undoBody, localize = false, defaultButton = 0,
        -- the popup starts on its first button whatever defaultButton says: the harmless one
        buttons = { { label = t.cancel, localize = false, isDefaultBackOperation = true },
            { label = t.undoYes, localize = false } },
        callback = function(_, index)
            menu.nav.Event(nil, "hide_homepage_error_popup")
            if index == 1 then
                return call("next-undo", function() saveOwn(menu, function() call("restart") end) end)
            end
            safely(function() reopen(menu, Menu.line) arrows(Menu.line - 1) end)
        end,
    })
end

-- On the way out of UFC4MONS with changes that need a restart: the game's own popup (its home page
-- shows the data of this event). "Later" is asked again only after another change.
local function askRestart(menu, always)
    local pending, t = Menu.state.pending or "", Menu.text
    if not always and (pending == "" or pending == Menu.asked) then return end
    Menu.asked = pending
    menu.nav.Event(nil, "show_homepage_error_popup", {
        title = t.restartTitle, body = t.restartBody, localize = false, defaultButton = 0,
        buttons = { { label = t.restartNow, localize = false },
            { label = t.later, localize = false, isDefaultBackOperation = true } },
        callback = function(_, index)
            menu.nav.Event(nil, "hide_homepage_error_popup")
            if index ~= 0 then return safely(function() call("later") end) end
            saveOwn(menu, function() call("restart") end)
        end,
    })
end

-- "Quit game": the same popup. A second press on the entry cannot be the answer: the menu drawn again after
-- a choice on its first level does not take one on the same line. False where the popup does not exist.
local function askQuit(menu)
    if not menu.api(menu.API.HOMEPAGE_COLLECTION).GetData(menu.API.IS_HOME_KEY) then return false end
    local t, inside = Menu.text, Menu.inside and Menu.page == "root"
    menu.nav.Event(nil, "show_homepage_error_popup", {
        title = t.sure, body = t.quitBody, localize = false, defaultButton = 0,
        buttons = { { label = t.quit, localize = false },
            { label = t.back, localize = false, isDefaultBackOperation = true } },
        callback = function(_, index)
            menu.nav.Event(nil, "hide_homepage_error_popup")
            if index == 0 then return saveOwn(menu, function() call("quit") end) end
            Menu.line = inside and #PAGES.root - 3 or nil
            -- on the line it left, the main menu would not take the next press
            safely(function() reopen(menu, Menu.line, "ufc4mons") end)
        end,
    })
    return true
end

-- The service gives the volumes without their values: they come from the game's data, 0 to 100.
local function loadVolumes(menu)
    for i, name in ipairs(VOLUMES) do
        local setting = Menu.own[name]
        if setting and setting.value == nil then
            setting.value = 100 -- the game's own start
            menu.mRequestContext.RequestService("ufc:01.00.00:noa:settings:get", { name = VOLUME_DATA[i], params = {
                noa_category_name = "DataCat_UserSettings", noa_data_name = VOLUME_DATA[i] } }, function(success, output)
                if success and output and type(output.value) == "number" then setting.value = output.value end
                call("volume-" .. VOLUME_DATA[i] .. "-" .. tostring(output and output.value))
            end)
        end
    end
end

local function hookMainMenu(class)
    local initMenuData, selectionMade = class._initMenuData, class._selectionMade
    local closeSubTier, menuUp = class._closeSubTierCallback, class._menuUpCallback
    local indexChanged = class._indexChangedCallback

    class._initMenuData = function(self, ...)
        initMenuData(self, ...)
        self.ufc4monsOwn = nil
        Menu.current, Menu.sure, Menu.line = self, false, nil
        Menu.page, Menu.leaving = Menu.leaving or "root", nil -- back from a screen of the game
        safely(function() decorate(self) end)
        arrows()
        for _, category in ipairs(CATEGORIES) do
            safely(function()
                self.api("Settings").GetSettings(function(list)
                    safely(function()
                        for _, setting in ipairs(list) do Menu.own[setting.name] = setting end
                        loadVolumes(self)
                        decorate(self)
                        self.iPublish(self.BINDINGS.HOMEPAGE_DATA, self.mMenuWidgetData)
                    end)
                end, category)
            end)
        end
    end

    class._indexChangedCallback = function(self, action, params)
        indexChanged(self, action, params)
        local top = self.mMenuWidgetData and self.mMenuWidgetData.topTierData.list
        if not params.subtier then
            Menu.inside = top and top[(params.index or -1) + 1] and top[params.index + 1].id == "competitive"
        end
        if params.subtier and Menu.inside and PAGES[Menu.page][(params.index or 0) + 4] == "" then
            local page = Menu.page
            if NEXT[page] then return safely(function() show(self, NEXT[page]) end) end
            if BEFORE[page] then return safely(function() show(self, BEFORE[page], nil, LINES[BEFORE[page]]) end) end
            Menu.line = LINES[page] -- past the end of a short page
            return safely(function() reopen(self, Menu.line) arrows(Menu.line - 1) end)
        end
        arrows(params.subtier and Menu.inside and params.index or nil)
    end

    local function chosen(self, action, params)
        local name = type(params.navigate) == "string" and string.match(params.navigate, "^" .. PREFIX .. "(.*)")
        if not name then
            if not params.hasSubMenu then Menu.leaving = Menu.page end
            arrows()
            return selectionMade(self, action, params)
        end
        Menu.current = self
        safely(function()
            if name == "quit" then
                if askQuit(self) then return end
                if Menu.sure then return saveOwn(self, function() call("quit") end) end
                Menu.sure = true
                Menu.line = Menu.inside and Menu.page == "root" and #PAGES.root - 3 or nil
                return reopen(self, Menu.line)
            end
            Menu.sure = false
            for i = 4, #PAGES[Menu.page] do
                if PAGES[Menu.page][i] == name then Menu.line = i - 3 end
            end
            local page = string.match(name, "^page:(%w+)$")
            if page == "cheats" then -- its values come from the save
                return call("career", function(reply) safely(function() Menu.state = reply show(self, page) end) end)
            end
            if page then return show(self, page) end
            if name == "undo" then return askRestore(self) end
            if name == "back" then saveOwn(self) end
            if name == "back" and Menu.page == "root" then
                Menu.line = nil
                reopen(self, nil, "ufc4mons")
                return askRestart(self)
            end
            if name == "back" then return show(self, PARENT[Menu.page] or "root", Menu.page) end
            if name == "restart" then
                reopen(self, Menu.line)
                return askRestart(self, true)
            end
            local own = string.match(name, "^set:(.*)$")
            if own then
                return call("state", function(reply)
                    safely(function() changeOwn(self, own, tonumber(reply.step) or 1) reopen(self, Menu.line) end)
                end)
            end
            if name == "rumble" then -- the game's own switch and the launcher's are one here
                local on, setting = not Menu.rumbleOn(), Menu.own.setting_controller_vibration
                if setting then
                    setting.value = on and 1 or 0
                    self.api("Settings").SetSettings(function() end, { { name = setting.name, value = setting.value } })
                    Menu.unsaved = true
                end
                return call((Menu.state.rumble == "1") ~= on and "next-rumble" or "state", takeState)
            end
            call(name == "trophies" and name or "next-" .. name, takeState)
        end)
    end

    -- In a page, a press may be Circle (step 2 of runtime_pad.c): back to the page before.
    class._selectionMade = function(self, action, params)
        -- hasSubMenu: the menu opening the page itself (reopen), before the first press
        if not Menu.inside or Menu.page == "root" or params.hasSubMenu then return chosen(self, action, params) end
        local copy = {}
        for k, v in pairs(params) do copy[k] = v end
        call("state", function(reply)
            safely(function()
                if reply.step ~= "2" then return chosen(self, action, copy) end
                saveOwn(self)
                show(self, PARENT[Menu.page] or "root", Menu.page)
            end)
        end)
    end

    local finalize = class.finalize
    class.finalize = function(self, ...)
        arrows()
        if finalize then return finalize(self, ...) end
    end

    -- Back from a page goes to the first page, and from there to the main menu.
    class._closeSubTierCallback = function(self, ...)
        safely(function() saveOwn(self) end)
        if Menu.page == "root" then
            closeSubTier(self, ...)
            if Menu.inside then safely(function() askRestart(self) end) end
            return
        end
        Menu.back = Menu.page
        safely(function() show(self, PARENT[Menu.page] or "root", Menu.back) end)
    end
    class._menuUpCallback = function(self, action, params)
        if Menu.back and not params.isSubMenu then
            Menu.back = nil
            return self:_menuDownCallback(action, { isSubMenu = true })
        end
        arrows()
        return menuUp(self, action, params)
    end
end

-- The times of each fighter go to the runtime's log only for the test (UFC4_UI_TRACE=1).
local function trace(what)
    if Menu.state.trace == "1" then safely(function() call("trace-" .. what) end) end
end

local function hookFighterLoad(class)
    local queue, request, complete = class.queueFighterLoad, class.requestLoadFighter, class.loadComplete
    class.queueFighterLoad = function(self, id, ...) trace("queue-" .. tostring(id)) return queue(self, id, ...) end
    class.requestLoadFighter = function(self, id, ...) trace("request-" .. tostring(id)) return request(self, id, ...) end
    class.loadComplete = function(self, ...)
        if self.mLoadInProgress then trace("complete-" .. tostring(self.mFighterInfo.ID)) end
        return complete(self, ...)
    end
end

-- The home page's card "no challenge available" (challenges come from EA's servers) shows the trophies and
-- the career last played, in turns. Selecting it opens the trophies.
local CARD_SECONDS = 8

local function cardRow(id, title, value, limit)
    return { id = id, title = title, lowerValue = value, upperValue = limit, complete = limit > 0 and value >= limit,
        completeTxt = Menu.text.done, claimable = false, claimTxt = "", rewards = {}, time = "" }
end

local function trophyCard()
    local t, state = Menu.text, Menu.state
    local count = function(name) return tonumber(state[name] or "") or 0 end
    return t.trophies .. "  " .. count("bronze") + count("silver") + count("gold") .. "/" ..
        count("bronzes") + count("silvers") + count("golds"),
        { cardRow(1, t.bronze, count("bronze"), count("bronzes")), cardRow(2, t.silver, count("silver"), count("silvers")),
          cardRow(3, t.gold, count("gold"), count("golds")) }
end

local function careerCard(career, loc)
    local t = Menu.text
    local upper = function(id) return loc.LocalizeString(id, { case = "upper" }) end
    local name = function(kind) return string.upper((career[kind .. "_FIRST_NAME"] or "") .. " " .. (career[kind .. "_LAST_NAME"] or "")) end
    local wins, losses, draws = tonumber(career.WINS) or 0, tonumber(career.LOSSES) or 0, tonumber(career.DRAWS) or 0
    local fights = wins + losses + draws -- a full bar is drawn without its numbers
    local rows = { cardRow(1, t.wins .. (wins == fights and "  " .. wins .. "/" .. fights or "") .. "  " ..
        upper(career.WEIGHT_CLASS or ""), wins, fights) }
    rows[1].complete = false
    if (career.OPPONENT_LAST_NAME or "") ~= "" then
        rows[2] = cardRow(2, t.nextFight .. "  " .. name("OPPONENT"), 0, 0)
    end
    rows[#rows + 1] = cardRow(3, "UFC " .. tostring(career.EVENT_NUMBER) .. "  " .. upper(career.EVENT_TYPE or ""), 0, 0)
    return name("FIGHTER") .. "  " .. wins .. "-" .. losses .. "-" .. draws, rows
end

local function hookHome(class)
    local publish, select, update = class.publishWidgetData, class.handleSelectTile, class.update
    local career, shownCareer, elapsed = nil, false, 0
    local fighter, tries, waited = nil, 0, 0

    -- The career's fighter stands on the home screen in place of the avatar; nothing is saved. The game
    -- may still be loading the avatar: asked again until it says that this one is there.
    local function standIn(self, delta)
        if tries == 0 then return end
        waited = waited + (tonumber(delta) or 0)
        if waited < 1.5 then return end
        waited, tries = 0, tries - 1
        local fighters = self.api("LoadFighter")
        if not self.ufc4monsLoaded then
            self.ufc4monsLoaded = function(id)
                call("loaded-" .. tostring(id))
                if tonumber(id) == fighter then tries = 0 end
            end
            fighters.RegisterBlueFighterCallback(self.ufc4monsLoaded, function() end)
        end
        fighters.LoadBlueFighter(fighter)
        fighters.LoadRedFighter(fighter)
    end
    local finalize = class.finalize
    class.finalize = function(self, ...)
        tries = 0
        if self.ufc4monsLoaded then
            safely(function() self.api("LoadFighter").UnRegisterBlueFighterCallback(self.ufc4monsLoaded) end)
            self.ufc4monsLoaded = nil
        end
        return finalize(self, ...)
    end

    class.publishWidgetData = function(self)
        safely(function()
            local card = self.mWidgetData.data.challengesData
            if not card or not (card.isOffline or card.ufc4mons) then return end
            if not self.ufc4monsAsked then -- every time the page opens
                self.ufc4monsAsked = true
                -- "You must be online" after a training or a fight: its own "don't show again", which the
                -- game forgets when it closes.
                local popup = "ufc:01.00.00:global-progression:post-fight:"
                self.mRequestContext.RequestService(popup .. "dont-show-popup", { noinputs = {} }, function()
                    self.mRequestContext.RequestService(popup .. "is-connected", { noinputs = {} }, function(ok, out)
                        safely(function() call("online-popup-" .. tostring(ok) .. "-" .. tostring(out and out.showPopup)) end)
                    end)
                end)
                call("state", function(reply) takeState(reply) self.mWidgetData.isDirty = true self:publishWidgetData() end)
                self.mRequestContext.RequestService("ufc:01.00.00:career:save-load-manager:get-career-save-metadata",
                    { noInput = {} }, function(ok, out)
                        safely(function()
                            for _, one in ipairs(ok and out.CAREER_SAVE_METADATA or {}) do
                                if one.VALID and (one.IS_LAST_PLAYED or not career) then career = one end
                            end
                            fighter = career and tonumber(string.match(career.FIGHTER_IMAGE or "", "^cap_(%d+)$") or "")
                            tries, waited = fighter and 6 or 0, 0
                            local name = career and (career.FIGHTER_FIRST_NAME or "") .. (career.FIGHTER_LAST_NAME or "") or ""
                            call("tag-" .. string.sub(string.gsub(string.lower(name), "[^a-z0-9]", ""), 1, 20))
                        end)
                    end)
            end
            card.ufc4mons, card.isOffline, card.offlineString = true, false, nil
            card.remainingTime = 0 -- its timer is always drawn: the spaces push it off the screen
            if shownCareer and career then
                card.dailyChallengesText, card.list = careerCard(career, self.loc)
            else
                card.dailyChallengesText, card.list = trophyCard()
            end
            card.resetText = string.rep(" ", 300)
        end)
        return publish(self)
    end
    class.update = function(self, delta, ...)
        safely(function() standIn(self, delta) end)
        elapsed = elapsed + (tonumber(delta) or 0)
        if elapsed >= CARD_SECONDS then
            elapsed = 0
            if career and self.mWidgetData.data.challengesData then
                shownCareer = not shownCareer
                self.mWidgetData.isDirty = true
                self:publishWidgetData()
            end
        end
        if update then return update(self, delta, ...) end
    end
    class.handleSelectTile = function(self, data)
        local card = self.mWidgetData.data.challengesData
        if data and data.arubaID == -1 and card and card.ufc4mons then return call("trophies") end
        return select(self, data)
    end
end

-- "Skip fighters' entrance": the game's own switch of its events ("skip transitions"), put in the setup of every fight.
local function hookFightSetup(class)
    local push = class.PushOverride
    class.PushOverride = function(self, override, ...)
        if Menu.state.entrance == "1" and override and override == self.mCurrentSetup and type(override.GAME_SETUP_DATA) == "table" then
            override.GAME_SETUP_DATA.SKIP_NIS = true
            safely(function() call("fight-without-intro") end)
        end
        return push(self, override, ...)
    end
end

-- "Press any button" tries EA's servers, which this port does not use, and says that they are missing: the
-- popup's OK is given together with it.
local function hookLogin(class)
    local answer = class.LoginHandleResponse
    class.LoginHandleResponse = function(self, connection, success, output)
        if not success and output and output.errorMessage == "TXT_UNABLE_TO_LOGIN" then
            self.nav.Event(nil, "LOGIN_NOT_SUPPORTED", nil)
        else
            answer(self, connection, success, output)
        end
        safely(function() call("login-" .. tostring(success) .. "-" .. tostring(output and output.loginUIStatus)) end)
    end
end

-- The classes are made after this file runs; their first use is setmetatable(object, class).
local hooked = setmetatable({}, { __mode = "k" })
local setmetatableOriginal = setmetatable
G.setmetatable = function(object, class)
    if type(class) == "table" then
        if rawget(class, "_initMenuData") and rawget(class, "_selectionMade") then
            if not hooked[class] then hooked[class] = true; safely(function() hookMainMenu(class) end) end
        elseif rawget(class, "setDisconnectedState") and rawget(class, "getChallengesList") then
            if not hooked[class] then hooked[class] = true; safely(function() hookHome(class) end) end
        elseif rawget(class, "LoginHandleResponse") and rawget(class, "StartLogin") then
            if not hooked[class] then hooked[class] = true; safely(function() hookLogin(class) end) end
        elseif rawget(class, "PushOverride") and rawget(class, "ResetCurrentSetup") then
            if not hooked[class] then hooked[class] = true; safely(function() hookFightSetup(class) end) end
        elseif rawget(class, "queueFighterLoad") and rawget(class, "requestLoadFighter") and rawget(class, "loadComplete") then
            if not hooked[class] then hooked[class] = true; safely(function() hookFighterLoad(class) end) end
            local frames = tonumber(Menu.state.selectdelay or "")
            if frames and frames > 0 and type(object) == "table" and rawget(object, "delay") then object.delay = frames end
        end
    end
    return setmetatableOriginal(object, class)
end

safely(function() call("state", takeState) end)

return Menu
