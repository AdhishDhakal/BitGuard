CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -pedantic -Wshadow -Iinclude
LDFLAGS  :=

ifeq ($(OS),Windows_NT)
    EXE_EXT := .exe
    LDFLAGS += -static
else
    EXE_EXT :=
endif

BUILD_DIR := build
BIN_DIR   := bin

LIB_SRCS := $(wildcard src/common/*.cpp src/compression/*.cpp src/ecc/*.cpp)
LIB_OBJS := $(patsubst src/%.cpp,$(BUILD_DIR)/%.o,$(LIB_SRCS))

APP_SRCS := $(wildcard src/*.cpp) $(LIB_SRCS)
APP_OBJS := $(patsubst src/%.cpp,$(BUILD_DIR)/%.o,$(APP_SRCS))
TARGET   := $(BIN_DIR)/bitguard$(EXE_EXT)

TEST_SRCS := $(wildcard tests/test_*.cpp)
TEST_BINS := $(patsubst tests/%.cpp,$(BIN_DIR)/%$(EXE_EXT),$(TEST_SRCS))

.PHONY: all test asan clean

all: $(TARGET)

$(TARGET): $(APP_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

$(BUILD_DIR)/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BIN_DIR)/test_%$(EXE_EXT): tests/test_%.cpp $(LIB_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

test-%: $(BIN_DIR)/test_%$(EXE_EXT)
	./$<

test: $(TEST_BINS)
	@for t in $(TEST_BINS); do echo "Running $$t..."; ./$$t || exit 1; done

asan:
	$(MAKE) clean
	$(MAKE) test CXXFLAGS="$(CXXFLAGS) -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer"

clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR)