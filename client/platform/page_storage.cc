#include "client/platform/page_storage.h"

#include <string>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>

// clang-format off
EM_JS(void, RestoreFromStorage, (const char* path), {
  const name = UTF8ToString(path);
  try {
    const text = localStorage.getItem("nanommo:" + name);
    if (text !== null) {
      FS.mkdirTree(PATH.dirname(name));
      FS.writeFile(name, text);
    }
  } catch (error) {
    console.warn("nanommo client: no settings from the browser", error);
  }
});
EM_JS(void, KeepInStorage, (const char* path), {
  const name = UTF8ToString(path);
  try {
    localStorage.setItem("nanommo:" + name,
                         FS.readFile(name, {encoding: "utf8"}));
  } catch (error) {
    console.warn("nanommo client: the browser keeps no settings", error);
  }
});
EM_JS(int, WatchForCrashes, (), {
  const key = "nanommo:running";
  let lost = false;
  const mark = (leaving) => {
    try {
      if (!lost && (document.hidden || leaving === true)) {
        localStorage.removeItem(key);
      } else {
        localStorage.setItem(key, "1");
      }
    } catch (error) {}
  };
  let crashed = false;
  try {
    crashed = localStorage.getItem(key) !== null;
  } catch (error) {}
  mark();
  document.addEventListener("visibilitychange", mark);
  addEventListener("pageshow", mark);
  addEventListener("pagehide", () => mark(true));
  Module["canvas"].addEventListener("webglcontextlost", () => {
    lost = true;
    mark();
    // A browser may draw a broken picture on white in place of it.
    Module["canvas"].style.visibility = "hidden";
    const tell = Module["nanommoStop"] || Module["setStatus"];
    if (tell) {
      tell("The browser ran out of graphics memory. Reload the page to play " +
           "on, with lower graphics.");
    }
  });
  return crashed ? 1 : 0;
});
// clang-format on
EM_JS_DEPS(nanommo_storage, "$FS,$PATH,$UTF8ToString");
#endif

namespace nanommo {

void RestoreFile([[maybe_unused]] const std::string& path) {
#ifdef __EMSCRIPTEN__
  RestoreFromStorage(path.c_str());
#endif
}

void KeepFile([[maybe_unused]] const std::string& path) {
#ifdef __EMSCRIPTEN__
  KeepInStorage(path.c_str());
#endif
}

bool CrashedLastTime() {
#ifdef __EMSCRIPTEN__
  return WatchForCrashes() != 0;
#else
  return false;
#endif
}

}  // namespace nanommo
