CC       := arm-none-eabi-gcc
OBJCOPY  := arm-none-eabi-objcopy
SIZE     := arm-none-eabi-size

MCU      := -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard

# Point these at wherever you cloned the CMSIS repos (see earlier setup)
CMSIS_CORE   := $(HOME)/cmsis_core
CMSIS_DEVICE := $(HOME)/cmsis_device_g4

SRC_DIR       := $(abspath src)
HDR_DIR       := $(SRC_DIR)/headers
STARTUP_DIR   := $(abspath ../startup)
LINKER_SCRIPT := $(abspath ../linker/STM32G474RE_FLASH.ld)
BIN_DIR       := bin
OBJ_DIR       := $(BIN_DIR)/obj

LIB_DIR       := $(abspath ../lib)
# Compiled libraries are shared by every project in lib/bin/. A build that
# passes EXTRA_CFLAGS keeps its own copy in <project>/bin/obj/lib instead, so
# special flags never end up in the shared objects.
LIB_OBJ_DIR   := $(if $(strip $(EXTRA_CFLAGS)),$(OBJ_DIR)/lib,$(LIB_DIR)/bin)

CFLAGS   := $(MCU) -Wall -Wextra -g3 -gdwarf-4 -Og -std=gnu2x -DSTM32G474xx \
            -ffunction-sections -fdata-sections \
            -fno-math-errno \
			-DPRINTF_INCLUDE_CONFIG_H=1 \
            -Wdouble-promotion \
			-Wconversion -Warith-conversion \
            -I$(HDR_DIR) \
            -I$(LIB_DIR) \
            -I$(CMSIS_CORE)/CMSIS/Core/Include \
            -I$(CMSIS_DEVICE)/Include
CFLAGS += $(EXTRA_CFLAGS)

LDLIBS   := -lm
LDLIBS   += $(EXTRA_LDLIBS)

DEPFLAGS := -MMD -MP

OBJDUMP  := arm-none-eabi-objdump

# Colored disassembly needs binutils >= 2.40 (Arm GNU Toolchain 12.3+).
# Older objdumps lack the flags, so probe for them and fall back to plain output.
OBJDUMP_COLOR := $(shell $(OBJDUMP) --help 2>/dev/null | grep -q disassembler-color \
                   && echo --disassembler-color=extended --visualize-jumps=extended-color)

