LIMINE_VERSION := 12.9.6
LIMINE_ARCHIVE := build/limine-$(LIMINE_VERSION).tar.gz
LIMINE_PREPARED := build/limine/.prepared
LIMINE_INPUTS := $(LIMINE_ARCHIVE) limine.mk
HOST_CC := cc
LIMINE_CONFIG := $(LIMINE_VERSION) $(HOST_CC)

$(LIMINE_ARCHIVE): | build
	curl -fL \
		https://github.com/Limine-Bootloader/Limine/releases/download/v$(LIMINE_VERSION)/limine-binary.tar.gz \
		-o $@

$(LIMINE_PREPARED): $(LIMINE_INPUTS)
	rm -rf build/limine
	mkdir -p build/limine
	tar -xzf $(LIMINE_ARCHIVE) --strip-components=1 -C build/limine
	MAKEFLAGS= $(call shell_quote,$(MAKE_COMMAND)) -C build/limine CC=$(call shell_quote,$(HOST_CC))
	@rm -f $(ISO)
	@printf '%s\n' $(call shell_quote,$(LIMINE_CONFIG)) > $@

ifneq ($(call config_changed,$(LIMINE_CONFIG),$(LIMINE_PREPARED)),)
$(LIMINE_PREPARED) $(ISO): FORCE
endif
