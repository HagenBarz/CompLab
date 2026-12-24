# Root Makefile for Comp Lab (Haba the Jut)
# Builds all 15 JUCE plugins via their Projucer-generated LinuxMakefiles.

CONFIG ?= Debug
TARGET ?= all
JOBS   ?= $(shell nproc)
V      ?= 0
FAST   ?= 0
JUCE_MODULES_DIR ?= $(HOME)/git/JUCE/modules
export JUCE_MODULES_DIR

# FAST=1: Rapid iteration build (Release -O3 without -flto, VST3 only unless TARGET is set,
# isolated build/fast + ReleaseNoLTO directories so LTO Release objects stay untouched).
# Release builds also pass -fno-math-errno -fno-trapping-math (strict IEEE-754, enables direct hardware sqrtss).
SAFE_RELEASE_CFLAGS := -fno-math-errno -fno-trapping-math

ifeq ($(FAST),1)
  CONFIG := Release
  ifeq ($(origin TARGET),file)
    TARGET := VST3
  endif
  EXTRA_MAKE_ARGS := CFLAGS="-fno-lto $(SAFE_RELEASE_CFLAGS)" LDFLAGS="-fno-lto" \
                     JUCE_OBJDIR=build/intermediate/ReleaseNoLTO \
                     JUCE_OUTDIR=build/fast
  BUILD_TAG := Release-Fast/NoLTO
else
  ifeq ($(CONFIG),Release)
    EXTRA_MAKE_ARGS := CFLAGS="$(SAFE_RELEASE_CFLAGS)"
  else
    EXTRA_MAKE_ARGS :=
  endif
  BUILD_TAG := $(CONFIG)
endif

ifeq ($(findstring -j,$(MAKEFLAGS)),)
  JFLAG := -j$(JOBS)
endif

DIR_OPTO := plugins/CompLab Opto/Builds/LinuxMakefile
DIR_FET  := plugins/CompLab FET/Builds/LinuxMakefile
DIR_4000 := plugins/CompLab 4000/Builds/LinuxMakefile
DIR_2500 := plugins/CompLab 2500/Builds/LinuxMakefile
DIR_160  := plugins/CompLab 160/Builds/LinuxMakefile
DIR_670  := plugins/CompLab 670/Builds/LinuxMakefile
DIR_124  := plugins/CompLab 124/Builds/LinuxMakefile
DIR_MU     := plugins/CompLab Mu/Builds/LinuxMakefile
DIR_UPDOWN := plugins/CompLab UpDown/Builds/LinuxMakefile
DIR_33609  := plugins/CompLab 33609/Builds/LinuxMakefile
DIR_ZENER  := plugins/CompLab Zener/Builds/LinuxMakefile
DIR_PWM    := plugins/CompLab PWM/Builds/LinuxMakefile
DIR_MB4      := plugins/CompLab MB 4/Builds/LinuxMakefile
DIR_SPECTRAL := plugins/CompLab Spectral/Builds/LinuxMakefile
DIR_ANALYZER := plugins/CompLab Analyzer/Builds/LinuxMakefile

PLUGINS := opto fet 4000 2500 160 670 124 mu updown 33609 zener pwm mb4 spectral analyzer

.PHONY: all debug release vst3 lv2 standalone package clean help \
        $(PLUGINS) $(addprefix clean-,$(PLUGINS))

all: $(PLUGINS)

debug:
	@$(MAKE) all CONFIG=Debug TARGET=$(TARGET)

release:
	@$(MAKE) all CONFIG=Release TARGET=$(TARGET)

vst3:
	@$(MAKE) all CONFIG=$(CONFIG) TARGET=VST3

lv2:
	@$(MAKE) all CONFIG=$(CONFIG) TARGET=LV2

standalone:
	@$(MAKE) all CONFIG=$(CONFIG) TARGET=Standalone

package:
	@./scripts/package-linux-release.sh

