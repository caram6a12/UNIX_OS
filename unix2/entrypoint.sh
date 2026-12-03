#!/bin/sh

DIR="/data"
LOCK="$DIR/.sync.lock"

mkdir -p "$DIR"

ID="${HOSTNAME:-$$}"
SEQ=1

exec 9>"$LOCK"

while true; do
    CREATED=""

    flock 9

    i=1
    while [ "$i" -le 999 ]; do
        NAME=$(printf "%03d" "$i")
        TARGET="$DIR/$NAME"

        if [ ! -e "$TARGET" ]; then
            echo "$ID $SEQ" > "$TARGET"
            CREATED="$NAME"
            break
        fi
        i=$((i + 1))
    done

    flock -u 9

    if [ -z "$CREATED" ]; then
        sleep 1
        continue
    fi

    sleep 1
    rm -f "$DIR/$CREATED"
    SEQ=$((SEQ + 1))
    sleep 1
done
