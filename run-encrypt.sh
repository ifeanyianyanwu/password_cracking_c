# Script to compile and run password encryption
# Usage: ./run-encrypt.sh <password>

PASSWORD="$1"

# Check if password is provided
if [ -z "$PASSWORD" ]; then
    echo "Error: Password not provided"
    exit 1
fi

# Compile the C 'EncryptSHA512.c' with crypt support
gcc -o encrypt EncryptSHA512.c -lcrypt

# Run the program with the password
./encrypt "$PASSWORD"