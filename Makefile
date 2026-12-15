BUILD := build
OPCODES := 3rd_party/riscv-opcodes
EXTENSIONS := rv_i rv32_i rv_m rv_zbb rv32_zbb rv_f

CPPFLAGS += -isystem 3rd_party/ELFIO
CXXFLAGS += -std=c++20 -O2 -Wall -Wextra
SOURCES := $(shell find riscv -name '*.cpp')
OBJECTS := $(patsubst %.cpp,$(BUILD)/%.o,$(SOURCES))

.PHONY: all
all: $(BUILD)/riscv-interpreter

$(BUILD)/riscv-interpreter: $(OBJECTS)
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(BUILD)/%.o: %.cpp $(OPCODES)/encoding.out.h
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(OPCODES)/encoding.out.h: Makefile
	$(MAKE) -C $(OPCODES) encoding.out.h EXTENSIONS="$(EXTENSIONS)"

-include $(OBJECTS:.o=.d)
