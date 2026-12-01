#!/usr/bin/env bash
set -e
cd "$(dirname "$0")"
echo "=========================================="
echo "       SMARTCART - FULL STACK LAUNCHER"
echo "=========================================="
if ! command -v g++ >/dev/null 2>&1; then
  echo "[SETUP] C++ compiler not found. Attempting to install it..."
  if command -v apt-get >/dev/null 2>&1; then
    sudo apt-get update && sudo apt-get install -y g++
  elif command -v brew >/dev/null 2>&1; then
    brew install gcc
  else
    echo "Please install a C++17 compiler (g++) and rerun this script."
    exit 1
  fi
fi
echo "[1/2] Building C++ DSA backend..."
g++ -std=c++17 -O2 backend/smartcart_server.cpp -pthread -o SmartCartServer
echo "[2/2] Starting SmartCart..."
if command -v open >/dev/null 2>&1; then open http://127.0.0.1:8765 >/dev/null 2>&1 || true
elif command -v xdg-open >/dev/null 2>&1; then xdg-open http://127.0.0.1:8765 >/dev/null 2>&1 || true
fi
echo "SmartCart is running at http://127.0.0.1:8765"
echo "Keep this terminal open. Press Ctrl+C to stop."
exec ./SmartCartServer
