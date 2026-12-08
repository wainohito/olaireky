# Olaireky for macOS, the window.
#
#   make        build "Olaireky.app" (signed ad hoc) in .build/release
#   make run    build it and open it
#
# It needs whitegated with the traffic (WhiteGate Lite 0.3 or later): for
# now, from ../../whitegate/whitegate/macos, branch macos-traffic,
# make && sudo make install.

BUILD := .build/release
APP   := $(BUILD)/Olaireky.app

.PHONY: all build app run

all: build

build:
	swift build -c release
	$(MAKE) app

app:
	rm -rf "$(APP)"
	mkdir -p "$(APP)/Contents/MacOS" "$(APP)/Contents/Resources"
	cp $(BUILD)/Olaireky "$(APP)/Contents/MacOS/Olaireky"
	cp data/Olaireky-Info.plist "$(APP)/Contents/Info.plist"
	codesign --force --sign - "$(APP)"

run: build
	open "$(APP)"
