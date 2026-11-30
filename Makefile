# N-Queens solvers.
#
#   make             build the nqueens program
#   make test        build and run the unit and CLI tests
#   make sanitize    run the tests under AddressSanitizer + UBSan
#   make clean       remove build output
#
# Override the compiler or flags as usual, e.g. `make CXX=clang++`.
# A CMake build is also available; see CMakeLists.txt and the README.

CXXFLAGS ?= -O3 -g
# `override` keeps the required flags even when CXXFLAGS is set on the command line.
override CXXFLAGS += -std=c++17 -Wall -Wextra -Wpedantic
override CPPFLAGS += -Isrc -MMD -MP

# Kept under build/make* so it never collides with CMake's build/<preset> trees.
BUILD ?= build/make

ifeq "$(OS)" "Windows_NT"
	EXE = .exe
endif

PROG = nqueens$(EXE)
TEST_BIN = $(BUILD)/nqueens_tests$(EXE)

LIB_SRCS = src/board.cpp src/backtrack.cpp src/genetic.cpp src/min_conflicts.cpp src/construct.cpp src/cli.cpp
LIB_OBJS = $(LIB_SRCS:%.cpp=$(BUILD)/%.o)

.PHONY: all test sanitize clean

all: $(PROG)

$(PROG): $(BUILD)/apps/nqueens.o $(LIB_OBJS)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $^ -o $@

$(TEST_BIN): $(BUILD)/tests/tests.o $(LIB_OBJS)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $^ -o $@

$(BUILD)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

test: $(TEST_BIN) $(PROG)
	./$(TEST_BIN)
	./tests/cli_test.sh .

# Separate build directory so sanitized objects never mix with release ones.
SAN_FLAGS = -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all
sanitize:
	$(MAKE) BUILD=build/make-sanitize CXXFLAGS="$(SAN_FLAGS)" LDFLAGS="$(SAN_FLAGS)" \
		build/make-sanitize/nqueens_tests$(EXE)
	./build/make-sanitize/nqueens_tests$(EXE)

clean:
	rm -rf build/make build/make-sanitize $(PROG)

-include $(LIB_OBJS:.o=.d) $(BUILD)/apps/*.d $(BUILD)/tests/*.d
