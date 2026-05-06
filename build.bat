@echo off
REM ============================================================
REM  Build Script - OpenGL 2D & 3D Demo
REM  Tugas Grafika Komputer
REM ============================================================

echo.
echo  =============================================
echo    OpenGL 2D ^& 3D Demo - Build Script
echo  =============================================
echo.

REM --- Bersihkan build lama ---
echo [1/2] Membersihkan file lama...
if exist main.exe (
    del /F main.exe
    echo       main.exe lama dihapus.
) else (
    echo       Tidak ada file lama.
)
echo.

REM --- Compile ---
echo [2/2] Mengompilasi main.cpp ...
echo.

"C:\msys64\mingw64\bin\g++.exe" -std=c++17 -o main.exe main.cpp src/glad.c ^
    -I./include ^
    -I"C:\msys64\mingw64\include" ^
    -L"C:\msys64\mingw64\lib" ^
    -lglfw3 -lopengl32 -lgdi32

echo.

if exist main.exe (
    echo  [OK] Kompilasi berhasil! -^> main.exe siap.
    echo.
    echo  Kontrol program:
    echo    [1]   - Tampilkan 2D saja
    echo    [2]   - Tampilkan 3D saja
    echo    [3]   - Tampilkan keduanya ^(default^)
    echo    [ESC] - Keluar
    echo.
    echo  Menjalankan main.exe ...
    echo  =============================================
    echo.
    main.exe
) else (
    echo  [ERROR] Kompilasi GAGAL. Cek pesan error di atas.
    echo.
    pause
    exit /b 1
)

echo.
echo  Program selesai.
pause
