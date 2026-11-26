#!/system/bin/sh
# Termux auto-launcher for External Root Patcher (/data/adb/fnp/fnp)
export PATH="/system/bin:/system/xbin:/sbin"
export HOME="/data/data/com.termux/files/home"
export TERM="xterm-256color"
cd "$HOME" 2>/dev/null

while true; do
    su -c /data/adb/fnp/fnp
    rc=$?
    if [ "$rc" -eq 0 ]; then
        exit 0
    elif [ "$rc" -eq 42 ]; then
        printf '\033[H\033[2J'
        echo "Shell Termux sẵn sàng. Gõ 'su -c /data/adb/fnp/fnp' để mở lại menu."
        exec /system/bin/sh -l
    else
        echo ""
        echo "[1] Thử lại   [2] Mở game com.dxx.firenow   [SH] Shell   [0] Đóng Termux"
        printf "Chọn: "
        IFS= read -r ans || exit 0
        case "$ans" in
            1|"")
                continue
                ;;
            2)
                su -c "am start -n com.dxx.firenow/com.unity3d.player.UnityPlayerActivityOverride" >/dev/null 2>&1
                echo "Đang mở game... chờ 6 giây rồi tự kết nối..."
                sleep 6
                ;;
            s|S)
                printf '\033[H\033[2J'
                echo "Shell Termux sẵn sàng. Gõ 'su -c /data/adb/fnp/fnp' để mở lại menu."
                exec /system/bin/sh -l
                ;;
            0|9|q|Q)
                exit 0
                ;;
        esac
    fi
done