opto:
	@echo "=== Building CompLab Opto ($(BUILD_TAG) / $(TARGET)) ==="
	@$(MAKE) $(JFLAG) -C "$(DIR_OPTO)" CONFIG=$(CONFIG) V=$(V) $(EXTRA_MAKE_ARGS) $(TARGET)

fet:
	@echo "=== Building CompLab FET ($(BUILD_TAG) / $(TARGET)) ==="
	@$(MAKE) $(JFLAG) -C "$(DIR_FET)" CONFIG=$(CONFIG) V=$(V) $(EXTRA_MAKE_ARGS) $(TARGET)

4000:
	@echo "=== Building CompLab 4000 ($(BUILD_TAG) / $(TARGET)) ==="
	@$(MAKE) $(JFLAG) -C "$(DIR_4000)" CONFIG=$(CONFIG) V=$(V) $(EXTRA_MAKE_ARGS) $(TARGET)

2500:
	@echo "=== Building CompLab 2500 ($(BUILD_TAG) / $(TARGET)) ==="
	@$(MAKE) $(JFLAG) -C "$(DIR_2500)" CONFIG=$(CONFIG) V=$(V) $(EXTRA_MAKE_ARGS) $(TARGET)

160:
	@echo "=== Building CompLab 160 ($(BUILD_TAG) / $(TARGET)) ==="
	@$(MAKE) $(JFLAG) -C "$(DIR_160)" CONFIG=$(CONFIG) V=$(V) $(EXTRA_MAKE_ARGS) $(TARGET)

670:
	@echo "=== Building CompLab 670 ($(BUILD_TAG) / $(TARGET)) ==="
	@$(MAKE) $(JFLAG) -C "$(DIR_670)" CONFIG=$(CONFIG) V=$(V) $(EXTRA_MAKE_ARGS) $(TARGET)

124:
	@echo "=== Building CompLab 124 ($(BUILD_TAG) / $(TARGET)) ==="
	@$(MAKE) $(JFLAG) -C "$(DIR_124)" CONFIG=$(CONFIG) V=$(V) $(EXTRA_MAKE_ARGS) $(TARGET)

mu:
	@echo "=== Building CompLab Mu ($(BUILD_TAG) / $(TARGET)) ==="
	@$(MAKE) $(JFLAG) -C "$(DIR_MU)" CONFIG=$(CONFIG) V=$(V) $(EXTRA_MAKE_ARGS) $(TARGET)

updown:
	@echo "=== Building CompLab UpDown ($(BUILD_TAG) / $(TARGET)) ==="
	@$(MAKE) $(JFLAG) -C "$(DIR_UPDOWN)" CONFIG=$(CONFIG) V=$(V) $(EXTRA_MAKE_ARGS) $(TARGET)

33609:
	@echo "=== Building CompLab 33609 ($(BUILD_TAG) / $(TARGET)) ==="
	@$(MAKE) $(JFLAG) -C "$(DIR_33609)" CONFIG=$(CONFIG) V=$(V) $(EXTRA_MAKE_ARGS) $(TARGET)

zener:
	@echo "=== Building CompLab Zener ($(BUILD_TAG) / $(TARGET)) ==="
	@$(MAKE) $(JFLAG) -C "$(DIR_ZENER)" CONFIG=$(CONFIG) V=$(V) $(EXTRA_MAKE_ARGS) $(TARGET)

pwm:
	@echo "=== Building CompLab PWM ($(BUILD_TAG) / $(TARGET)) ==="
	@$(MAKE) $(JFLAG) -C "$(DIR_PWM)" CONFIG=$(CONFIG) V=$(V) $(EXTRA_MAKE_ARGS) $(TARGET)

mb4:
	@echo "=== Building CompLab MB 4 ($(BUILD_TAG) / $(TARGET)) ==="
	@$(MAKE) $(JFLAG) -C "$(DIR_MB4)" CONFIG=$(CONFIG) V=$(V) $(EXTRA_MAKE_ARGS) $(TARGET)

