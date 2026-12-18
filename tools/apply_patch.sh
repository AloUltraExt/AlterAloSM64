#!/bin/sh
#
# apply_patch.sh - Applies an enhancement patch
#

if [ "$#" -ne 1 ]; then
    echo "Usage: $0 patch_file"
    echo '    Applies a patch file to the current directory'
    exit 1
fi

if [ ! -d .git ]; then
    echo 'Error: The current directory is not a Git repository.'
    exit 1
fi

if [ ! -f "$1" ]; then
    echo "Error: patch file '$1' not found."
    exit 1
fi

printf "Do you wish to apply the patch '%s'? [Y/N] " "$1"
read -r response
case "$response" in
    Y|y)
        git apply -p1 --reject < "$1"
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
