#!/bin/sh

set -eu

for format in "$@"; do
    case "$format" in
        au)
            /bin/rm -rf -- "/Library/Audio/Plug-Ins/Components/allpassphase.component"
            /usr/sbin/pkgutil --forget com.enummusic.allpassphase.au >/dev/null 2>&1 || true
            ;;
        vst3)
            /bin/rm -rf -- "/Library/Audio/Plug-Ins/VST3/allpassphase.vst3"
            /usr/sbin/pkgutil --forget com.enummusic.allpassphase.vst3 >/dev/null 2>&1 || true
            ;;
        clap)
            /bin/rm -rf -- "/Library/Audio/Plug-Ins/CLAP/allpassphase.clap"
            /usr/sbin/pkgutil --forget com.enummusic.allpassphase.clap >/dev/null 2>&1 || true
            ;;
        *)
            echo "Unsupported plug-in format: $format" >&2
            exit 2
            ;;
    esac
done

/usr/bin/killall -q AudioComponentRegistrar 2>/dev/null || true
exit 0
