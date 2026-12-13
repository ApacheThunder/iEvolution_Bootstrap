/*-----------------------------------------------------------------
 Copyright (C) 2005 - 2013
	Michael "Chishm" Chisholm
	Dave "WinterMute" Murphy
	Claudio "sverx"

 This program is free software; you can redistribute it and/or
 modify it under the terms of the GNU General Public License
 as published by the Free Software Foundation; either version 2
 of the License, or (at your option) any later version.

 This program is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 GNU General Public License for more details.

 You should have received a copy of the GNU General Public License
 along with this program; if not, write to the Free Software
 Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.

------------------------------------------------------------------*/
#include <nds.h>
#include <nds/fifocommon.h>
#include <nds/fifomessages.h>
#include <nds/arm9/dldi.h>
#include <stdio.h>
#include <fat.h>
#include <sys/stat.h>
#include <limits.h>

#include <string.h>
#include <unistd.h>

#include "args.h"
#include "file_browse.h"
#include "font.h"
#include "hbmenu_consolebg.h"

#include "tonccpy.h"
#include "iconTitle.h"
#include "nds_loader_arm9.h"
#include "skin.h"
#include "nrio_detect.h"

using namespace std;

#define FlashBase_S98	0x09000000

static const char *GBAFramePaths[3] = {
	"/gbaframe.bmp",
	"/CycloDS/gbaframe.bmp"
	"/GBA_SIGN/gbaframe.bmp",
};

volatile int err = 0;
volatile bool GUIINIT = false;
volatile bool gbaGuiEnabled = false;


const char *argarray[] = { "fat:/BOOT.NDS" };

void InitGUI (void) {
	if (GUIINIT)return;
	GUIINIT = true;
	iconTitleInit();
	videoSetModeSub(MODE_4_2D);
	vramSetBankC(VRAM_C_SUB_BG);
	int bgSub = bgInitSub(3, BgType_Bmp8, BgSize_B8_256x256, 1, 0);
	PrintConsole *console = consoleInit(0, 0, BgType_Text4bpp, BgSize_T_256x256, 4, 6, false, false);
	dmaCopy(hbmenu_consolebgBitmap, bgGetGfxPtr(bgSub), 256*256);
	ConsoleFont font;
	font.gfx = (u16*)fontTiles;
	font.pal = (u16*)fontPal;
	font.numChars = 95;
	font.numColors = (fontPalLen / 2);
	font.bpp = 4;
	font.asciiOffset = 32;
	font.convertSingleColor = true;
	consoleSetFont(console, &font);
	dmaCopy(hbmenu_consolebgPal, BG_PALETTE_SUB, 256*2);
	BG_PALETTE_SUB[255] = RGB15(31,31,31);
	keysSetRepeat(25,5);
	consoleSetWindow(console, 1, 1, 30, 22);
}

void InitGUIForGBA() {
	if (gbaGuiEnabled)return;
	gbaGuiEnabled = true;
	GUIINIT = false;
	videoSetMode(MODE_5_2D | DISPLAY_BG3_ACTIVE);
	videoSetModeSub(MODE_5_2D | DISPLAY_BG3_ACTIVE);
	vramSetBankA(VRAM_A_MAIN_BG_0x06000000);
	vramSetBankB(VRAM_B_MAIN_BG_0x06020000);
	vramSetBankC(VRAM_C_SUB_BG_0x06200000);
	vramSetBankD(VRAM_D_LCD);
	// for the main screen
	REG_BG3CNT = BG_BMP16_256x256 | BG_BMP_BASE(0) | BG_WRAP_OFF;
	REG_BG3PA = 1 << 8; //scale x
	REG_BG3PB = 0; //rotation x
	REG_BG3PC = 0; //rotation y
	REG_BG3PD = 1 << 8; //scale y
	REG_BG3X = 0; //translation x
	REG_BG3Y = 0; //translation y*/
	toncset((void*)BG_BMP_RAM(0),0,0x18000);
	toncset((void*)BG_BMP_RAM(8),0,0x18000);
	swiWaitForVBlank();
}


// Detection for EZFlash Omega. 
u16 Read_S98NOR_ID() {
	*((vu16*)(FlashBase_S98)) = 0xF0;	
	*((vu16*)(FlashBase_S98+0x555*2)) = 0xAA;
	*((vu16*)(FlashBase_S98+0x2AA*2)) = 0x55;
	*((vu16*)(FlashBase_S98+0x555*2)) = 0x90;
	return *((vu16*)(FlashBase_S98+0xE*2));
}