spectral:
	@echo "=== Building CompLab Spectral ($(BUILD_TAG) / $(TARGET)) ==="
	@$(MAKE) $(JFLAG) -C "$(DIR_SPECTRAL)" CONFIG=$(CONFIG) V=$(V) $(EXTRA_MAKE_ARGS) $(TARGET)

analyzer:
	@echo "=== Building CompLab Analyzer ($(BUILD_TAG) / $(TARGET)) ==="
	@$(MAKE) $(JFLAG) -C "$(DIR_ANALYZER)" CONFIG=$(CONFIG) V=$(V) $(EXTRA_MAKE_ARGS) $(TARGET)

clean: $(addprefix clean-,$(PLUGINS))

define CLEAN_PLUGIN_RULE
clean-$(1):
	@$$(MAKE) -C "$$($(2))" CONFIG=Debug clean
	@$$(MAKE) -C "$$($(2))" CONFIG=Release clean
	@rm -rf "$$($(2))/build/fast" "$$($(2))/build/intermediate/ReleaseNoLTO"
endef

$(eval $(call CLEAN_PLUGIN_RULE,opto,DIR_OPTO))
$(eval $(call CLEAN_PLUGIN_RULE,fet,DIR_FET))
$(eval $(call CLEAN_PLUGIN_RULE,4000,DIR_4000))
$(eval $(call CLEAN_PLUGIN_RULE,2500,DIR_2500))
$(eval $(call CLEAN_PLUGIN_RULE,160,DIR_160))
$(eval $(call CLEAN_PLUGIN_RULE,670,DIR_670))
$(eval $(call CLEAN_PLUGIN_RULE,124,DIR_124))
$(eval $(call CLEAN_PLUGIN_RULE,mu,DIR_MU))
$(eval $(call CLEAN_PLUGIN_RULE,updown,DIR_UPDOWN))
$(eval $(call CLEAN_PLUGIN_RULE,33609,DIR_33609))
$(eval $(call CLEAN_PLUGIN_RULE,zener,DIR_ZENER))
$(eval $(call CLEAN_PLUGIN_RULE,pwm,DIR_PWM))
$(eval $(call CLEAN_PLUGIN_RULE,mb4,DIR_MB4))
$(eval $(call CLEAN_PLUGIN_RULE,spectral,DIR_SPECTRAL))
$(eval $(call CLEAN_PLUGIN_RULE,analyzer,DIR_ANALYZER))

help:
	@echo "Comp Lab Build Targets:"
	@echo "  make                                                                                  Build all 15 plugins (Debug, all formats)"
	@echo "  make release                                                                          Build all 15 plugins (Release, all formats)"
	@echo "  make opto|fet|4000|2500|160|670|124|mu|updown|33609|zener|pwm|mb4|spectral|analyzer   Build a single plugin"
	@echo "  make vst3|lv2|standalone                  Build only one format for all plugins"
	@echo "  make package                              Package built VST3 & LV2 bundles into dist/*.tar.gz"
	@echo "  make clean                                Clean Debug & Release builds for all plugins"
	@echo ""
	@echo "Options:"
	@echo "  CONFIG=Debug|Release  Build configuration (default: Debug)"
	@echo "  FAST=1                Fast Release -O3 without -flto, VST3 only (isolated build/fast)"
	@echo "  TARGET=all|VST3|LV2|Standalone  Format target (default: all, VST3 when FAST=1)"
	@echo "  JUCE_MODULES_DIR=...  Path to JUCE/modules (default: $(HOME)/git/JUCE/modules)"
	@echo "  JOBS=N                Parallel jobs (default: nproc)"
	@echo "  V=1                   Verbose compiler output"
	@echo ""
	@echo "Examples:"
	@echo "  make release JUCE_MODULES_DIR=/opt/JUCE/modules"
	@echo "  make fet FAST=1"
	@echo "  make 2500 CONFIG=Release TARGET=VST3"
	@echo "  make 670 TARGET=Standalone"
