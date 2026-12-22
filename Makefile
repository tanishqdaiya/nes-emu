CXX := g++
CXXFLAGS := -std=c++20 -Wall -Wextra -Wpedantic
CPPFLAGS := -Isrc

CXXFLAGS += -ggdb -fsanitize=address,undefined
LDFLAGS += -fsanitize=address,undefined

TARGET := nesemu
SRC := $(wildcard src/*.cc)
OBJ := $(patsubst src/%.cc,build/%.o,$(SRC))
DEP := $(OBJ:.o=.d)

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CXX) $(LDFLAGS) $^ -o $@ $(LDLIBS)

build/%.o: src/%.cc | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

build:
	mkdir -p $@

-include $(DEP)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf build $(TARGET)
