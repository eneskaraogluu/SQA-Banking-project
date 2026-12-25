#!/bin/sh
set -eu
if [ "$(uname -s)" = Darwin ]; then
  exec "${TEAM_CC:-cc}" -D_DARWIN_C_SOURCE -include xlocale.h "$@"
fi
exec "${TEAM_CC:-cc}" "$@"
