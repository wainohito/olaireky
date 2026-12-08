# Olaireky.app — the GNUstep / NEXTSPACE window.
#   . /Developer/Makefiles/GNUstep.sh   (NEXTSPACE)   or   . /usr/share/GNUstep/Makefiles/GNUstep.sh
#   make CC=clang OBJC=clang && make install GNUSTEP_INSTALLATION_DOMAIN=LOCAL
include $(GNUSTEP_MAKEFILES)/common.make

APP_NAME = Olaireky
VERSION = 0.1.1
Olaireky_OBJC_FILES = main.m Controller.m Service.m Cells.m Words.m
Olaireky_RESOURCE_FILES = Olaireky.png
Olaireky_MAIN_MODEL_FILE =
Olaireky_APPLICATION_ICON = Olaireky.png
ADDITIONAL_OBJCFLAGS += -fobjc-arc -Wall -Wno-unused-parameter -DOLAIREKY_VERSION=\"$(VERSION)\" $(shell pkg-config --cflags gio-2.0)
ADDITIONAL_GUI_LIBS += $(shell pkg-config --libs gio-2.0)

include $(GNUSTEP_MAKEFILES)/application.make
