#!/usr/bin/env bash
# Xvfb alone does not honor SDL's fullscreen requests. Give only this
# disposable display a window manager, its own home and a private D-Bus.
set -eu
[[ ${COOP_VIRTUAL:-} == 1 && $DISPLAY =~ ^:([0-9]+)$ && -f $XAUTHORITY ]] || exit 2
[[ $XAUTHORITY == */xvfb-run.*/Xauthority.* ]] || exit 2
socket=/tmp/.X11-unix/X${BASH_REMATCH[1]}
bwrap --die-with-parent --unshare-all --clearenv --ro-bind /usr /usr \
    --symlink usr/lib /lib --symlink usr/lib /lib64 --symlink usr/bin /bin \
    --ro-bind-data 3 /etc/passwd --ro-bind-data 4 /etc/machine-id \
    --ro-bind /etc/fonts /etc/fonts --ro-bind /etc/xdg /etc/xdg --dev /dev --proc /proc \
    --tmpfs /tmp --ro-bind "$socket" "$socket" --ro-bind "$XAUTHORITY" /tmp/auth \
    --setenv DISPLAY "$DISPLAY" --setenv XAUTHORITY /tmp/auth --setenv HOME /tmp \
    --setenv NO_AT_BRIDGE 1 --setenv GIO_USE_VFS local \
    --setenv PATH /usr/bin --setenv GDK_BACKEND x11 --chdir /tmp \
    -- dbus-run-session -- xfwm4 --compositor=off --sm-client-disable 3<<<"player:x:$UID:$(id -g):player:/tmp:/bin/sh" 4<<<"0123456789abcdef0123456789abcdef" >&2 &
for _ in {1..50}; do
    if xprop -root _NET_SUPPORTING_WM_CHECK | grep -q 'window id'; then
        exec tools/desktop/launch
    fi
    sleep .1
done
echo "No private window manager" >&2
exit 1
