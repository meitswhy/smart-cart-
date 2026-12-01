# SmartCart — Full-stack DSA project

A local full-stack demo that connects the immersive web UI to the real C++ DSA backend.

## One-click run

### Windows
1. Extract the complete ZIP folder.
2. Double-click `RUN_SMARTCART.bat`.
3. On first run, if g++ is missing, the launcher attempts to install MSYS2 and its UCRT64 GNU C++ compiler using Windows Package Manager (`winget`). Approve any Windows installation prompts.
4. The launcher compiles the backend, starts it and opens `http://127.0.0.1:8765`.

### macOS / Linux
Run `./RUN_SMARTCART.sh` in Terminal. If g++ is missing, the script attempts to install it using Homebrew or apt (sudo permission may be requested).

## Requirements / honest notes
- Internet is needed on first setup only if the compiler toolchain must be downloaded. After build, the application itself runs locally.
- A C++17 compiler is required. No third-party C++ libraries, npm packages, database server, or cloud account are required.
- Windows auto-setup requires `winget` and permission to install MSYS2. If winget is unavailable, install MSYS2 from https://www.msys2.org/ and rerun.
- The app binds only to `127.0.0.1` on port 8765. If that port is busy, close the other process and run again.
- Keep the launcher terminal open while using the app; Ctrl+C stops the backend.
- Product and order data are in-memory demo data and reset when the server restarts. Checkout is simulated; no payment is taken.

## What is actually connected
- Product listing is served by the C++ `ProductCatalogue` (linked list).
- Numeric product-ID search calls the C++ AVL Tree.
- Price sorting calls C++ Merge Sort.
- Recent views are stored in a C++ stack (LIFO).
- Cart contents and quantities are held by the C++ backend.
- Orders are held in a C++ queue (FIFO).
- The frontend uses HTTP JSON requests to `http://127.0.0.1:8765`; the same C++ server serves the website.

## Project structure
- `frontend/index.html` — responsive SmartCart UI
- `backend/smartcart_server.cpp` — HTTP server + DSA backend
- `RUN_SMARTCART.bat` — Windows one-click launcher
- `RUN_SMARTCART.sh` — macOS/Linux launcher
