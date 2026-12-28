#!/bin/bash
# SPDX-License-Identifier: Apache-2.0
# Deploy the Dugerior relay. First run npx --yes wrangler@4 login.
# Generate the ID locally in ../bridge/aktarma.kimlik and keep it private.
cd "$(dirname "$0")" || exit 1
set -e -o pipefail
umask 077
K=../bridge/aktarma.kimlik
[ -s "$K" ] || python3 -c 'import secrets; print(secrets.token_hex(20), end="")' > "$K"
W="npx --yes wrangler@4"
$W deploy
$W secret put KIMLIKLER < "$K"
echo "Done. To remove, run $W delete"
