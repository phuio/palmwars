# Palmwars build (prc-tools-remix container: docker.io/tomari/prc-tools-remix)
#   make            -> dist/Palmwars.prc
#   make host-test  -> AI self-play harness (native gcc, see test/)
APP      := Palmwars2
CREATOR  := RML2
DB_NAME  := Palmwars2
DB_VER   := 8
BUILD    := build
DIST     := dist

CC      := m68k-palmos-gcc
OBJRES  := m68k-palmos-obj-res
BUILDPRC:= build-prc
# Stock 64-bit pilrc 3.2 misreads BMP headers; use the fixed build if present.
PILRC   := $(if $(wildcard tools/pilrc-3.2-fixed),$(CURDIR)/tools/pilrc-3.2-fixed,pilrc)

CFLAGS  := -O2 -Wall -Wno-unused -Wno-switch -palmos4
LDFLAGS := -palmos4
SOURCES := Src/Palmwars.c
HEADERS := $(wildcard Src/*.h) Rsc/PalmwarsRsc.h
RSC     := Rsc/Palmwars.rcp

.PHONY: all clean host-test container

all: $(DIST)/$(APP).prc

$(BUILD) $(DIST):
	mkdir -p $@

$(BUILD)/palmos.specs: | $(BUILD)
	palmdev-prep -q --dump-specs unused > $@

$(BUILD)/$(APP): $(SOURCES) $(HEADERS) Src/PalmwarsAI.c Src/PalmwarsAI.h $(BUILD)/palmos.specs
	$(CC) $(CFLAGS) -specs=$(CURDIR)/$(BUILD)/palmos.specs -IRsc -ISrc $(SOURCES) -o $@ $(LDFLAGS) -specs=$(CURDIR)/$(BUILD)/palmos.specs

$(DIST)/$(APP).prc: $(BUILD)/$(APP) $(RSC) Rsc/palmwarsmaps.bin | $(DIST)
	rm -f $(BUILD)/*.grc $(BUILD)/*.bin
	cd $(BUILD) && $(OBJRES) $(APP)
	cd $(BUILD) && $(PILRC) -q -I ../Rsc ../$(RSC) .
	cd $(BUILD) && $(BUILDPRC) --ok-to-install-newer -v $(DB_VER) ../$@ "$(DB_NAME)" $(CREATOR) *.grc *.bin

container:
	podman run --rm --platform linux/amd64 -v "$(CURDIR):/work" -w /work \
		docker.io/tomari/prc-tools-remix:latest make all

host-test:
	$(MAKE) -C test run

clean:
	rm -rf $(BUILD) $(DIST)
