#!/bin/bash
if [ $# -lt 2 ]; then
    echo "Usage: $0 <encrypted_password> <num_threads>"
    exit 1
fi

ENCRYPTED_PASSWORD="$1"
NUM_THREADS="$2"


docker run --rm -v "$PWD":/app password-cracker bash -c "gcc -o crack CrackAZ99.c -lcrypt -pthread && ./crack '$ENCRYPTED_PASSWORD' $NUM_THREADS"

