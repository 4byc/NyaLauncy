TARGET = nyalauncy
OBJS = main.o home.o homebrew.o games.o files.o settings.o power.o bootmode.o plugins.o nerd.o sysinfo.o usb.o ui.o sound.o lang.o config.o config_core.o fsutil.o arkset.o isoinfo_core.o plugins_core.o sctrl_stub.o

# -MMD -MP: write .d files listing the headers each object uses, so editing
# a header (e.g. NYA_VERSION in ui.h) rebuilds every file that includes it.
CFLAGS = -O2 -G0 -Wall -MMD -MP
LIBS = -lpspaudio -lpsprtc -lpsppower -lpspusb -lpspusbstor -lpspkubridge -lpspctrl -lpspdisplay

EXTRA_TARGETS = EBOOT.PBP

# EFAWARE tells ARK this app handles the PSP Go internal storage itself, so it
# is started as a Memory Stick app and ms0: stays the real Memory Stick.
# DISC_ID gives NyaLauncy a fixed ID, so tools such as PRXshot keep using
# the same folder (PSP/SCREENSHOT/NYAL00001) after an update.
SFOFLAGS = -d EFAWARE=1 -s DISC_ID=NYAL00001
PSP_EBOOT_TITLE = NyaLauncy
PSP_EBOOT_ICON = assets/ICON0.PNG
PSP_EBOOT_PIC1 = assets/PIC1.PNG

EXTRA_CLEAN = $(OBJS:.o=.d)

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak

-include $(OBJS:.o=.d)
