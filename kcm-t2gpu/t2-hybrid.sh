# Sourced by startplasma. Opt-in for this user and Intel-panel boots only.
t2_hybrid_desktop() {
    test -f "${XDG_CONFIG_HOME:-$HOME/.config}/t2-gpu/intel-desktop" || return 0
    test -z "${KWIN_DRM_DEVICES-}${KWIN_RENDER_NODES-}" || return 0
    test "$(cat /sys/class/dmi/id/product_name)" = MacBookPro16,1 || return 0
    case " $(cat /proc/cmdline) " in
        *" apple_gmux.force_dis="*|*" i915.disable_display="*) return 0 ;;
        *" apple_gmux.force_igd=1 "*) ;;
        *) return 0 ;;
    esac
    local card render
    for card in /sys/bus/pci/devices/0000:00:02.0/drm/card[0-9]*; do
        test -e "/dev/dri/${card##*/}" || continue
        grep -qsx connected "$card"/card*-eDP-*/status || continue
        for render in /sys/bus/pci/devices/0000:00:02.0/drm/renderD[0-9]*; do
            test -e "/dev/dri/${render##*/}" || continue
            export KWIN_DRM_DEVICES="/dev/dri/${card##*/}"
            export KWIN_RENDER_NODES="/dev/dri/${render##*/}"
            return 0
        done
    done
    return 0
}
t2_hybrid_desktop
unset -f t2_hybrid_desktop
