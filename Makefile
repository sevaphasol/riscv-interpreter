BUILD := build
SF := 3rd_party/berkeley-softfloat-3
SF_PLATFORM := $(SF)/build/Linux-x86_64-GCC
SF_BUILD := $(BUILD)/softfloat
OPCODES := 3rd_party/riscv-opcodes
EXTENSIONS := rv_i rv32_i rv_m rv_zbb rv32_zbb rv_f

CPPFLAGS += -isystem 3rd_party/ELFIO -isystem $(SF)/source/include
CXXFLAGS += -std=c++23 -O2 -Wall -Wextra
SOURCES := $(shell find riscv -name '*.cpp')
OBJECTS := $(patsubst %.cpp,$(BUILD)/%.o,$(SOURCES))

.PHONY: all softfloat
all: $(BUILD)/riscv-interpreter

$(BUILD)/riscv-interpreter: $(OBJECTS) $(SF_BUILD)/softfloat.a
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(BUILD)/%.o: %.cpp Makefile $(OPCODES)/encoding.out.h
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(OPCODES)/encoding.out.h: Makefile
	$(MAKE) -C $(OPCODES) encoding.out.h EXTENSIONS="$(EXTENSIONS)"

$(SF_BUILD)/softfloat.a: softfloat

softfloat:
	@mkdir -p $(SF_BUILD)
	@cp -u $(SF_PLATFORM)/platform.h $(SF_BUILD)/
	$(MAKE) -C $(SF_BUILD) -f $(abspath $(SF_PLATFORM)/Makefile) \
	  SOURCE_DIR=$(abspath $(SF)/source) SPECIALIZE_TYPE=RISCV \
	  SOFTFLOAT_OPTS="-DTHREAD_LOCAL=_Thread_local -DINLINE_LEVEL=5 -DSOFTFLOAT_FAST_DIV64TO32"

-include $(OBJECTS:.o=.d)
