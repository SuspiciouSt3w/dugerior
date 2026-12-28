#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
set -eu
umask 077
exec python3 "$(dirname -- "$0")/tools/flash.py" "$@"
