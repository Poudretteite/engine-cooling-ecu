# Build tools for run.cmd. Build it once, from the repository root:
#   docker build -t embedded-tools docker
FROM debian:trixie-slim

RUN apt-get update \
 && apt-get install -y --no-install-recommends cmake cppcheck gcc libc6-dev make \
 && rm -rf /var/lib/apt/lists/*

WORKDIR /w
