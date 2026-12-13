TARGET = nyalauncy
# Sources by folder (see README "Project layout")
UI      = ui icon intro search work shot fx disc
SCREENS = home music video games saves transfer gameplug homebrew files plugins settings power sysinfo usb nerd devtools
SYSTEM  = config bootmode arkset fsutil sound preview player lang sctrl_stub
CORE    = config_core id3_core isoinfo_core plugins_core library_core crc32_core

OBJS = src/main.o \
       $(addprefix src/ui/,$(addsuffix .o,$(UI))) \
       $(addprefix src/screens/,$(addsuffix .o,$(SCREENS))) \
       $(addprefix src/system/,$(addsuffix .o,$(SYSTEM))) \
       $(addprefix src/core/,$(addsuffix .o,$(CORE)))
INCDIR = src src/ui src/screens src/system src/core

# -MMD -MP: write .d files listing the headers each object uses, so editing
# a header (e.g. NYA_VERSION in ui.h) rebuilds every file that includes it.
CFLAGS = -O2 -G0 -Wall -MMD -MP
LIBS = -lm -lpspmp3 -lpspatrac3 -lpsputility -lpspaudio -lpsprtc -lpsppower -lpspusb -lpspusbstor -lpspkubridge -lpspctrl -lpspdisplay

EXTRA_TARGETS = EBOOT.PBP

# EFAWARE tells ARK this app handles the PSP Go internal storage itself, so it
# is started as a Memory Stick app and ms0: stays the real Memory Stick.
SFOFLAGS = -d EFAWARE=1
# 52 MB of RAM on the PSP Go/Slim (instead of 24): room for songs read
# ahead for USB mode.
PSP_LARGE_MEMORY = 1
PSP_EBOOT_TITLE = NyaLauncy
PSP_EBOOT_ICON = assets/ICON0.PNG
PSP_EBOOT_PIC1 = assets/PIC1.PNG

EXTRA_CLEAN = $(OBJS:.o=.d)

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak

-include $(OBJS:.o=.d)
