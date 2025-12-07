# Script to compile and run password cracking
# Usage: ./run-crack.sh <encrypted_password> <num_threads>

ENCRYPTED_PASSWORD="$1"
NUM_THREADS="$2"

# Check if encrypted password is provided
if [ -z "$ENCRYPTED_PASSWORD" ]; then
    echo "Error: Encrypted password not provided"
    exit 1
fi

# Validate num_threads is a positive integer
if ! [[ "$NUM_THREADS" =~ ^[1-9][0-9]*$ ]]; then
    echo "Error: Number of threads must be a positive integer"
    exit 1
fi

# Compile the C 'CrackAZ99.c' with POSIX threads support
gcc -o crack CrackAZ99.c -lcrypt -pthread 

# Run the program with different thread counts
./crack "$ENCRYPTED_PASSWORD" "$NUM_THREADS"
