#!/bin/sh
#
# create_patch.sh - Creates an enhancement patch based on the current Git changes
#

if [ "$#" -ne 1 ]; then
    echo "Usage: $0 patch_file"
    echo '    Creates a patch file based on the changes made to the current directory'
    exit 1
fi

if [ ! -d .git ]; then
    echo 'Error: The current directory is not a Git repository.'
    exit 1
fi

printf "Do you wish to create the patch '%s'? [Y/N] " "$1"
read -r response
case "$response" in
    Y|y)
        git add .
        git diff --binary --patch --staged > "$1"
        git reset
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
