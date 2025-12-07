#!/bin/bash
if [ $# -lt 1 ]; then
    echo "Usage: $0 <password>"
    exit 1
fi

docker run --rm -v "$PWD":/app password-cracker bash -c "gcc -o encrypt EncryptSHA512.c -lcrypt && ./encrypt '$1'"