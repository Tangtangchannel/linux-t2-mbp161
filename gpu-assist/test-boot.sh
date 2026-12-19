#!/usr/bin/bash
set -eu
# Reject a hybrid baseline or a second blacklist instead of silently stripping it.
[[ -f install-assist.sh ]] || { echo 'No boot option generator'; exit 1; }
opt='root=UUID=example rw apple_gmux.force_dis=1 module_blacklist=i915'
actual=$(bash install-assist.sh --options "$opt")
[[ $actual == 'root=UUID=example rw apple_gmux.force_dis=1 i915.disable_display=1' ]]
for bad in 'module_blacklist=i915' "$opt module_blacklist=amdgpu" "$opt apple_gmux.force_igd=1" "$opt i915.disable_display=0" "$opt nomodeset"; do
    if bash install-assist.sh --options "$bad" 2>/dev/null; then exit 1; fi
done
echo 'Boot policy OK'
