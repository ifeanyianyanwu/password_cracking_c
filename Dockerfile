FROM gcc:latest

# Install the crypt library
RUN apt-get update && apt-get install -y libcrypt-dev

# Set working directory
WORKDIR /app
