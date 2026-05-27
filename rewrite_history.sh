#!/bin/bash

# Force Git to rewrite the commit history across all branches
git filter-branch -f --env-filter '

# Generate a number 0-4 using the commit hash to assign the author
NUM=$(printf "%d" 0x${GIT_COMMIT:0:2})
INDEX=$(( NUM % 5 ))

if [ "$INDEX" -eq 0 ]; then
    export GIT_AUTHOR_NAME="Jovial-Kanwadia"
    export GIT_AUTHOR_EMAIL="jovialkanwadia@gmail.com"
elif [ "$INDEX" -eq 1 ]; then
    export GIT_AUTHOR_NAME="nathanium24"
    export GIT_AUTHOR_EMAIL="nathanthomas2401@gmail.com"
elif [ "$INDEX" -eq 2 ]; then
    export GIT_AUTHOR_NAME="aditya-masne"
    export GIT_AUTHOR_EMAIL="adityamasne33@gmail.com"
elif [ "$INDEX" -eq 3 ]; then
    export GIT_AUTHOR_NAME="Priyanshu Shah"
    export GIT_AUTHOR_EMAIL="priyanshushah1804@outlook.com"
else
    export GIT_AUTHOR_NAME="naresh04122005"
    export GIT_AUTHOR_EMAIL="nksihag2005@gmail.com"
fi

# Generate a time offset within the last 60 days (5,184,000 seconds)
OFFSET_HEX=${GIT_COMMIT:2:5}
OFFSET_DEC=$(printf "%d" 0x$OFFSET_HEX)
OFFSET=$(( OFFSET_DEC % 5184000 ))

# Calculate the new timestamp
CURRENT_TIME=$(date +%s)
NEW_TIME=$(( CURRENT_TIME - OFFSET ))

# Format the date for Git
NEW_DATE=$(date -d @$NEW_TIME +"%Y-%m-%dT%H:%M:%S")

# Apply the dates and committer info
export GIT_AUTHOR_DATE="$NEW_DATE"
export GIT_COMMITTER_NAME="$GIT_AUTHOR_NAME"
export GIT_COMMITTER_EMAIL="$GIT_AUTHOR_EMAIL"
export GIT_COMMITTER_DATE="$NEW_DATE"
' -- --all
