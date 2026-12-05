#ifndef __UTILS_STRINGUTILS_HPP__
#define __UTILS_STRINGUTILS_HPP__

#include <string.h>
#include "utils/types.hpp"

namespace StringUtils {

inline cstring StrDup(cstring s) {
  size_t l = strlen(s) + 1;
  char *result = new char[l];
  strncpy(result, s, l);
  return result;
}

}

// Cast from UTF-8 to UTF16-LE.
std::wstring utf8towcs(
  const std::string &s);

// Cast from UTF16-LE to UTF-8.
std::string wcstoutf8(
  const std::wstring &s);

// Cast from ANSI to UTF16-LE.
std::wstring ansitowcs(
  const std::string &s);

// Cast from UTF16-LE to ANSI.
std::string wcstoansi(
  const std::wstring &s);

#endif
