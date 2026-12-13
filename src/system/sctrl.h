// ARK SystemControl user-mode API (see sctrl_stub.S).
// Prototypes and values from ARK-4 common/include/systemctrl.h,
// systemctrl_se.h and pspinit.h.
#ifndef SCTRL_H
#define SCTRL_H

#include <psptypes.h>

// Same layout as SceKernelLoadExecVSHParam in psploadexec_kernel.h
typedef struct {
    SceSize size;
    SceSize args;
    void *argp;
    const char *key;
    u32 opt[12];
} LoadExecParam;

int  sctrlKernelLoadExecVSHWithApitype(int apitype, const char *file, LoadExecParam *param);
void sctrlSESetUmdFile(char *file);
void sctrlSESetBootConfFileIndex(int index);
void sctrlSESetDiscType(int type);
int  sctrlKernelExitVSH(void *param);   // leave to the XMB (VSH) without a full restart

// Apitypes (pspinit.h)
#define APITYPE_UMDEMU_MS1 0x123    // ISO on Memory Stick
#define APITYPE_UMDEMU_EF1 0x125    // ISO on PSP Go internal storage
#define APITYPE_MS2        0x141    // homebrew on Memory Stick
#define APITYPE_EF2        0x152    // homebrew on PSP Go internal storage
#define APITYPE_POPS_MS    0x144    // PS1 game on Memory Stick
#define APITYPE_POPS_EF    0x155    // PS1 game on PSP Go internal storage

#define MODE_UMD           0        // boot config for PSN games (arkMenu PSN_DRIVER)
#define MODE_INFERNO       3        // ISO driver (systemctrl_se.h)
#define MODE_VSHUMD        4        // XMB with an ISO in the virtual UMD drive
#define DISC_TYPE_GAME     0x10
#define DISC_TYPE_VIDEO    0x20     // PSP_UMD_TYPE_VIDEO (pspumd.h)
#define UMD_EBOOT_BIN      "disc0:/PSP_GAME/SYSDIR/EBOOT.BIN"

#endif