PROGRAMS := $(basename $(notdir $(wildcard $(SRC_DIR)/*.c)))

# Top-level project dispatch: lets you run `make <project>` /
# `make flash-<project>` from Embedded_Projects/ itself, without typing
# -C <project> -f ../Makefile every time. Only populated when invoked
# from the top level (PROJECTS is empty once you're -C'd into a
# project, so this never collides with the per-program rules below).
PROJECTS := $(sort $(foreach f,$(wildcard */src/*.c),$(firstword $(subst /, ,$(f)))))
MAKEFILE_PATH := $(abspath $(firstword $(MAKEFILE_LIST)))

# `make sim <project>` / `make debugsim <project>`: the extra word is the
# project name. It's pulled out here (before PROJECT_template runs) so that
# project is skipped by the foreach below -- otherwise its build rule would
# clash with the no-op rule that stops make from building it as a goal.
ifneq ($(filter sim debugsim,$(firstword $(MAKECMDGOALS))),)
SIM_PROJECT := $(word 2,$(MAKECMDGOALS))
endif

# `make test <name>`: same trick, <name> is the test (tests/test_<name>.c).
ifeq (test,$(firstword $(MAKECMDGOALS)))
TEST_NAME := $(word 2,$(MAKECMDGOALS))
endif

define PROJECT_template
.PHONY: $(1) flash-$(1) disarm-$(1) clean-$(1)
$(1):
	$$(MAKE) -C $(1) -f $$(MAKEFILE_PATH) $(1)

flash-$(1):
	$$(MAKE) -C $(1) -f $$(MAKEFILE_PATH) flash-$(1)

disarm-$(1):
	$$(MAKE) -C $(1) -f $$(MAKEFILE_PATH) disarm-$(1)

clean-$(1):
	$$(MAKE) -C $(1) -f $$(MAKEFILE_PATH) clean
endef

$(foreach proj,$(filter-out $(SIM_PROJECT) $(TEST_NAME),$(PROJECTS)),$(eval $(call PROJECT_template,$(proj))))

ifneq ($(SIM_PROJECT),)
$(eval .PHONY: $(SIM_PROJECT))
$(eval $(SIM_PROJECT):;@:)
endif

ifneq ($(TEST_NAME),)
$(eval .PHONY: $(TEST_NAME))
$(eval $(TEST_NAME):;@:)
endif

# `make test`: build and run every tests/test_*.c on this computer with pytest.
# `make test <name>`: only run tests/test_<name>.c. Top-level only.
.PHONY: test
ifneq ($(PROJECTS),)
test:
	@python3 -m pytest --version >/dev/null 2>&1 || { echo "pytest not found -- run: sudo apt install python3-pytest"; exit 1; }
ifneq ($(TEST_NAME),)
	@test -f tests/test_$(TEST_NAME).c || { echo "no test named '$(TEST_NAME)' (tests/test_$(TEST_NAME).c does not exist)"; exit 1; }
endif
	@python3 -m pytest "tests/test_runner.py$(if $(TEST_NAME),::test_c[$(TEST_NAME)])"
endif

# `make sim <project>`: build the project, write <project>/debug.gdb, then
# ask whether to start QEMU (netduinoplus2, halted, GDB server on :3333).
# QEMU runs in the foreground of this terminal, so run `make debugsim
# <project>` from a second terminal. Exit QEMU with Ctrl-A X.
#
# `make debugsim <project>`: attach gdb-multiarch using that debug.gdb, and
# kill QEMU when gdb exits.
#
# Both are top-level only (they need the project list), and both use paths
# relative to Embedded_Projects/, matching the sample debug.gdb.
SIM_ELF := $(SIM_PROJECT)/bin/$(SIM_PROJECT).elf
SIM_GDB := $(SIM_PROJECT)/debug.gdb
QEMU_CMD = qemu-system-arm -M netduinoplus2 -nographic -S -gdb tcp::3333 -kernel $(SIM_ELF)

.PHONY: sim debugsim
ifneq ($(PROJECTS),)
sim:
ifeq ($(SIM_PROJECT),)
	$(error Usage: make sim <project>)
endif
ifeq ($(filter $(SIM_PROJECT),$(PROJECTS)),)
	$(error Unknown project '$(SIM_PROJECT)' -- run `make list` to see projects)
endif
	@$(MAKE) -C $(SIM_PROJECT) -f $(MAKEFILE_PATH) $(SIM_PROJECT)
	@printf 'file %s\ntarget remote :3333\ntbreak main\ncontinue\nlayout src\n' '$(SIM_ELF)' > $(SIM_GDB)
	@echo "created $(SIM_GDB)"
	@printf 'Run "%s"? [y/N] ' '$(QEMU_CMD)'; \
	read ans; \
	case "$$ans" in \
	  [yY]*) $(QEMU_CMD) ;; \
	  *) echo "not started -- run it yourself, then: make debugsim $(SIM_PROJECT)" ;; \
	esac

debugsim:
ifeq ($(SIM_PROJECT),)
	$(error Usage: make debugsim <project>)
endif
	@test -f $(SIM_GDB) || { echo "$(SIM_GDB) not found -- run: make sim $(SIM_PROJECT)"; exit 1; }
	gdb-multiarch -x $(SIM_GDB) ; pkill qemu-system-arm || true
endif

# Support `make clean <project> [<project> ...]` from the top level:
# extra words after "clean" are project names whose bin/ should be
# wiped, not build targets. This overrides any build rule those names
# would otherwise have (from PROJECT_template above) with a no-op, so
# `make clean blinking_led` cleans instead of building it.
ifeq (clean,$(firstword $(MAKECMDGOALS)))
CLEAN_TARGETS := $(wordlist 2,$(words $(MAKECMDGOALS)),$(MAKECMDGOALS))
ifneq ($(CLEAN_TARGETS),)
$(eval $(CLEAN_TARGETS):;@:)
endif
endif

# `make project <name>`: scaffold a new project directory with a
# starter source file and open it. Extra word after "project" is
# the name, not a build target (same trick as `clean` above).
ifeq (project,$(firstword $(MAKECMDGOALS)))
PROJECT_NAME := $(word 2,$(MAKECMDGOALS))
ifneq ($(PROJECT_NAME),)
$(eval $(PROJECT_NAME):;@:)
endif
endif

.PHONY: project
project:
ifeq ($(PROJECT_NAME),)
	$(error Usage: make project <name>)
endif
	@test ! -e $(PROJECT_NAME)/src/$(PROJECT_NAME).c || { echo "$(PROJECT_NAME) already exists"; exit 1; }
	mkdir -p $(PROJECT_NAME)
	mkdir -p $(PROJECT_NAME)/src
	printf '/*\n    Author: Henry Centeno\n    Description:\n*/\n\n#include "common_includes/common_includes.h"\n\nint main(void){\n	return 0;\n}' > $(PROJECT_NAME)/src/$(PROJECT_NAME).c
	code $(PROJECT_NAME)/src/$(PROJECT_NAME).c

# Disable make's built-in implicit rules/variables -- same reasoning as
# on the host side: avoids silent fallback to the wrong compiler/flags.
# --no-print-directory silences the "Entering/Leaving directory" chatter
# that GNU Make prints whenever a recursive $(MAKE) -C call happens (used
# throughout this file for top-level dispatch into project dirs).
MAKEFLAGS += -r -R --no-print-directory

# `make lib <name>`: compile a single lib/*/<name>.c file without linking --
# a fast syntax/compile check for one driver file. <name> can be given as
# "lpuart_driver", "lpuart_driver.c", or "uart_driver/lpuart_driver.c".
# `make newlib <name>` scaffolds a brand new lib/<name>/ directory, and
# `make newlib <dir>/<name>` adds <name>.c/.h to lib/<dir>/ (new or existing).
# `make listlib` enumerates every buildable library (see further down).
# Works from the top level (Embedded_Projects/) or from inside a project
# dir. Extra word after "lib"/"newlib" is the file name, not a build
# target (same MAKECMDGOALS trick as `clean`/`project` above).
ifeq (lib,$(firstword $(MAKECMDGOALS)))
LIB_ARG := $(word 2,$(MAKECMDGOALS))
ifneq ($(LIB_ARG),)
$(eval $(LIB_ARG):;@:)
endif
endif

ifeq (newlib,$(firstword $(MAKECMDGOALS)))
NEWLIB_ARG := $(word 2,$(MAKECMDGOALS))
ifneq ($(NEWLIB_ARG),)
$(eval $(NEWLIB_ARG):;@:)
endif
endif

.PHONY: lib newlib
ifneq ($(PROJECTS),)
# top level: no project dir means LIB_DIR/OBJ_DIR wouldn't resolve here --
# forward into any one project dir, since lib/ is a shared sibling of all
# of them and the relative path (../lib) is identical from any project.
lib:
ifeq ($(LIB_ARG),)
	$(error Usage: make lib <name>  e.g. make lib lpuart_driver or make lib sensors/mpu6050_driver)
endif
	@$(MAKE) -C $(firstword $(PROJECTS)) -f $(MAKEFILE_PATH) lib $(LIB_ARG)

newlib:
ifeq ($(NEWLIB_ARG),)
	$(error Usage: make newlib <name> or make newlib <dir>/<name>  e.g. make newlib sensors/mpu6050_driver)
endif
	@$(MAKE) -C $(firstword $(PROJECTS)) -f $(MAKEFILE_PATH) newlib $(NEWLIB_ARG)
else
# nested (inside a project dir): resolve the file and compile it via the
# existing $(LIB_OBJ_DIR)/%.o pattern rule -- no duplicated compile logic.
# Accepts "name" (searched in every lib/*/) or "dir/name" (exact path).
LIB_REL := $(basename $(LIB_ARG))
ifeq ($(findstring /,$(LIB_REL)),)
LIB_REL := $(patsubst $(LIB_DIR)/%.c,%,$(firstword $(wildcard $(LIB_DIR)/*/$(LIB_REL).c)))
else
LIB_REL := $(if $(wildcard $(LIB_DIR)/$(LIB_REL).c),$(LIB_REL))
endif

lib: $(if $(LIB_REL),$(LIB_OBJ_DIR)/$(LIB_REL).o)
ifeq ($(LIB_ARG),)
	$(error Usage: make lib <name>  e.g. make lib lpuart_driver or make lib sensors/mpu6050_driver)
endif
ifeq ($(LIB_REL),)
	$(error No source file found matching '$(LIB_ARG)' under $(LIB_DIR)/ -- use make newlib $(basename $(LIB_ARG)) to create it)
endif
	@echo "compiled $(LIB_DIR)/$(LIB_REL).c -> $(LIB_OBJ_DIR)/$(LIB_REL).o"

# `make newlib spi_driver`             -> lib/spi_driver/spi_driver.{c,h}
# `make newlib sensors/mpu6050_driver` -> lib/sensors/mpu6050_driver.{c,h}
# Existing files are never overwritten, so adding a file to an existing
# library directory is safe.
NEWLIB_NAME := $(basename $(NEWLIB_ARG))
ifeq ($(findstring /,$(NEWLIB_NAME)),)
NEWLIB_DIR  := $(NEWLIB_NAME)
NEWLIB_FILE := $(NEWLIB_NAME)
else
NEWLIB_DIR  := $(patsubst %/,%,$(dir $(NEWLIB_NAME)))
NEWLIB_FILE := $(notdir $(NEWLIB_NAME))
endif

newlib:
ifeq ($(NEWLIB_ARG),)
	$(error Usage: make newlib <name> or make newlib <dir>/<name>  e.g. make newlib sensors/mpu6050_driver)
endif
	@mkdir -p $(LIB_DIR)/$(NEWLIB_DIR)
	@for ext in c h; do \
	  f=$(LIB_DIR)/$(NEWLIB_DIR)/$(NEWLIB_FILE).$$ext; \
	  if [ -e "$$f" ]; then echo "skipped $$f (already exists)"; \
	  else printf '/*\n    Author: Henry Centeno\n    Description:\n*/\n' > "$$f"; echo "created $$f"; fi; \
	done
	code $(LIB_DIR)/$(NEWLIB_DIR)/$(NEWLIB_FILE).h
endif

# `make listlib`: enumerate every lib/*/*.c file that `make lib <name>`
# could build, without compiling anything. A separate, single-word target
# rather than a `lib` sub-argument, so it never collides with the real
# `list` target below or with MAKECMDGOALS parsing for `lib`.
.PHONY: listlib
ifneq ($(PROJECTS),)
listlib:
	@$(MAKE) -C $(firstword $(PROJECTS)) -f $(MAKEFILE_PATH) listlib
else
LIB_ALL := $(sort $(patsubst $(LIB_DIR)/%.c,%,$(wildcard $(LIB_DIR)/*/*.c)))
listlib:
	@echo "Libraries available under $(LIB_DIR)/:"
	@prev=; for l in $(LIB_ALL); do \
	  d=$${l%/*}; \
	  if [ "$$d" != "$$prev" ]; then echo "$$d/"; prev=$$d; fi; \
	  echo "   $${l##*/}"; \
	done
endif

.PHONY: all clean list
all: $(addprefix $(BIN_DIR)/,$(addsuffix .elf,$(PROGRAMS)))

COMMON_OBJS := $(OBJ_DIR)/startup_stm32g474xx.o $(OBJ_DIR)/system_stm32g4xx.o

# NOTE: driver code under ../lib is selected per-program, per-header (see
# LIB_HDRS_$(1)/LIB_OBJS_$(1) inside PROGRAM_template below). The compiler
# reports every ../lib/*.h the program transitively includes, and only the
# .c file sitting next to each of those headers is compiled and linked.
# So including sensors/mpu6050_driver.h builds mpu6050_driver.c but NOT
# its neighbour sensors/hcsr04_driver.c -- an unrelated or half-finished
# driver anywhere in ../lib (even in the same folder) can't break this
# build. --gc-sections only strips unused code at link time; it can't save
# you from a driver that fails to *compile* in the first place.
#
# Assumptions: each driver's .c has the same name/folder as its .h, and a
# driver's dependencies on other drivers are visible through its .h (an
# #include that lives only in a lib .c file is not scanned).

define PROGRAM_template
HDRS_$(1) := $$(shell $(CC) $(CFLAGS) -MM $(SRC_DIR)/$(1).c 2>/dev/null \
               | tr -d '\\' | tr ' ' '\n' \
               | grep -E '^$(HDR_DIR)/.*\.h$$$$')

# every ../lib/*.h the program transitively includes (gcc resolves the -I paths)
LIB_HDRS_$(1) := $$(sort $$(filter $(LIB_DIR)/%.h, \
    $$(shell $(CC) $(CFLAGS) -MM $(SRC_DIR)/$(1).c $$(HDRS_$(1)) 2>/dev/null \
        | tr -d '\\' | tr ' ' '\n')))

# only the matching .c files that actually exist (header-only libs add nothing)
LIB_OBJS_$(1) := $$(patsubst $(LIB_DIR)/%.c,$(LIB_OBJ_DIR)/%.o, \
    $$(wildcard $$(LIB_HDRS_$(1):.h=.c)))

OBJS_$(1) := $(OBJ_DIR)/$(1).o $$(patsubst $(HDR_DIR)/%.h,$(OBJ_DIR)/headers/%.o,$$(HDRS_$(1))) $$(LIB_OBJS_$(1)) $(COMMON_OBJS)

$(BIN_DIR)/$(1).elf: $$(OBJS_$(1)) $(LINKER_SCRIPT) | $(BIN_DIR)
	$(CC) $(MCU) -T$(LINKER_SCRIPT) -Wl,--gc-sections -Wl,-Map=$(BIN_DIR)/$(1).map -nostartfiles $$(filter-out $(LINKER_SCRIPT),$$^) $(LDLIBS) -o $$@
	$(SIZE) $$@
	$(OBJCOPY) -O ihex $$@ $(BIN_DIR)/$(1).hex
	$(OBJCOPY) -O binary $$@ $(BIN_DIR)/$(1).bin

# make blink -> build only, no flash
$(1): $(BIN_DIR)/$(1).elf
	@:

# make flash-blink -> build + program via OpenOCD/ST-Link
flash-$(1): $(BIN_DIR)/$(1).elf
	openocd -f interface/stlink.cfg -f target/stm32g4x.cfg \
	  -c "reset_config srst_only srst_nogate connect_assert_srst" \
	  -c "program $$< verify reset exit"

# make disarm-blink -> build + page through the disassembly (C source interleaved with asm)
disarm-$(1): $(BIN_DIR)/$(1).elf
	@$(OBJDUMP) -d -S $(OBJDUMP_COLOR) $$< | less -R

endef

$(foreach prog,$(PROGRAMS),$(eval $(call PROGRAM_template,$(prog))))

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) $(DEPFLAGS) -c $< -o $@

$(OBJ_DIR)/headers/%.o: $(HDR_DIR)/%.c | $(OBJ_DIR)/headers
	$(CC) $(CFLAGS) $(DEPFLAGS) -c $< -o $@

$(LIB_OBJ_DIR)/%.o: $(LIB_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(DEPFLAGS) -c $< -o $@

$(OBJ_DIR)/startup_stm32g474xx.o: $(STARTUP_DIR)/startup_stm32g474xx.s | $(OBJ_DIR)
	$(CC) $(MCU) -c $< -o $@

$(OBJ_DIR)/system_stm32g4xx.o: $(STARTUP_DIR)/system_stm32g4xx.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) $(DEPFLAGS) -c $< -o $@

$(OBJ_DIR) $(OBJ_DIR)/headers $(BIN_DIR):
	mkdir -p $@

-include $(wildcard $(OBJ_DIR)/*.d $(OBJ_DIR)/headers/*.d $(LIB_OBJ_DIR)/*/*.d)

clean:
ifneq ($(CLEAN_TARGETS),)
	@for p in $(CLEAN_TARGETS); do rm -rf $$p/bin; echo "cleaned $$p/bin"; done
else ifneq ($(PROJECTS),)
	rm -rf $(addsuffix /bin,$(PROJECTS)) lib/bin
else
	rm -rf $(BIN_DIR)
endif

list:
	@for d in */; do \
	  d=$${d%/}; \
	  if ls $$d/src/*.c >/dev/null 2>&1; then \
	    echo "$$d:"; \
	    for f in $$d/src/*.c; do echo "  $$(basename "$$f" .c)"; done; \
	  fi; \
	done

# `make HELP`: print a summary of every target this Makefile supports.
# Works the same from the top level or inside a project dir; the last
# section lists whatever this directory's context actually contains
# (projects at the top level, programs inside a project dir).
.PHONY: HELP
HELP:
	@echo "Embedded_Projects Makefile -- available targets"
	@echo ""
	@echo "Top level (run from Embedded_Projects/):"
	@echo "  make <project>                   to build a project."
	@echo "  make flash-<project>             to flash it."
	@echo "  make disarm-<project>            to to view the assembly generated."
	@echo "  make clean [proj ...]            to remove the bin directory for the named projects. If no project was given, will remove every project's bin directory and the shared lib/bin."
	@echo "  make list                        list out every project"
	@echo "  make project <name>              create a new project dir"
	@echo "  make lib <name>|<dir>/<name>     compile the given lib source file for a syntax check, does not link"
	@echo "  make newlib <name>|<dir>/<name>  create a lib source/header pair (new dir, or add to an existing one)"
	@echo "  make listlib                     list every library available under the lib directory"
	@echo "  make sim <project>               build, write <project>/debug.gdb, and offer to start QEMU (netduinoplus2) halted with a GDB server on :3333"
	@echo "  make debugsim <project>          run gdb-multiarch with <project>/debug.gdb, then kill QEMU (use a second terminal)"
	@echo "  make test [name]                 run the unit tests on this computer, or only tests/test_<name>.c"
	@echo "  make HELP                        show this message"
ifneq ($(PROJECTS),)
	@echo ""
	@echo "Projects found here:"
	@for p in $(PROJECTS); do echo "  $$p"; done
else ifneq ($(PROGRAMS),)
	@echo ""
	@echo "Programs found here (src/*.c):"
	@for p in $(PROGRAMS); do echo "  $$p"; done
endif