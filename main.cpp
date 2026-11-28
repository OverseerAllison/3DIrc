/**
 * @file            main.cpp
 * @brief           Initializes and prepares the console for use as an IRC client.
 *
 * 3DIrc enables the use of a Nintendo 3DS (modified to enable homebrew) to be capable of acting
 * as a standalone Internet Relay Chat (IRC) client.
 *
 * @author          Allison Gibson
 * @date            2025-11-27
 * @copyright       Copyright (c) 2026 Ethan Gibson, progressionally known as Allison Gibson. All rights reserved.
 */

#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <3ds.h>
#include <cstdlib>
#include <cstring>

struct irc_state{
    uint8_t state;
    uint8_t selection;
    bool    needsScreenRefresh;
    char*   timeString;
    u8      batteryPercent;
};

void setTimeString(struct irc_state* state);

void mainMenuHandler(struct irc_state* state, u32 kDown);
void informationHandler(struct irc_state* state, u32 kDown);

// direction detection
static inline bool isDown(u32 kDown) { return (kDown & KEY_DDOWN) || (kDown & KEY_CPAD_DOWN); }
static inline bool isUp(u32 kDown) { return (kDown & KEY_UP) || (kDown & KEY_CPAD_UP); }
static inline bool isLeft(u32 kDown) { return (kDown & KEY_LEFT) || (kDown & KEY_CPAD_LEFT); }
static inline bool isRight(u32 kDown) { return (kDown & KEY_RIGHT) || (kDown & KEY_CPAD_RIGHT); }

int main() {
    // Initialize everything
    gfxInitDefault();
    consoleInit(GFX_TOP, NULL);
    mcuHwcInit();

    // Initialize a bunch of stuff using allocations
    struct irc_state* current_state;
    current_state = (struct irc_state*)malloc(sizeof(struct irc_state));
    if (!current_state) {
        mcuHwcExit();
        gfxExit();
        return 1;
    }
    current_state->state = 0;
    current_state->selection = 0;
    current_state->needsScreenRefresh = true;
    current_state->batteryPercent = 0;
    current_state->timeString = (char*)malloc(7 * sizeof(char));
    if (!current_state->timeString) {
        free(current_state);
        mcuHwcExit();
        gfxExit();
        return 1;
    }

    char    oldTime[6];
    MCUHWC_GetBatteryLevel(&(current_state->batteryPercent));

    while (aptMainLoop()) {
        hidScanInput();

        // Get input, fallback for pressing start to exit application.
        u32 kDown = hidKeysDown();
        if ((kDown & KEY_START) || current_state->state == 99)
            break;

        // Get time & battery
        setTimeString(current_state);
        u8 currentBattery;
        MCUHWC_GetBatteryLevel(&currentBattery);

        // Refresh the screen if the time has changed
        if (strcmp(oldTime, current_state->timeString) != 0) {
            current_state->needsScreenRefresh = true;
            snprintf(oldTime, 6 * sizeof(char), "%s", current_state->timeString);
        }

        // Refresh the screen if the battery percentage has changed
        if (current_state->batteryPercent != currentBattery) {
            current_state->batteryPercent = currentBattery;
            current_state->needsScreenRefresh = true;
        }

        // Select screen based on state variable
        if (current_state->state == 0) {
            mainMenuHandler(current_state, kDown);
        }

        // Flush buffer and show da screen
        gfxFlushBuffers();
        gfxSwapBuffers();
    }

    // cleanup
    free(current_state->timeString);
    free(current_state);
    mcuHwcExit();
    gfxExit();
    return 0;
}

void mainMenuHandler(struct irc_state* state, u32 kDown) {
    char* items[] = {"New Connection", "Connection History", "Information", "Exit"};
    int num_items = sizeof(items)/sizeof(items[0]);

    if (state->needsScreenRefresh) {
        // clear console and reset state
        consoleClear();
        state->needsScreenRefresh = false;

        printf("%3u%%-----------------3D_Irc-----------------%s\n\n", state->batteryPercent, state->timeString);

        for (int i = 0; i < num_items; i++) {
            if (state->selection == i) {
                printf("\033[47m\033[30m%s\033[0m\n", items[i]);
            } else {
                printf("%s\n", items[i]);
            }
        }
    }

    if (kDown & KEY_A) {
        // Here we need to test the current selection
        if (state->selection == 0) {
            // New connection setup
            state->state = 1;
        } else if (state->selection == 1) {
            // Connection history page
            state->state = 2;
        } else if (state->selection == 2) {
            // Information page
            state->state = 3;
        } else if (state->selection == 3) {
            // Exit
            state->state = 99;
        }
        state->needsScreenRefresh = true;
    }

    if (isDown(kDown)) {
        state->selection = (state->selection + 1) % num_items;
        state->needsScreenRefresh = true;
    } else if (isUp(kDown)) {
        state->selection = (state->selection - 1 + num_items) % num_items;
        state->needsScreenRefresh = true;
    }

    if (kDown & KEY_B) {
        state->state = 99;
        return;
    }
}

void informationHandler(struct irc_state *state, u32 kDown) {
    if (state->needsScreenRefresh) {
        consoleClear();
        state->needsScreenRefresh = false;

        printf("----------");
    }

    if (kDown & KEY_B) {
        state->state = 0;
        state->needsScreenRefresh = true;
    }
}

void setTimeString(struct irc_state *state) {
    time_t unixTime = time(NULL);

    struct tm* timeStruct = localtime(&unixTime);

    char timeBuffer[6];
    strftime(timeBuffer, sizeof(timeBuffer), "%H:%M", timeStruct);
    snprintf(state->timeString, 7 * sizeof(char), "%s", timeBuffer);
}
