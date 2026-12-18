#!/usr/bin/env bash
# Check the resolved config. Kconfig can silently drop an unmet choice.
set -euo pipefail
config=${1:?Pass the path to the generated kernel .config}
[[ -s $config ]] || { echo "Missing kernel config: $config" >&2; exit 1; }
failed=0
for option in SCHED_ALT=y SCHED_BMQ=y TCP_CONG_BBR3=y DEFAULT_BBR3=y 'DEFAULT_TCP_CONG="bbr3"'; do
    if ! grep -Fqx "CONFIG_$option" "$config"; then
        echo "Expected CONFIG_$option" >&2
        failed=1
    fi
done
exit "$failed"
