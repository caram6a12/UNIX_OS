#!/bin/sh

DIR="/data"
LOCK="$DIR/.sync.lock"

ID=$$

SEQ=1
cleanup() {
    [ -n "${CREATED:-}" ] && rm -f "$DIR/$CREATED" 2>/dev/null]
}
trap cleanup EXIT HUP INT QUIT TERM
mkdir -p "$DIR"

while true; do
    CREATED=""

    while ! mkdir "$LOCK.dir" 2>/dev/null; do
        sleep 1
    done

    i=1
    while [ $i -le 999 ]; do
        NAME=$(printf "%03d" $i)
        TARGET="$DIR/$NAME"

        if [ ! -e "$TARGET" ]; then
            echo "$ID $SEQ" > "$TARGET"
            CREATED="$NAME"
            break
        fi
        i=$((i + 1))
    done

    rmdir "$LOCK.dir"

    if [ -z "$CREATED" ]; then
        sleep 1
        continue
    fi

    sleep 1

    rm -f "$DIR/$CREATED"

    SEQ=$((SEQ + 1))
done
