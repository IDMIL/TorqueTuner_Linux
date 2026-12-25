#!/bin/bash

# Sync script for project with submodules using feature branches
# Usage: ./sync_project.sh [branch-name] [submodule-branch (default: main)]

# Configure these variables if needed
DEFAULT_BRANCH="main"
REMOTE="origin"

if [ "$1" = "ch" ]; then
    
    echo "checking out branch: $2"
    git checkout "$2" || exit 1
    exit 1
fi

if [ "$1" = "pll" ]; then
    git pull --recurse-submodules
    exit 1
fi

if [ "$1" = "sub" ]; then
    cd lib/Haptic_Gestures_Library

    git commit -am "Add example test"
    git submodule update --remote --merge
    git push --recurse-submodules=on-demand

    cd ../..
    exit 1
fi

if [ "$1" = "psh" ]; then

    if [ "$2" = "nb" ]; then
        # Set branch name (default: sync/YYYY-MM-DD-HH-MM-SS)
        BRANCH_NAME="${3:-sync/$(date +%Y-%m-%d-%H-%M-%S)}"

        # Create and checkout new branch
        echo "Creating and checking out branch: $BRANCH_NAME"
        git checkout -b "$BRANCH_NAME" || exit 1
    fi

    if [ "$2" = "ch" ]; then
        # Set branch name (default: sync/YYYY-MM-DD-HH-MM-SS)
        BRANCH_NAME="${3:-sync/$(date +%Y-%m-%d-%H-%M-%S)}"

        # checkout new branch
        echo "checking out branch: $BRANCH_NAME"
        git checkout "$BRANCH_NAME" || exit 1
    fi

    # Add all submodule changes to parent project
    git add *

    # Create commit
    echo "Creating sync commit"
    git commit -m "Project sync: $(date +%Y-%m-%d)"

    # Push to remote
    echo "Pushing branch to remote repository"
    if ["$#" -eq "3"]; then
        git push --set-upstream "$REMOTE" "$BRANCH_NAME"
    else
        git push
    fi
    exit 1
fi