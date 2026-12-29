TARGET = KumpulanHadis
OBJS = src/main.o src/app.o
CFLAGS = -O2 -G0 -Wall -Wno-misleading-indentation -Wno-parentheses -Wno-format-truncation -include malloc.h -Isrc $(EXTRA)
LIBS = -lz -lpspgu -lpspge -lpspdisplay -lpspctrl
BUILD_PRX = 1
PSP_LARGE_MEMORY = 0
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Kumpulan Hadis
PSP_EBOOT_ICON = media/ICON0.PNG
PSP_EBOOT_PIC1 = media/PIC1.PNG
PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
