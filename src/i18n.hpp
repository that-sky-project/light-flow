#ifndef __I18N_HPP__
#define __I18N_HPP__

#include "utils/types.hpp"

namespace I18N {

void SetLocale(cstring name);

cstring GetString(cstring key);

// Returns "<localized>" "###" "<key>"
TgcString GetStringAsImGuiId(cstring key);

}

#define T(_Key) (I18N::GetString(_Key))
#define T_ID(_Key) (I18N::GetStringAsImGuiId(_Key).c_str())

#endif
