#!/usr/bin/env bash
set -euo pipefail
# Apply Projet Dev rebrand on top of an upstream Kasumi checkout.
SRC="${1:-.}"
cd "$SRC"
grep -rl 'Kasumi' --exclude-dir=vendor --exclude-dir=.git . | while read f; do
  sed -i 's/Kasumi/Projet Dev/g' "$f"
done
grep -rl 'kasumi' --exclude-dir=vendor --exclude-dir=.git . | while read f; do
  sed -i 's/kasumi/projetdev/g' "$f"
done
sed -i 's#APP_ROOT_DIR "/projetdev"#APP_ROOT_DIR "/kasumi"#' include/app_paths.h
echo "Rebrand applied."
