/*
	Circle Pad Pro example based on examples provided in libctru,
	and using source code from Red Viper written by Skyfloogle.
*/

#include<3ds.h>
#include<stdio.h>
#include<stdlib.h>
#include<stdbool.h>

#include "cpp.h" //for cpp services
#include "extrapad.h" //for applet extrapad

void printButtonState(int row, const char *name, u32 key, u32 held, u32 down, u32 up)
{
	printf("\x1b[%d;1H%-12s | %s | %s | %s |", row, name, (down & key) ? "down" : "    ", (held & key) ? "held" : "    ", (up & key) ? "up" : "  ");
}

int main(int argc, char **argv){
	// Initialize services
	gfxInitDefault(); // gfx

	//Initialize console on top screen. Using NULL as the second argument tells the console library to use the internal console structure as current one
	consoleInit(GFX_TOP, NULL);

	aptInit();        // applets
	// if(R_FAILED(aptInit())) hang("Error: aptInit()"); //better but not necessary

	hidInit();    // input
	// if(R_FAILED(hidInit())) hang("Error: hidInit()"); //better but not necessary

	bool cppToggle = false;
	bool cppConnected = cppGetConnected(); //=false
	const char *cppSearch[] = {"unactive","active  "};
	const char *cppConnection[] = {"not connected","connected    "};
	const char *cppBatteryStatus[] = {"Low(0) ", "Good(1)" };

	bool new3ds = false;
	APT_CheckNew3DS(&new3ds);//test if the console is a new 3ds

	printf("\x1b[2;1HPress Start to exit.");
	printf("\x1b[4;1Hpress X to toggle the Circle Pad Pro: %s",cppSearch[cppToggle]);
	printf("\x1b[5;1HCircle Pad Pro status: %s",cppConnection[cppConnected]);
	//printf("\x1b[6;1HCircle Pad Pro battery:    ");

	printf("\x1b[7;1Hpress A to calibrate the Circle Pad Pro");

	while(aptMainLoop()) {
		hidScanInput();

		//hidKeysHeld returns information about which buttons have are held down in this frame
		u32 kHeld, kHeldHid = kHeld = hidKeysHeld();// Declare kHeld and kHeldHid (which will be useful later), initialized with hidKeysHeld().
		if(kHeld & KEY_START) break;
		
		//hidKeysDown returns information about which buttons have been just pressed (and they weren't in the previous frame)
		u32 kDownHid = hidKeysDown();

		//hidKeysUp returns information about which buttons have been just released
		u32 kUpHid = hidKeysUp();

		u32 kHeldCpp = 0, kDownCpp = 0, kUpCpp = 0;
		u32 kDown = 0, kUp = 0;

		circlePosition leftCirclePad;
		circlePosition rightCirclePad; //CPP or C-Stick

		//Read the Circle Pad position (see "reads-controls" from libctru's examples)
		hidCircleRead(&leftCirclePad);

		if (kDownHid & KEY_A){ // run the applet program for the calibration of cpp. It doesn't work with the cstick yet.
			if(new3ds){
				irrstExit(); //Exit irrst service before launching calibration applet. This is important if using new3ds, otherwise C-Stick wont be detected.
				extraPadLaunch(NULL); //C-Stick isn't calibrated with this applet, It is calibrated automatically by the system.
				irrstInit();
			}
			else{
				if (cppToggle) cppExit(); //warning this is important (if using cpp) otherwise the applet will crash
				extraPadConf conf;
				extraPadInit(&conf);
				extraPadLaunch(&conf);
				if (cppToggle) cppInit();
			}
		}
		if(!new3ds){
			cppScanInput();

			kHeldCpp = cppKeysHeld();
			kDownCpp = cppKeysDown();
			kUpCpp   = cppKeysUp();

			//Read the Circle Pad Pro(old3ds) position
			cppCircleRead(&rightCirclePad);

			if (kDownHid & KEY_X){
				cppToggle = !cppToggle;
				cppToggle ? cppInit() : cppExit(); //initialise or exit circle pad pro connection service
				printf("\x1b[4;1Hpress X to toggle the Circle Pad Pro: %s",cppSearch[cppToggle]);
			}
			cppConnected = cppGetConnected();
			printf("\x1b[5;1HCircle Pad Pro status: %s",cppConnection[cppConnected]);

			// TODO: Determine how the Circle Pad Pro battery level is encoded.
			// The meaning of bits 0-4 in the IR response is still uncertain.
			// There is a simplified battery status (0 = low, 1 = good),
			// but the exact mapping between the raw IR data and this status is unknown.
			// if(cppConnected){
			// 	printf("\x1b[6;1HCircle Pad Pro battery: %s", cppBatteryStatus[cppBatteryLevel()]);
			// }
			// else printf("\x1b[6;1HCircle Pad Pro battery:       ");
		}
		else{
			//Read the cstick(new3ds) position
			hidCstickRead(&rightCirclePad);
		}

		// Since there are two R buttons (CPP and 3DS), we don't want to trigger duplicate DOWN or UP events when both buttons are pressed or released.
		kDown |= kDownCpp & ~kHeldHid; // Add CPP DOWN only if the R button is not already held on HID.
		kDown |= kDownHid & ~kHeldCpp; // Add HID DOWN only if the R button is not already held on CPP.
		kDown |= kDownCpp & kDownHid;  // Keep DOWN if both R buttons are pressed simultaneously.
		kUp   |= kUpCpp & ~kHeldHid; // Add CPP UP only if the R button is not already held on HID.
		kUp   |= kUpHid & ~kHeldCpp; // Add HID UP only if the R button is not already held on CPP.
		kUp   |= kUpCpp & kUpHid;    // Keep UP if both R buttons are released simultaneously.
		kHeld |= kHeldCpp; //binary or, to add input from Circle Pad Pro
		
		printf("\x1b[10;1HLeft  Circle Pad position: x: %+04d  y: %+04d",leftCirclePad.dx, leftCirclePad.dy);
		printf("\x1b[11;1HRight Circle Pad position: x: %+04d  y: %+04d",rightCirclePad.dx, rightCirclePad.dy);

		printf("\x1b[14;1HKEY          | down | held | up |");
		printf("\x1b[15;1H-------------|------|------|----|");

		printButtonState(16, "CPAD_UP",      KEY_CPAD_UP,      kHeld, kDown, kUp); // = Left Stick Up
		printButtonState(17, "CPAD_RIGHT",   KEY_CPAD_RIGHT,   kHeld, kDown, kUp); // = Left Stick Right
		printButtonState(18, "CPAD_DOWN",    KEY_CPAD_DOWN,    kHeld, kDown, kUp); // = Left Stick Down
		printButtonState(19, "CPAD_LEFT",    KEY_CPAD_LEFT,    kHeld, kDown, kUp); // = Left Stick Left

		printf("\x1b[20;1H             |      |      |    |");

		printButtonState(21, "CSTICK_UP",    KEY_CSTICK_UP,    kHeld, kDown, kUp); // = Right Stick Up
		printButtonState(22, "CSTICK_RIGHT", KEY_CSTICK_RIGHT, kHeld, kDown, kUp); // = Right Stick Right
		printButtonState(23, "CSTICK_DOWN",  KEY_CSTICK_DOWN,  kHeld, kDown, kUp); // = Right Stick Down
		printButtonState(24, "CSTICK_LEFT",  KEY_CSTICK_LEFT,  kHeld, kDown, kUp); // = Right Stick Left

		printf("\x1b[25;1H             |      |      |    |");

		printButtonState(26, "ZR",           KEY_ZR,           kHeld, kDown, kUp);
		printButtonState(27, "ZL",			 KEY_ZL,           kHeld, kDown, kUp);
		printButtonState(28, "R",			 KEY_R,            kHeld, kDown, kUp);
		printButtonState(29, "R (3DS)",      KEY_R,            kHeldHid, kDownHid, kUpHid);
		printButtonState(30, "R (CPP)",      KEY_R,            kHeldCpp, kDownCpp, kUpCpp);

		// Flush and swap framebuffers
		gfxFlushBuffers();
		gfxSwapBuffers();

		//Wait for VBlank
		gspWaitForVBlank();
	}

	// Exit services
	if (cppToggle) cppExit();
	aptExit();
	hidExit();
	gfxExit();

	return 0;
}