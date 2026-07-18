FROM mcr.microsoft.com/devcontainers/base:ubuntu-22.04

# Install C++ build essentials
RUN apt-get update && apt-get install -y \
    build-essential \
    g++ \
    cmake \
    git \
    curl \
    wget \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /workspace
