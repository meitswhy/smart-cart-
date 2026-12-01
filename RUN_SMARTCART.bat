@echo off
setlocal enabledelayedexpansion
cd /d "%~dp0"
title SmartCart - Full Stack Launcher

echo.
echo  ==================================================
echo        SMARTCART - ONE-CLICK FULL STACK LAUNCHER
echo  ==================================================
echo.

:: Check if SmartCart is already running on port 8765
powershell -NoProfile -Command "try { $r = Invoke-WebRequest -UseBasicParsing -Uri 'http://127.0.0.1:8765/api/health' -TimeoutSec 1; if ($r.StatusCode -eq 200) { exit 0 } else { exit 1 } } catch { exit 1 }" >nul 2>nul
if %errorlevel% equ 0 (
  echo [INFO] SmartCart is already running at http://127.0.0.1:8765
  echo [INFO] Opening SmartCart in your browser...
  start "" "http://127.0.0.1:8765"
  timeout /t 3 >nul
  exit /b 0
)

:: Locate g++ in PATH or common installation directories
set "CXX_BIN="
where g++ >nul 2>nul
if %errorlevel% equ 0 (
  for /f "delims=" %%I in ('where g++') do (
    if not defined CXX_BIN set "CXX_BIN=%%~dpI"
  )
)

set "TOOLCHAIN_BASE=%LOCALAPPDATA%\SmartCart\toolchain"
if not defined CXX_BIN (
  for %%D in (
    "%~dp0.toolchain\w64devkit\bin"
    "%TOOLCHAIN_BASE%\w64devkit\bin"
    "C:\msys64\ucrt64\bin"
    "C:\msys64\mingw64\bin"
    "C:\mingw64\bin"
    "C:\TDM-GCC-64\bin"
    "%USERPROFILE%\scoop\apps\gcc\current\bin"
    "%USERPROFILE%\scoop\apps\mingw\current\bin"
  ) do (
    if not defined CXX_BIN (
      if exist "%%~D\g++.exe" (
        set "CXX_BIN=%%~D"
      )
    )
  )
)

:: Auto-download portable w64devkit (GCC C++17) if no compiler was found
if not defined CXX_BIN (
  echo [SETUP] No C++17 compiler found on this PC.
  echo [SETUP] Downloading portable GNU C++ toolchain ^(w64devkit, ~69 MB^)...
  echo [SETUP] No admin rights or installer wizard required.
  echo.

  if not exist "%TOOLCHAIN_BASE%" mkdir "%TOOLCHAIN_BASE%"
  set "ARCHIVE=%TOOLCHAIN_BASE%\w64devkit.7z.exe"

  powershell -NoProfile -ExecutionPolicy Bypass -Command ^
    "$ErrorActionPreference = 'Stop';" ^
    "[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12;" ^
    "$url = 'https://github.com/skeeto/w64devkit/releases/download/v2.11.0/w64devkit-x64-2.11.0.7z.exe';" ^
    "try { $rel = Invoke-RestMethod -Uri 'https://api.github.com/repos/skeeto/w64devkit/releases/latest' -TimeoutSec 10; $asset = $rel.assets | Where-Object { $_.name -like 'w64devkit-x64-*.7z.exe' } | Select-Object -First 1; if ($asset) { $url = $asset.browser_download_url } } catch {};" ^
    "Write-Host ('Downloading from: ' + $url);" ^
    "if (Get-Command curl.exe -ErrorAction SilentlyContinue) { & curl.exe -fL --progress-bar $url -o '%ARCHIVE%'; if ($LASTEXITCODE -ne 0) { throw 'curl download failed' } } else { Invoke-WebRequest -Uri $url -OutFile '%ARCHIVE%' }"

  if exist "%ARCHIVE%" (
    echo.
    echo [SETUP] Extracting C++ compiler toolchain...
    "%ARCHIVE%" -y -o"%TOOLCHAIN_BASE%" >nul
    del /q "%ARCHIVE%" >nul 2>nul
    if exist "%TOOLCHAIN_BASE%\w64devkit\bin\g++.exe" (
      set "CXX_BIN=%TOOLCHAIN_BASE%\w64devkit\bin"
    )
  )
)

:: Fallback to winget MSYS2 if portable download failed
if not defined CXX_BIN (
  where winget >nul 2>nul
  if %errorlevel% equ 0 (
    echo [SETUP] Portable download unavailable. Trying winget MSYS2...
    winget install --id MSYS2.MSYS2 --exact --silent --accept-package-agreements --accept-source-agreements
    if exist "C:\msys64\usr\bin\bash.exe" (
      "C:\msys64\usr\bin\bash.exe" -lc "pacman -Sy --noconfirm && pacman -S --needed --noconfirm mingw-w64-ucrt-x86_64-gcc"
      if exist "C:\msys64\ucrt64\bin\g++.exe" set "CXX_BIN=C:\msys64\ucrt64\bin"
    )
  )
)

if not defined CXX_BIN (
  echo.
  echo [ERROR] Could not install or locate a C++17 compiler ^(g++^).
  echo         Please check your internet connection or install MSYS2 from https://www.msys2.org/
  echo.
  pause
  exit /b 1
)

set "PATH=%CXX_BIN%;%PATH%"
echo [OK] Using C++ compiler at: %CXX_BIN%
echo.

echo [1/2] Building the C++ DSA backend...
g++ -std=c++17 -O2 -pthread backend\smartcart_server.cpp -o SmartCartServer.exe -lws2_32
if %errorlevel% neq 0 (
  echo.
  echo [ERROR] Build failed. Check the compiler output above.
  pause
  exit /b 1
)

echo [2/2] Starting SmartCart server...
:: Wait for /api/health in background, then open browser so it never hits connection refused
start "" /b powershell -NoProfile -ExecutionPolicy Bypass -Command ^
  "for ($i=0; $i -lt 40; $i++) { try { $r = Invoke-WebRequest -UseBasicParsing -Uri 'http://127.0.0.1:8765/api/health' -TimeoutSec 1; if ($r.StatusCode -eq 200) { Start-Process 'http://127.0.0.1:8765'; break } } catch {}; Start-Sleep -Milliseconds 250 }"

echo.
echo  SmartCart is running at: http://127.0.0.1:8765
echo  Keep this window open while using SmartCart.
echo  Press Ctrl+C to stop the server.
echo.
SmartCartServer.exe
if %errorlevel% neq 0 (
  echo.
  echo [INFO] SmartCart server exited with code %errorlevel%.
  pause
)
