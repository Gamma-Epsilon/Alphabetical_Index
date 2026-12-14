CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic -O2
TARGET   = build/run.exe
SOURCES  = main.cpp sources/CorrectnessTests.cpp sources/Index/TextPreparation.cpp sources/Index/BuildIndex.cpp
HEADERS  = $(wildcard headers/*.hpp headers/*/*.hpp sources/*/*.tpp sources/*/*.cpp)

.PHONY: all run test asan compile_Qt_for_new_terminal run-gui
all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS) | build
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $(TARGET)

run: $(TARGET)
ifeq ($(OS),Windows_NT)
	"$(subst /,\,$(TARGET))"
else
	./$(TARGET)
endif

# Requires a compiler installation with the AddressSanitizer runtime
asan: | build
	$(CXX) -std=c++17 -Wall -Wextra -Wpedantic -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer $(SOURCES) -o build/correctness_tests_asan.exe
	./build/correctness_tests_asan.exe

build:
ifeq ($(OS),Windows_NT)
	if not exist build mkdir build
else
	mkdir -p build
endif


# Requires a Qt installation with msys64
QT_DIR        = C:\Qt\6.12.1\mingw_64
QT_MINGW_BIN  = C:\Qt\Tools\mingw1510_64\bin
QT_CMAKE      = C:\Qt\Tools\CMake_64\bin\cmake.exe
GUI_BUILD_DIR = build\gui-vscode
QT_ENV        = set "PATH=$(QT_DIR)\bin;$(QT_MINGW_BIN);%PATH%" && set "QT_PLUGIN_PATH=$(QT_DIR)\plugins"

compile_Qt_for_new_terminal run-gui: SHELL := cmd.exe
compile_Qt_for_new_terminal run-gui: .SHELLFLAGS := /C

compile_Qt_for_new_terminal:  # Для настройки каталога сборки
	@$(QT_ENV) && "$(QT_CMAKE)" -S . -B "$(GUI_BUILD_DIR)" -G "MinGW Makefiles" "-DCMAKE_PREFIX_PATH=$(QT_DIR)" "-DCMAKE_CXX_COMPILER=$(QT_MINGW_BIN)\g++.exe" "-DCMAKE_MAKE_PROGRAM=$(QT_MINGW_BIN)\mingw32-make.exe" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

run-gui: compile_Qt_for_new_terminal  # Компиляция и запуск GUI 
	@$(QT_ENV) && "$(QT_CMAKE)" --build "$(GUI_BUILD_DIR)" && "$(GUI_BUILD_DIR)\alphabetical_index_gui.exe"
