#include <nds.h>
#include <maxmod7.h>

volatile bool switchedMode = false;
volatile bool exitflag = false;

// libnds messed up the original SWI bios call ASM.
// They used r0 instead of r2. This reimplementation fixes that issue for now.
extern void swiSwitchToGBAModeFixed();

void powerButtonCB() { exitflag = true; }

// extern bool __dsimode;


void gbaMode() {
	vu32	vr;

	REG_IME = IME_DISABLE;
	for(vr = 0; vr < 0x1000; vr++);	// Wait ARM9
	
	// writePowerManagement(PM_BACKLIGHT_LEVEL, (backlightLevel & 0x03));
	
	if (PersonalData->gbaScreen) {
		writePowerManagement(PM_CONTROL_REG, PM_BACKLIGHT_BOTTOM | PM_SOUND_AMP);
	} else {
		writePowerManagement(PM_CONTROL_REG, PM_BACKLIGHT_TOP | PM_SOUND_AMP);
	}
	swiSwitchToGBAModeFixed();
	while(1);
}

void fifoCheckHandler() {
	if (!switchedMode) {
		if (fifoCheckValue32(FIFO_USER_01)) {
			switchedMode = true;
			gbaMode();
		}
	}
}

void VblankHandler() { fifoCheckHandler(); }
void VcountHandler() { inputGetAndSend(); }

int main(void) {
	
	// __dsimode = false;
	
	readUserSettings();
	ledBlink(0);
	
	irqInit();
	
	initClockIRQ();
	fifoInit();
	touchInit();
	
	mmInstall(FIFO_MAXMOD);
	
	SetYtrigger(80);
	
	installSoundFIFO();
	installSystemFIFO();
	
	
	irqSet(IRQ_VCOUNT, VcountHandler);
	irqSet(IRQ_VBLANK, VblankHandler);
	
	irqEnable(IRQ_VBLANK | IRQ_VCOUNT);
	
	setPowerButtonCB(powerButtonCB);
	
	if (isDSiMode()) {
		i2cWriteRegister(0x4A, 0x12, 0x00);	// Press power-button for auto-reset
		i2cWriteRegister(0x4A, 0x70, 0x01);	// Bootflag = Warmboot/SkipHealthSafety
	} else {
		writePowerManagement(PM_BACKLIGHT_LEVEL, (PersonalData->defaultBrightness & 0x03));
	}
	
	while(1)swiWaitForVBlank();
	return 0;
}

