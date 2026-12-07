CC ?= gcc
CFLAGS ?= -O3 -march=native -pipe -Wall -Wextra -Wno-unused-parameter -Iinclude
CFLAGS += $(shell pkg-config --cflags gtk+-3.0 gtk-layer-shell-0 ayatana-appindicator3-0.1 cairo)
LIBS = $(shell pkg-config --libs gtk+-3.0 gtk-layer-shell-0 ayatana-appindicator3-0.1 cairo) -lm

PREFIX ?= /usr/local
BINDIR ?= $(PREFIX)/bin

SRCS = src/main.c \
       src/config.c \
       src/ipc.c \
       src/layer.c \
       src/tray.c \
       src/season.c \
       src/utils.c \
       src/seasons/winter/winter.c \
       src/seasons/spring/spring.c \
       src/seasons/summer/summer.c \
       src/seasons/autumn/autumn.c

OBJS = $(SRCS:.c=.o)
TARGET = sswi

all: $(TARGET)

check-deps:
	@command -v pkg-config >/dev/null 2>&1 || { echo "Error: pkg-config is required"; exit 1; }
	@pkg-config --exists gtk+-3.0 gtk-layer-shell-0 ayatana-appindicator3-0.1 cairo || { \
		echo "Missing required development libraries (see requirements.txt):"; \
		pkg-config --print-errors --exists gtk+-3.0 gtk-layer-shell-0 ayatana-appindicator3-0.1 cairo; \
		exit 1; \
	}
	@echo "All build dependencies satisfied."

$(TARGET): $(OBJS)
	$(CC) $(OBJS) $(LIBS) -o $(TARGET)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

install: $(TARGET)
	install -d $(DESTDIR)$(BINDIR)
	install -m 755 $(TARGET) $(DESTDIR)$(BINDIR)/$(TARGET)
	install -d $(DESTDIR)/usr/share/applications
	install -m 644 assets/sswi.desktop $(DESTDIR)/usr/share/applications/ 2>/dev/null || true
	install -d $(DESTDIR)/usr/share/icons/hicolor/scalable/apps
	install -m 644 assets/icons/sswi.svg $(DESTDIR)/usr/share/icons/hicolor/scalable/apps/sswi.svg 2>/dev/null || true
	@gtk-update-icon-cache -q -f -t $(DESTDIR)/usr/share/icons/hicolor 2>/dev/null || true

uninstall:
	rm -f $(DESTDIR)$(BINDIR)/$(TARGET)
	rm -f $(DESTDIR)/usr/share/applications/sswi.desktop
	rm -f $(DESTDIR)/usr/share/icons/hicolor/scalable/apps/sswi.svg

user-install: $(TARGET)
	install -d $(HOME)/.local/bin
	install -m 755 $(TARGET) $(HOME)/.local/bin/$(TARGET)
	install -d $(HOME)/.local/share/applications
	install -m 644 assets/sswi.desktop $(HOME)/.local/share/applications/ 2>/dev/null || true
	install -d $(HOME)/.local/share/icons/hicolor/scalable/apps
	install -m 644 assets/icons/sswi.svg $(HOME)/.local/share/icons/hicolor/scalable/apps/sswi.svg 2>/dev/null || true
	@gtk-update-icon-cache -q -f -t $(HOME)/.local/share/icons/hicolor 2>/dev/null || true
	install -d $(HOME)/.config/systemd/user
	install -m 644 assets/sswi.service $(HOME)/.config/systemd/user/ 2>/dev/null || true
	@systemctl --user daemon-reload >/dev/null 2>&1 || true

user-uninstall:
	@systemctl --user disable --now sswi.service >/dev/null 2>&1 || true
	rm -f $(HOME)/.local/bin/$(TARGET)
	rm -f $(HOME)/.local/share/applications/sswi.desktop
	rm -f $(HOME)/.local/share/icons/hicolor/scalable/apps/sswi.svg
	rm -f $(HOME)/.config/systemd/user/sswi.service
	@systemctl --user daemon-reload >/dev/null 2>&1 || true

.PHONY: all check-deps clean install uninstall user-install user-uninstall
