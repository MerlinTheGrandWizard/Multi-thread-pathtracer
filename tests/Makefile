CXX       := g++
CXXFLAGS  := -std=c++20 -O3 -march=native -Wall -Wextra -pthread -I../src
LDFLAGS   := -pthread

BUILD_DIR := ../build

CORE_SRCS := $(shell find ../src -name '*.cpp' ! -name 'main.cpp')
CORE_OBJS := $(patsubst ../src/%.cpp,$(BUILD_DIR)/%.o,$(CORE_SRCS))

TESTS     := test_basic
BENCH     := test_benchmark

.PHONY: all check bench clean $(TESTS) $(BENCH)

all:
	@echo "This Makefile has 'check', 'bench', and 'clean' targets."

check:
	for t in $(TESTS); do $(MAKE) $$t || exit 1; done
	@echo "All tests passed."

bench: $(BENCH)

$(TESTS): %: %.cpp $(CORE_OBJS)
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $< $(CORE_OBJS) -o $(BUILD_DIR)/$@ $(LDFLAGS)
	@echo "=== Running $@ ==="
	./$(BUILD_DIR)/$@

$(BENCH): %: %.cpp $(CORE_OBJS)
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $< $(CORE_OBJS) -o $(BUILD_DIR)/$@ $(LDFLAGS)
	@echo "=== Running Benchmark Suite ==="
	./$(BUILD_DIR)/$@

clean:
	rm -f $(addprefix $(BUILD_DIR)/,$(TESTS) $(BENCH))