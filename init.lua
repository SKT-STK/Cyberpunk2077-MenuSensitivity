local scale = 100

local function apply(value)
    scale = math.max(1, math.min(200, value))
    Game.MenuSens_SetScale(scale)
end

local function save()
    local file = io.open("settings.json", "w")
    if file then
        file:write(json.encode({ scale = scale }))
        file:close()
    end
end

local function load()
    local file = io.open("settings.json", "r")
    if not file then return end
    local ok, data = pcall(json.decode, file:read("*a"))
    file:close()
    if ok and type(data) == "table" and type(data.scale) == "number" then
        scale = data.scale
    end
end

registerForEvent("onInit", function()
    load()
    apply(scale)

    local nativeSettings = GetMod("nativeSettings")
    if not nativeSettings then
        print("[MenuSensitivity] Native Settings UI is not installed")
        return
    end

    nativeSettings.addTab("/menuSensitivity", "Menu Sensitivity")
    nativeSettings.addRangeInt("/menuSensitivity", "Menu cursor speed %",
        "Mouse speed while the cursor is visible. 100 is unchanged.",
        1, 200, 1, scale, 100,
        function(value)
            apply(value)
            save()
        end)
end)
