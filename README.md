# High-Performance Computing: Password Encryption & Cracking

This project contains utilities for encrypting passwords using SHA512 and cracking encrypted passwords using multi-threaded brute force attacks.

## Project Structure

- **EncryptSHA512.c** - Encrypts passwords using SHA512 hashing
- **CrackAZ99.c** - Cracks encrypted passwords using POSIX threads
- **run-encrypt.sh** - Script to compile and run the encryption utility
- **run-crack.sh** - Script to compile and run the password cracking utility
- **run-encrypt-docker.sh** - Docker wrapper for encryption
- **run-crack-docker.sh** - Docker wrapper for password cracking
- **build-docker.sh** - Builds the Docker image
- **Dockerfile** - Docker configuration

## Setup

Make the shell scripts executable:

```bash
chmod +x build-docker.sh run-crack-docker.sh run-encrypt-docker.sh run-crack.sh run-encrypt.sh
```

## Usage

### Encrypt a Password

```bash
./run-encrypt.sh "your_password_here"
```

### Crack an Encrypted Password

```bash
./run-crack.sh "encrypted_hash" <num_threads>
```

Example:

```bash
./run-crack.sh "$6$salt$hash" 4
```

### Using Docker

Build the Docker image:

```bash
./build-docker.sh
```

Run encryption with Docker:

```bash
./run-encrypt-docker.sh "your_password_here"
```

Run cracking with Docker:

```bash
./run-crack-docker.sh "encrypted_hash" <num_threads>
```

## Requirements

- GCC compiler with pthread support
- libcrypt development libraries
- Docker (for containerized execution)

## Notes

- The cracking utility uses multiple threads to speed up the brute force search
- SHA512 hashes are typically slow to crack due to the strong hashing algorithm
- The number of threads should match your CPU cores for optimal performance
