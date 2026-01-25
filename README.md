Zuma Deluxe HD unter Linux kompilieren

Schritt 1: System-Bibliotheken installieren
Code

# Für Debian/Ubuntu:
sudo apt install cmake libsdl2-dev libsdl2-image-dev libexpat1-dev git unzip wget

# Für Slackware 15:
slackpkg install cmake SDL2 SDL2_image expat git

Schritt 2: Repository klonen
Code

cd ~
git clone https://github.com/GalaxyShad/Zuma-Deluxe-HD.git
cd Zuma-Deluxe-HD
git checkout release-v0.1.0

Schritt 3: BASS Audio-Bibliotheken herunterladen
Code

mkdir -p lib

# BASS herunterladen
wget http://www.un4seen.com/files/bass24-linux.zip -O lib/bass-linux.zip
unzip lib/bass-linux.zip -d lib/bass

# BASS FX herunterladen
wget http://www.un4seen.com/files/z/0/bass_fx24-linux.zip -O lib/bass-fx-linux.zip
unzip lib/bass-fx-linux.zip -d lib/bass-fx

Schritt 4: Code-Korrekturen
Code

# Korrigiere SDL_Image.h zu SDL_image.h (Groß-/Kleinschreibung)
find src/ -type f \( -name "*.c" -o -name "*.h" \) -exec sed -i 's/SDL_Image\.h/SDL_image.h/g' {} +

# Füge die fehlende min() Makro-Definition hinzu
sed -i '1i #ifndef min\n#define min(a,b) ((a) < (b) ? (a) : (b))\n#endif\n' src/menu/MenuMgr.c

# Ersetze Windows-Pfade (\) durch Unix-Pfade (/)
find src/ -type f -name "*.c" -exec sed -i 's|\\\\|/|g' {} +

Schritt 5: CMakeLists.txt erstellen
Code

cat > CMakeLists.txt << 'EOF'
cmake_minimum_required(VERSION 3.15)
project(ZumaHD LANGUAGES C VERSION 0.1.0)

# Fix für multiple definitions
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fcommon")

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Use system libraries
find_package(SDL2 REQUIRED)
find_package(SDL2_image REQUIRED)
find_package(EXPAT REQUIRED)

# Source files
file(GLOB_RECURSE SOURCES "src/*.c")

# Executable
add_executable(${PROJECT_NAME} ${SOURCES})

# Include directories
target_include_directories(${PROJECT_NAME} PRIVATE 
    ${SDL2_INCLUDE_DIRS}
    ${EXPAT_INCLUDE_DIRS}
    ${PROJECT_SOURCE_DIR}/lib/bass/c
    ${PROJECT_SOURCE_DIR}/lib/bass-fx/C
    ${PROJECT_SOURCE_DIR}/include
)

# Link libraries
target_link_libraries(${PROJECT_NAME} 
    ${SDL2_LIBRARIES}
    SDL2_image
    ${EXPAT_LIBRARIES}
    ${PROJECT_SOURCE_DIR}/lib/bass/libs/x86_64/libbass.so
    ${PROJECT_SOURCE_DIR}/lib/bass-fx/libs/x86_64/libbass_fx.so
    m
)
EOF

Alles anzeigen
Schritt 6: Kompilieren
Code

mkdir build
cd build
cmake ..
make

Schritt 7: Content-Links erstellen
Code

cd bin

# Erstelle symbolische Links für alle Content-Ordner
for dir in ../../content/*/; do
    dirname=$(basename "$dir")
    ln -s "$dir" "$dirname"
done

Schritt 8: Spiel starten (muss im Ordner "/bin" gestartet werden)
Code

./ZumaHD


