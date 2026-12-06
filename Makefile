CC ?= gcc
CFLAGS ?= -Os -flto -ffunction-sections -fdata-sections \
          -fno-asynchronous-unwind-tables -fno-unwind-tables \
          -fno-stack-protector -fno-ident -fmerge-all-constants -std=gnu11
LDFLAGS ?= -Wl,--gc-sections -Wl,-z,noseparate-code -Wl,--build-id=none
PKGS = gtk+-3.0 webkit2gtk-4.1

webview: main.c
	$(CC) $(CFLAGS) main.c -o $@ $$(pkg-config --cflags --libs $(PKGS)) $(LDFLAGS)
	strip -s $@
	objcopy --remove-section=.comment --remove-section=.note.gnu.property \
	        --remove-section=.note.ABI-tag $@ 2>/dev/null || true

clean:
	rm -f webview

.PHONY: clean
