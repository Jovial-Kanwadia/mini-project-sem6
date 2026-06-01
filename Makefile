# GameEngine - Build System
# Requires: g++, OpenGL, libpng, X11 (Linux) or GLUT (macOS)

CXX = g++
CXXFLAGS = -std=c++17 -O2 -march=native -w -include cassert
TARGET = my_game
SRC = main.cpp

# Platform detection
UNAME_S := $(shell uname -s)

ifeq ($(UNAME_S),Linux)
    LDFLAGS = -lX11 -lGL -lpthread -lpng -lstdc++fs
endif

ifeq ($(UNAME_S),Darwin)
    # Use pkg-config to find libpng headers/libs from Homebrew
    PNG_CFLAGS := $(shell pkg-config --cflags libpng 2>/dev/null)
    PNG_LIBS := $(shell pkg-config --libs libpng 2>/dev/null)
    CXXFLAGS += -Wno-deprecated-declarations $(PNG_CFLAGS)
    LDFLAGS = -framework OpenGL -framework GLUT -framework Cocoa $(PNG_LIBS) -lpthread -lobjc
endif

.PHONY: all clean run debug

all: $(TARGET)

$(TARGET): $(SRC) GameEngine.h
	$(CXX) $(CXXFLAGS) -o $@ $(SRC) $(LDFLAGS)

debug: CXXFLAGS = -std=c++17 -g -O0 -w -DENGINE_SLOW=1 -DENGINE_INTERNAL=1 $(PNG_CFLAGS)
debug: $(TARGET)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) *.o
