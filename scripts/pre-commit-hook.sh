#!/bin/bash
# Check if clang-format is installed
if ! command -v clang-format &> /dev/null; then
    echo "Error: clang-format not found. Install it to commit code."
    exit 1
fi

# Run clang-format on changed files
git diff --cached --name-only --diff-filter=ACMR | grep -E '\.(c|cpp|h|hpp|vert|frag)$' | xargs clang-format -i
git add $(git diff --cached --name-only --diff-filter=ACMR | grep -E '\.(c|cpp|h|hpp)$')