# Olaireky for macOS, the window.
#
#   make        build "Olaireky.app" (signed ad hoc) in .build/release
#   make run    build it and open it
#   make pkg    the installer, for Intel and Apple silicon, with whitegated:
#               .build/pkg/Olaireky-VERSION.pkg
#
# It needs whitegated with the traffic (WhiteGate Lite 0.3 or later). The
# installer brings it, built from WhiteGate's source (WHITEGATE, below);
# it puts it in only if the one there is older.

BUILD := .build/release
APP   := $(BUILD)/Olaireky.app
VERSION := $(shell /usr/libexec/PlistBuddy -c 'Print CFBundleShortVersionString' data/Olaireky-Info.plist)
UBUILD := .build/apple/Products/Release
PKGDIR := .build/pkg
# WhiteGate's macOS source, for whitegated (github.com/wainohito/whitegate).
WHITEGATE ?= ../../whitegate/whitegate/macos
WGVERSION = $(shell /usr/libexec/PlistBuddy -c 'Print CFBundleShortVersionString' $(WHITEGATE)/data/WhiteGate-Info.plist)

.PHONY: all build app run pkg

all: build

build:
	swift build -c release
	$(MAKE) app

app:
	rm -rf "$(APP)"
	mkdir -p "$(APP)/Contents/MacOS" "$(APP)/Contents/Resources"
	cp $(BUILD)/Olaireky "$(APP)/Contents/MacOS/Olaireky"
	cp icon/Olaireky.icns "$(APP)/Contents/Resources/Olaireky.icns"
	cp data/Olaireky-Info.plist "$(APP)/Contents/Info.plist"
	codesign --force --sign - "$(APP)"

run: build
	open "$(APP)"

# Two packages: whitegated (WhiteGate's own, as its installer has it) and
# the app. Signed ad hoc: not by a Developer ID, so macOS asks once to allow it.
pkg:
	swift build -c release --arch arm64 --arch x86_64
	$(MAKE) app BUILD=$(UBUILD)
	$(MAKE) -C $(WHITEGATE) daemon-pkg
	rm -rf $(PKGDIR)
	mkdir -p $(PKGDIR)/app-root/Applications $(PKGDIR)/resources
	ditto --norsrc --noextattr "$(UBUILD)/Olaireky.app" "$(PKGDIR)/app-root/Applications/Olaireky.app"
	pkgbuild --root $(PKGDIR)/app-root --component-plist pkg/component.plist \
		--identifier org.olaireky.Olaireky.pkg --version $(VERSION) --install-location / \
		--ownership recommended $(PKGDIR)/app.pkg
	cp $(WHITEGATE)/.build/pkg/whitegated.pkg $(PKGDIR)/whitegated.pkg
	cp pkg/resources/welcome.txt $(PKGDIR)/resources/
	cp LICENSE $(PKGDIR)/resources/LICENSE.txt
	sed 's/@WGVERSION@/$(WGVERSION)/' $(WHITEGATE)/pkg/whitegated-choice.js > $(PKGDIR)/choice.js
	sed -e 's/@VERSION@/$(VERSION)/' -e 's/@WGVERSION@/$(WGVERSION)/' \
		-e '/@CHOICE_JS@/{' -e 'r $(PKGDIR)/choice.js' -e 'd' -e '}' \
		pkg/distribution.xml > $(PKGDIR)/distribution.xml
	productbuild --distribution $(PKGDIR)/distribution.xml --resources $(PKGDIR)/resources \
		--package-path $(PKGDIR) "$(PKGDIR)/Olaireky-$(VERSION).pkg"
	@echo "$(PKGDIR)/Olaireky-$(VERSION).pkg (whitegated $(WGVERSION))"