// For EZFlash. Omega Sets rom page to skip EZFlash logo on boot for a speedier boot process.
void SetKernelRomPage() {
	*(vu16*)0x09FE0000 = 0xD200;
	*(vu16*)0x08000000 = 0x1500;
	*(vu16*)0x08020000 = 0xD200;
	*(vu16*)0x08040000 = 0x1500;
	*(vu16*)0x09880000 = 0x8002; // Kernel section of NorFlash
	*(vu16*)0x09FC0000 = 0x1500;
}

void LoadGBAFrame() {
	InitGUIForGBA();
	for (uint i = 0; i < sizeof(GBAFramePaths); i++) {
		if ((access(GBAFramePaths[i], F_OK) == 0) && LoadSkin(3, GBAFramePaths[i]))return;
	}
}

void gbaMode() {
	sysSetCartOwner(true);
	
	swiWaitForVBlank();
	
	if (Read_S98NOR_ID() == 0x223D)SetKernelRomPage();
	
	LoadGBAFrame();
	
	if(PersonalData->gbaScreen) { lcdMainOnBottom(); } else { lcdMainOnTop(); }
	
	sysSetCartOwner(false);
	fifoSendValue32(FIFO_USER_01, 1);
	REG_IME = 0;
	irqDisable(IRQ_VBLANK);
	while(1)swiWaitForVBlank();
} 


int exitProgram(void) {
	if (err != 0) {
		InitGUI();
		iprintf("Bootloader returned error %d\n", err);
	}
	while(1) {
		swiWaitForVBlank();
		scanKeys();
		if (!keysHeld())break;
	}
	for (int i = 0; i < 30; i++)swiWaitForVBlank();
	while(1) {
		swiWaitForVBlank();
		scanKeys();
		if (keysHeld())break;
	}
	systemShutDown();
	return 0;
}

int FileBrowser() {
	InitGUI();
	consoleClear();

	while(1) {
		swiWaitForVBlank();
		scanKeys();
		if (!keysHeld())break;
	}

	vector<string> extensionList = argsGetExtensionList();
	
	while(1) {
		string filename = browseForFile(extensionList);
		// Construct a command line
		vector<string> argarray;
		if (!argsFillArray(filename, argarray)) {
			printf("Invalid NDS or arg file selected\n");
		} else {
			iprintf("Running %s with %d parameters\n", argarray[0].c_str(), argarray.size());
			// Make a copy of argarray using C strings, for the sake of runNdsFile
			vector<const char*> c_args;
			for (const auto& arg: argarray)c_args.push_back(arg.c_str());
			// Try to run the NDS file with the given arguments
			int err = runNdsFile(c_args[0], c_args.size(), &c_args[0]);
			iprintf("Start failed. Error %i\n", err);
		}
		argarray.clear();
	}
	return 0;
}

int main(int argc, char *argv[]) {
	
	defaultExceptionHandler();
	
	if (!fatMountSimple("fat", dldiGetInternal())) {
		InitGUI();
		consoleClear();
		printf ("\n\n\n\n\n\n\n\n\n\n        FAT INIT FAILED!\n");
		return exitProgram();
	}
		
	if (access("fat:/", F_OK) == 0) {
		chdir("fat:/");
	} else {
		consoleClear();
		printf ("\n\n\n\n\n\n\n\n\n\n     Root Folder Not Found!\n");
		return exitProgram();
	}
	
	scanKeys();
	swiWaitForVBlank();
	u32 KeysDown = keysDown();
	switch (KeysDown) {		
		case KEY_X: { 
			if (!isDSiMode()) {
				gbaMode();
				return exitProgram();
			}
		} break;
		case KEY_B: {
			err = FileBrowser(); 
			return exitProgram();
		} break;
		case 0: {
			if (!isDSiMode()) {
				if (access("fat:/nrioUSB.nds", F_OK) == 0) {
					nrio_usb_type_t usb = nrio_usb_detect();
					if (usb.board_type != 0) {
						argarray[0] = "fat:/nrioUSB.nds";
						err = runNdsFile("fat:/nrioUSB.nds", 0, NULL); 
						return exitProgram();
					}
				}
			}
			if(access("fat:/BOOT.NDS", F_OK) == 0) {
				argarray[0] = "fat:/BOOT.NDS";
				err = runNdsFile("fat:/BOOT.NDS", 0, NULL);
				return exitProgram();
			}
		}
		default: {
			err = FileBrowser();
			return exitProgram();
		} break;
	}
	
	err = FileBrowser();
	return exitProgram();
}

