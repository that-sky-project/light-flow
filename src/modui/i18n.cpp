#include <unordered_map>
#include <sf.h>
#include "utils/winapicall.hpp"
#include "utils/fsUtils.hpp"
#include "utils/loaderUtils.hpp"
#include "utils/stringUtils.hpp"
#include "utils/pathUtils.hpp"
#include "utils/logger.hpp"
#include "modui/i18n.hpp"

static std::unordered_map<TgcString, sf_t *> g_locales;
static sf_t *g_activeLocale = nullptr;

void I18N::SetLocale(
  cstring name
) {
  auto it = g_locales.find(name);
  if (it != g_locales.end()) {
    g_activeLocale = it->second;
    return;
  }

  sf_t *strings = sfNew();
  TgcWString path = PathUtils::Join({
    Win64SysCall::GetModuleFolder(HTModLoader::GetCurrentModuleHandle()),
    L"Data\\Strings",
    utf8towcs(name) + L".lang"
  });
  TgcString raw = FsUtils::ReadFileUtf8(path);

  if (raw.empty()) {
    g_activeLocale = nullptr;
    LOGW("Failed to load %s.lang: file not found", name);
    return;
  }

  if (!sfLoadString(strings, raw.c_str())) {
    g_activeLocale = nullptr;
    LOGW("Failed to load %s.lang: %s", name, sfGetError(strings));
    return;
  }

  g_locales[name] = g_activeLocale = strings;
}

cstring I18N::GetString(
  cstring key
) {
  if (!g_activeLocale)
    return key;
  return sfGetString(g_activeLocale, key);
}

TgcString I18N::GetStringAsImGuiId(
  cstring key
) {
  TgcString r = I18N::GetString(key);
  return r + "###" + key;
}
