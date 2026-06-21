FONTCONVERT ?= fontconvert
FONT        := fonts/RobotoMono-Medium.ttf
SIZES       := 6 9 36

TARGETS := $(foreach sz,$(SIZES),RobotoMono_Medium$(sz)pt7b.h)

.PHONY: all clean

all: $(TARGETS)

RobotoMono_Medium%pt7b.h: $(FONT)
	$(FONTCONVERT) $< $* 32 163 > $@

clean:
	rm -f $(TARGETS)
