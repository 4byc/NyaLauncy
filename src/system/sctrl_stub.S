	.set noreorder

#include "pspstub.s"

	# User-mode exports from ARK CFW's SystemControl.
	# NIDs from ARK-4 libs/SystemCtrlForUser/SystemCtrlForUser.S
	STUB_START "SystemCtrlForUser",0x40090000,0x00040005
	STUB_FUNC  0x2D10FB28,sctrlKernelLoadExecVSHWithApitype
	STUB_FUNC  0x5A35C948,sctrlSESetUmdFile
	STUB_FUNC  0xBC939DC1,sctrlSESetBootConfFileIndex
	STUB_FUNC  0x31C6160D,sctrlSESetDiscType
	STUB_FUNC  0x2794CCF4,sctrlKernelExitVSH
	STUB_END
