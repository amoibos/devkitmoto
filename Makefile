# devkitMOTO
#
#   make                        library, tools and examples
#   make PROG=dir/game          additionally build dir/game.c
#   make rom                    additionally build cartridges (only TO)
#   make test                   run the tests in the simulator uCsim (needs python)
#   make emutest                run the examples in the emulator Theodore, after building all models;
#                               THEODORE is the path of its libretro core
#
# SDCC    prefix of the SDCC programs, e.g. /opt/sdcc/bin/
# SDCCFLAGS, SDLDFLAGS          e.g. to use the headers and libraries of an SDCC that is not installed
# MODEL   computer to build for: mo5, to770 or to8

MODEL     ?= mo5
SDCC      ?=
CC        ?= cc
SDCCFLAGS ?=
SDLDFLAGS ?=
PROG      ?=

ifeq ($(MODEL),mo5)
FAMILY  = mo
ORG     = 0x2600
else ifeq ($(MODEL),to770)
FAMILY  = to
ORG     = 0x7000
else ifeq ($(MODEL),to8)
FAMILY  = to
ORG     = 0x7000
else
$(error Unknown MODEL $(MODEL))
endif

# border is replaced on the TO8, as the register also selects the video page
ifeq ($(MODEL),to8)
EXTRA   = mode page plot planes bankmove
else ifeq ($(MODEL),to770)
EXTRA   = border bankmove
else
EXTRA   = border
endif

LIBDIR   = lib/$(MODEL)
OBJDIR   = build/$(MODEL)
MOTOBIN  = bin/motobin
MOTODISK = bin/motodisk
MOTOPIC  = bin/motopic
LIBOBJ   = $(addprefix $(OBJDIR)/lib/, $(addsuffix .rel, putchar getchar getkey pen beep $(EXTRA) \
             vsync gfxclear pixel cells attr line rect joystick sprite sprshift sprdraw unplane unpack disk file bank mouse dac))
