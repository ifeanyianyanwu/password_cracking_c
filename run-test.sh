#!/bin/bash

# Script to test password encryption and cracking with different thread counts
# Encrypts 4 sample passwords then attempts to crack them

echo "=========================================="
echo "Password Encryption & Cracking Test Suite"
echo "=========================================="
echo ""

# Sample passwords to encrypt (format: LLNN where L=letter, N=number)
PASSWORDS=("AA00" "BB11" "CC22" "DD33")

# Compile encryption and cracking programs
echo "Compiling programs..."
gcc -o encrypt EncryptSHA512.c -lcrypt
gcc -o crack CrackAZ99.c -lcrypt -pthread

if [ $? -ne 0 ]; then
    echo "✗ Compilation failed"
    exit 1
fi

echo "✓ Compilation successful"
echo ""

# Step 1: Encrypt all passwords and store in temporary file
echo "=========================================="
echo "Step 1: Encrypting Passwords"
echo "=========================================="

# Create temporary file to store password-hash pairs
HASHES_FILE=$(mktemp)

for password in "${PASSWORDS[@]}"; do
    hash=$(./encrypt "$password")
    echo "$password:$hash" >> "$HASHES_FILE"
    echo "Password: $password → Hash: $hash"
done

echo ""

# Step 2: Crack encrypted passwords with different thread counts
echo "=========================================="
echo "Step 2: Cracking Encrypted Passwords"
echo "=========================================="
echo ""

THREAD_COUNTS=(1 2 4 8)

while IFS=':' read -r password hash; do
    echo "=========================================="
    echo "Cracking password: $password"
    echo "Hash: $hash"
    echo "=========================================="
    
    for threads in "${THREAD_COUNTS[@]}"; do
        echo "Testing with $threads thread(s)..."
        
        start_time=$(date +%s%N)
        ./crack "$hash" "$threads"
        exit_code=$?
        end_time=$(date +%s%N)
        
        elapsed_ms=$(( (end_time - start_time) / 1000000 ))
        
        if [ $exit_code -eq 0 ]; then
            echo "  ✓ Cracked with $threads thread(s) - Time: ${elapsed_ms}ms"
        else
            echo "  ✗ Failed to crack with $threads thread(s)"
        fi
    done
    
    echo ""
done < "$HASHES_FILE"

# Cleanup
rm -f "$HASHES_FILE"

echo "=========================================="
echo "All tests completed"
echo "=========================================="