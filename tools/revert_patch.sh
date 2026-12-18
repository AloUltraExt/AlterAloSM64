#!/bin/sh
#
# revert_patch.sh - Reverts an enhancement patch (including binary files)
#

if [ "$#" -ne 1 ]; then
    echo "Usage: $0 patch_file"
    echo '    Reverts the changes made by an enhancement patch'
    exit 1
fi

if [ ! -f "$1" ]; then
    echo "Error: patch file '$1' not found."
    exit 1
fi

printf "Do you wish to revert the patch '%s'? [Y/N] " "$1"
read -r response
case "$response" in
    Y|y)
        if git apply -R -p1 < "$1"; then
            exit 0
        fi
        echo "git apply reverse failed; falling back to patch -p1 -R..."
        patch -p1 -R < "$1"
        ;;
    N|n)
        echo 'Quit'
        exit 1
        ;;
    *)
        echo "Invalid response '$response'."
        exit 1
        ;;
esac