HEADERS  = $(wildcard include/*.h)
PROGRAMS = $(basename $(wildcard examples/*.c examples/$(MODEL)/*.c)) $(PROG)
VPATH    = $(sort $(dir $(PROGRAMS))) test
K7       = $(addprefix $(OBJDIR)/, $(addsuffix .k7, $(notdir $(PROGRAMS))))

MODELDEF = $(shell echo $(MODEL) | tr a-z A-Z)
# --no-std-crt0 is also needed when compiling the module with main ()
CFLAGS6809 = -mmc6809 --no-std-crt0 $(SDCCFLAGS) -Iinclude -D__MOTO_$(MODELDEF)

all: $(LIBDIR)/crt0.rel $(LIBDIR)/moto.lib $(MOTOBIN) $(MOTODISK) $(MOTOPIC) $(K7) $(OBJDIR)/disk.fd $(OBJDIR)/picture.fd $(OBJDIR)/disktest.k7 $(OBJDIR)/banktest.k7 $(OBJDIR)/mousetest.k7 $(OBJDIR)/soundtest.k7

$(MOTOBIN): tools/motobin.c
	@mkdir -p $(@D)
	$(CC) -std=c99 -O2 -Wall -o $@ $<

$(MOTODISK): tools/motodisk.c
	@mkdir -p $(@D)
	$(CC) -std=c99 -O2 -Wall -o $@ $<

$(MOTOPIC): tools/motopic.c
	@mkdir -p $(@D)
	$(CC) -std=c99 -O2 -Wall -o $@ $< -lm

$(OBJDIR)/%.pic: examples/%.png $(MOTOPIC)
	@mkdir -p $(@D)
	$(MOTOPIC) -m $(MODEL) -o $(OBJDIR)/$*.png $< $@

$(OBJDIR)/part.pic: examples/picture.png $(OBJDIR)/picture.pic $(MOTOPIC)
	$(MOTOPIC) -m $(MODEL) -r 64,48,192,104 -d 0 $(if $(filter to8,$(MODEL)),-p $(OBJDIR)/picture.pic) -o $(OBJDIR)/part.png $< $@

$(OBJDIR)/picture.fd: $(OBJDIR)/picture.pic $(OBJDIR)/part.pic $(MOTODISK)
	$(MOTODISK) $@ $(OBJDIR)/picture.pic $(OBJDIR)/part.pic

$(OBJDIR)/disk.fd: examples/disk.txt $(MOTODISK)
	@mkdir -p $(@D)
	$(MOTODISK) $@ HELLO.TXT=$<

$(LIBDIR)/crt0.rel: src/$(FAMILY)/crt0_$(MODEL).s
	@mkdir -p $(@D)
	$(SDCC)sdas6809 -plosgff $@ $<

$(OBJDIR)/lib/%.rel: src/$(FAMILY)/%.s src/$(FAMILY)/hw.inc
	@mkdir -p $(@D)
	$(SDCC)sdas6809 -plosgff -Isrc/$(FAMILY) $@ $<

$(OBJDIR)/lib/%.rel: src/common/%.s src/$(FAMILY)/hw.inc
	@mkdir -p $(@D)
	$(SDCC)sdas6809 -plosgff -Isrc/$(FAMILY) $@ $<

$(OBJDIR)/lib/%.rel: src/$(MODEL)/%.s
	@mkdir -p $(@D)
	$(SDCC)sdas6809 -plosgff $@ $<

$(OBJDIR)/lib/%.rel: src/$(MODEL)/%.c $(HEADERS)
	@mkdir -p $(@D)
	$(SDCC)sdcc $(CFLAGS6809) -c $< -o $@

$(OBJDIR)/lib/%.rel: src/common/%.c $(HEADERS)
	@mkdir -p $(@D)
	$(SDCC)sdcc $(CFLAGS6809) -c $< -o $@

$(LIBDIR)/moto.lib: $(LIBOBJ)
	@mkdir -p $(@D)
	rm -f $@
	$(SDCC)sdar -rcD $@ $^

$(OBJDIR)/%.rel: %.c $(HEADERS)
	@mkdir -p $(@D)
	$(SDCC)sdcc $(CFLAGS6809) -c $< -o $@

# crt0.rel has to be the first file. Data location 0 means: directly after the code.
$(OBJDIR)/%.ihx: $(OBJDIR)/%.rel $(LIBDIR)/crt0.rel $(LIBDIR)/moto.lib
	$(SDCC)sdcc -mmc6809 $(SDLDFLAGS) --no-std-crt0 --code-loc $(ORG) --data-loc 0 $(LIBDIR)/crt0.rel $< $(LIBDIR)/moto.lib -o $@

$(OBJDIR)/%.k7: $(OBJDIR)/%.ihx $(MOTOBIN)
	$(MOTOBIN) -m $(FAMILY) -e $(ORG) -n "$$(echo $* | cut -c1-8)" $< $@
	$(MOTOBIN) -m $(FAMILY) -e $(ORG) $< $(OBJDIR)/$*.bin

$(OBJDIR)/%.rom: $(OBJDIR)/%.ihx $(MOTOBIN)
	$(MOTOBIN) -m $(FAMILY) -e $(ORG) -n "$$(echo $* | cut -c1-8)" $< $@

ifeq ($(FAMILY),to)
rom: all $(K7:.k7=.rom)
test: rom
endif
TESTENV = $(if $(SDCC),SDCC_BIN="$(SDCC)")
test: all $(OBJDIR)/gfxtest.ihx
	$(TESTENV) python test/run.py $(OBJDIR)/hello
	$(TESTENV) python test/gfx.py $(OBJDIR)/gfxtest

emutest:
	python test/emu.py

clean:
	rm -rf build lib bin

.PHONY: all rom test emutest clean
.SECONDARY:
.DELETE_ON_ERROR:
