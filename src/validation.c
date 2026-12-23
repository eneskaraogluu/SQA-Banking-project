#include "bank.h"
#include <ctype.h>
#include <wchar.h>
#include <wctype.h>
bool name_ok(const char *s) {
  mbstate_t state = {0};
  int n = 0;
  bool visible = false;
  while (*s) {
    wchar_t c;
    size_t k = mbrtowc(&c, s, MB_CUR_MAX, &state);
    if (k > 4 || ++n > 20 || wcschr(L",\"\r\n\v\f\x85\x2028\x2029", c))
      return false;
    if (!iswspace(c))
      visible = true;
    s += k;
  }
  return visible;
}
bool id_ok(const char *s) {
  return strlen(s) == 5 && strspn(s, "0123456789") == 5 && !EQ(s, "00000");
}
int parse(const char *s) {
  if (!isdigit((unsigned char)*s))
    return -1;
  int v = 0;
  while (isdigit((unsigned char)*s)) {
    // Saturate beyond every feasible balance, but still validate the suffix.
    if (v <= 100000)
      v = v * 10 + (*s - '0');
    s++;
  }
  v *= 100;
  if (*s == '.') {
    s++;
    if (!isdigit((unsigned char)*s))
      return -1;
    v += 10 * (*s++ - '0');
    if (isdigit((unsigned char)*s))
      v += *s++ - '0';
  }
  return *s ? -1 : v;
}
