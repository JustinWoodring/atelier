/* The field journal's Lua state. Only explicitly selected pure libraries are linked. */
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
#include <stdlib.h>
#include <string.h>

#define INPUT_BYTES 8192
#define OUTPUT_BYTES 8192
#define LUA_BYTES (8 * 1024 * 1024)

static lua_State *state;
static size_t allocated, input_size, output_size;
static int clipped;
static char input[INPUT_BYTES], output[OUTPUT_BYTES];

static void *quota_alloc(void *ud, void *ptr, size_t old_size, size_t new_size) {
    (void)ud;
    if (!ptr) old_size = 0;
    if (!new_size) {
        free(ptr);
        allocated -= old_size;
        return NULL;
    }
    if (new_size > LUA_BYTES - (allocated - old_size)) return NULL;
    void *next = realloc(ptr, new_size);
    if (next) allocated = allocated - old_size + new_size;
    return next;
}

static void emit(const char *text, size_t size) {
    static const char notice[] = "\n[output truncated]\n";
    const size_t limit = sizeof(output) - (sizeof(notice) - 1);
    if (clipped) return;
    if (size <= limit - output_size) {
        memcpy(output + output_size, text, size);
        output_size += size;
        return;
    }
    memcpy(output + output_size, text, limit - output_size);
    memcpy(output + limit, notice, sizeof(notice) - 1);
    output_size = sizeof(output);
    clipped = 1;
}

static void write_values(lua_State *L, int count) {
    for (int i = 1; i <= count && !clipped; ++i) {
        if (i > 1) emit("\t", 1);
        size_t size;
        const char *text = luaL_tolstring(L, i, &size);
        emit(text, size);
        lua_pop(L, 1);
    }
    emit("\n", 1);
}

static int journal_print(lua_State *L) {
    write_values(L, lua_gettop(L));
    return 0;
}

int rune_init(void) {
    state = lua_newstate(quota_alloc, NULL);
    if (!state) return 0;
    const luaL_Reg libraries[] = {
        { LUA_GNAME, luaopen_base }, { LUA_TABLIBNAME, luaopen_table },
        { LUA_STRLIBNAME, luaopen_string }, { LUA_MATHLIBNAME, luaopen_math },
        { LUA_UTF8LIBNAME, luaopen_utf8 }, { LUA_COLIBNAME, luaopen_coroutine },
        { NULL, NULL }
    };
    for (const luaL_Reg *lib = libraries; lib->name; ++lib) {
        luaL_requiref(state, lib->name, lib->func, 1);
        lua_pop(state, 1);
    }
    const char *disabled[] = { "dofile", "load", "loadfile", "collectgarbage", NULL };
    for (const char **name = disabled; *name; ++name) {
        lua_pushnil(state);
        lua_setglobal(state, *name);
    }
    lua_getglobal(state, LUA_STRLIBNAME);
    lua_pushnil(state);
    lua_setfield(state, -2, "dump");
    lua_pop(state, 1);
    lua_pushcfunction(state, journal_print);
    lua_setglobal(state, "print");
    return 1;
}

static int evaluate(lua_State *L) {
    static char expression[7 + INPUT_BYTES] = "return ";
    memcpy(expression + 7, input, input_size);
    if (luaL_loadbufferx(L, expression, 7 + input_size, "=field journal", "t") != LUA_OK) {
        lua_pop(L, 1);
        if (luaL_loadbufferx(L, input, input_size, "=field journal", "t") != LUA_OK) return lua_error(L);
    }
    lua_call(L, 0, LUA_MULTRET);
    const int count = lua_gettop(L);
    if (count) write_values(L, count);
    return 0;
}

char *rune_input(void) { return input; }
const char *rune_output(void) { return output; }
size_t rune_output_size(void) { return output_size; }

int rune_run(size_t size) {
    if (!state || size > sizeof(input)) return 0;
    input_size = size;
    output_size = 0;
    clipped = 0;
    lua_pushcfunction(state, evaluate);
    const int status = lua_pcall(state, 0, 0, 0);
    if (status != LUA_OK) {
        size_t len;
        if (lua_type(state, -1) == LUA_TSTRING) {
            const char *msg = lua_tolstring(state, -1, &len);
            emit(msg, len);
        } else {
            static const char msg[] = "Lua raised a non-string error.";
            emit(msg, sizeof(msg) - 1);
        }
        lua_pop(state, 1);
    }
    return status == LUA_OK;
}
