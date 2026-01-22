#!/bin/bash

echo "Setting up development container..."

apt-get update

apt-get install -y build-essential gcc ruby-full cmake ninja-build libasmjit-dev git gdb

echo "Container setup completed successfully!"
