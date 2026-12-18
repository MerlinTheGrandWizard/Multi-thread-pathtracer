CXX         := g++
SDL_CFLAGS  := $(shell pkg-config --cflags sdl3)
SDL_LDFLAGS := $(shell pkg-config --libs sdl3)

CXXFLAGS    := -std=c++20 -O3 -march=native -Wall -Wextra -pthread -Isrc $(SDL_CFLAGS)
LDFLAGS     := -pthread $(SDL_LDFLAGS)

BUILD_DIR   := build
TARGET      := $(BUILD_DIR)/pathtracer

SRCS        := $(shell find src -name '*.cpp')
OBJS        := $(patsubst src/%.cpp,$(BUILD_DIR)/%.o,$(SRCS))

SUBDIRS     := tests

.PHONY: all check bench clean distclean

all:: $(TARGET)

$(TARGET): $(OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(OBJS) -o $@ $(LDFLAGS)

$(BUILD_DIR)/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

check:: all
	$(MAKE) -C tests check

bench:: all
	$(MAKE) -C tests bench

clean::
	rm -rf $(BUILD_DIR)
	for d in $(SUBDIRS); do $(MAKE) -C $$d $@; done

distclean:: clean
	find . -name '*~' -exec rm -f '{}' \;
	rm -f *.ppm