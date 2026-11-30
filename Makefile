# SPDX-License-Identifier: LGPL-2.1 OR MIT
#
# make check NOLIBCDIR=/path/to/linux/tools/include/nolibc
#
# For another arch also pass CROSS_COMPILE, UAPIDIR (its kernel headers,
# can be a list) and RUN (e.g. RUN=qemu-m68k). EXTRA_CFLAGS is for things
# like -m68000.

ifneq ($(MAKECMDGOALS),clean)
ifndef NOLIBCDIR
$(error NOLIBCDIR not set, point it at linux's tools/include/nolibc)
endif
endif

CC = $(CROSS_COMPILE)gcc
BUILDDIR ?= _build

CFLAGS = -include $(NOLIBCDIR)/nolibc.h \
	 -include include/nolibc-extensions.h \
	 -std=c99 -Os -Wall -Wextra -Werror \
	 -nostdlib -static
ifdef UAPIDIR
CFLAGS += $(addprefix -I,$(UAPIDIR))
endif
CFLAGS += $(EXTRA_CFLAGS)

HEADERS = include/nolibc-extensions.h $(wildcard include/nolibc-extensions/*.h)
TESTS = $(patsubst tests/%.c,%,$(wildcard tests/*.c))

.PHONY: check
check: $(addprefix check-,$(TESTS))

.PHONY: $(addprefix check-,$(TESTS))
$(addprefix check-,$(TESTS)): check-%: $(BUILDDIR)/%
	@echo "== $*"
	@$(RUN) $<

$(BUILDDIR)/%: tests/%.c tests/test.h $(HEADERS) | $(BUILDDIR)
	$(CC) $(CFLAGS) -o $@ $< -lgcc

# Don't delete the test binaries after running them
.SECONDARY:

$(BUILDDIR):
	mkdir -p $@

.PHONY: clean
clean:
	rm -rf $(BUILDDIR)
