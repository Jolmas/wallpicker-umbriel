# Umbriel Wallpicker - build helper
#
# Usage:
#   make                 # configure + build (Release)
#   make build           # same as above
#   make install         # build + install into PREFIX (default: ~/.local)
#   make clean           # remove compiled artifacts
#   make distclean       # remove the whole build directory
#
# Override variables on the command line, e.g.:
#   make PREFIX=/usr BUILD_TYPE=Debug install
#   make BUILD_DIR=build-debug BUILD_TYPE=Debug build
#   make DESTDIR=/tmp/pkg PREFIX=/usr install

.DEFAULT_GOAL := build

BUILD_DIR    ?= build
BUILD_TYPE   ?= Release
PREFIX       ?= $(HOME)/.local
GENERATOR    ?= Ninja
CMAKE        ?= cmake
BUILD_JOBS   ?= $(shell nproc 2>/dev/null || getconf _NPROCESSORS_ONLN 2>/dev/null || echo 1)
CMAKE_FLAGS  ?=
DESTDIR      ?=

.PHONY: all build configure clean distclean install run help

all: build

configure:
	@if [ -f "$(BUILD_DIR)/CMakeCache.txt" ]; then \
		$(CMAKE) -S . -B "$(BUILD_DIR)" \
			-DCMAKE_BUILD_TYPE="$(BUILD_TYPE)" \
			-DCMAKE_INSTALL_PREFIX="$(PREFIX)" \
			$(CMAKE_FLAGS); \
	else \
		$(CMAKE) -S . -B "$(BUILD_DIR)" -G "$(GENERATOR)" \
			-DCMAKE_BUILD_TYPE="$(BUILD_TYPE)" \
			-DCMAKE_INSTALL_PREFIX="$(PREFIX)" \
			$(CMAKE_FLAGS); \
	fi

build: configure
	$(CMAKE) --build "$(BUILD_DIR)" --parallel "$(BUILD_JOBS)"

install: build
	DESTDIR="$(DESTDIR)" $(CMAKE) --install "$(BUILD_DIR)"
	@echo "Installed umbriel-wallpicker -> $(DESTDIR)$(PREFIX)"

clean:
	@if [ -f "$(BUILD_DIR)/CMakeCache.txt" ]; then \
		$(CMAKE) --build "$(BUILD_DIR)" --target clean; \
	else \
		echo "Nothing to clean: $(BUILD_DIR) is not configured"; \
	fi

distclean:
	rm -rf "$(BUILD_DIR)"

run: build
	"./$(BUILD_DIR)/umbriel-wallpicker"

help:
	@echo "Targets:"
	@echo "  build      Configure and build (default)"
	@echo "  install    Build and install into PREFIX"
	@echo "  clean      Remove compiled artifacts"
	@echo "  distclean  Remove the build directory"
	@echo "  run        Build and run the picker"
	@echo ""
	@echo "Variables: BUILD_DIR=$(BUILD_DIR) BUILD_TYPE=$(BUILD_TYPE) PREFIX=$(PREFIX)"
	@echo "           GENERATOR=$(GENERATOR) BUILD_JOBS=$(BUILD_JOBS) DESTDIR=$(DESTDIR)"
