#!/bin/bash
set -euo pipefail

state_dir="${XDG_STATE_HOME:-$HOME/.local/state}/voxtype"
last_transcription="$state_dir/last-transcription.txt"

case "${1:-}" in
    save)
        umask 077
        mkdir -p -- "$state_dir"
        temporary=$(mktemp "$state_dir/.last-transcription.XXXXXX")
        trap '[[ ! -f "$temporary" ]] || unlink -- "$temporary"' EXIT
        # Pass text through unchanged, then atomically replace the previous copy.
        tee -- "$temporary"
        if [[ -s "$temporary" ]]; then
            mv -f -- "$temporary" "$last_transcription"
        fi
        ;;
    recall)
        [[ -s "$last_transcription" ]] || exit 0
        exec wtype -s 100 - < "$last_transcription"
        ;;
    *)
        echo "Usage: ${0##*/} {save|recall}" >&2
        exit 2
        ;;
esac
