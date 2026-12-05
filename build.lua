--[[
simple build.lua
]]


-- config
local SRC_DIR = "./src"
local OUT_LOC = "./out/cobbel"



-- functions

-- build function (edit to add stuff)
local function build()
    local files = {}
    local args = {}

    local function add_files(names)
        for _, x in ipairs(names) do
            table.insert(files, SRC_DIR .. "/" .. x)
        end
    end

    local function add_args(argstbl)
        for _, x in ipairs(argstbl) do
            table.insert(args, x)
        end
    end

    -- main files
    add_files({ "main.c", "utils.c" })

    -- vm files
    add_files({ "vm/vm.c" })

    -- make sure std=c99
    add_args({ "-std=c99" })


    local cmd = string.format("cc %s -o %s %s", table.concat(files, " ") or "", OUT_LOC,
        table.concat(args, " ") or "")
    local suc, _, errmsg = os.execute(cmd)

    if not suc then error(errmsg) end
end

-- test function
local function test()
    error("test not yet implemented")
end

local function main()
    if arg[2] and string.lower(arg[2]) == "tests" then
        build()
        test()
    else
        build()
    end
end

local succ, err = pcall(main)
if not succ then
    print(string.format("failed to run build.lua: %s", err))
end
