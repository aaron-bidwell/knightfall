#include "Knightfall/Scripting/ScriptRuntime.h"

#include "lua.h"
#include <lualib.h>
#include <spdlog/spdlog.h>
#include "Luau/Compiler.h"

namespace kf {
    struct ScriptRuntime::Impl {
        lua_State* state = nullptr;

        ~Impl() {
            if (state) {
                lua_close(state);
            }
        }
    };

    ScriptRuntime::ScriptRuntime() : m_impl(std::make_unique<Impl>())
    {
        m_impl->state = luaL_newstate();

        if (!m_impl->state) {
            spdlog::error("failed to create the Luau VM");
            return;
        }

        luaL_openlibs(m_impl->state);
        luaL_sandbox(m_impl->state);
    }

    ScriptRuntime::~ScriptRuntime() = default;

    bool ScriptRuntime::IsValid() const
    {
        return m_impl->state != nullptr;
    }

    bool ScriptRuntime::Execute(const std::string &source, const std::string &name)
    {
        if (!IsValid()) {
            spdlog::error("Cannot execute a script: Luau VM is unavailable");
            return false;
        }

        const std::string bytecode = Luau::compile(source);

        lua_State* root = m_impl->state;
        lua_State* script = lua_newthread(root);
        luaL_sandboxthread(script);

        int result = luau_load(
            script, name.c_str(), bytecode.data(), bytecode.size(), 0
        );

        if (result == 0) {
            result = lua_pcall(script, 0, 0, 0);
        }

        if (result != 0) {
            const char* message = lua_tostring(script, -1);
            spdlog::error(
                "Luau error in {}: {}", name, message ? message : "Non-string error"
            );
        }

        lua_pop(root, 1);
        return result == 0;
    }
}