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

struct irc_connection {
    char    name[32];
    char    ip[46];
    int     port;
    bool    doSave;
};

struct irc_state{
    uint8_t state; // 0 = main menu, 1 = new server, 2 = history, 3 = information, ..., 99 = exit on next vblank
    uint8_t selection;
    bool    needsScreenRefresh;
    char*   timeString;
    u8      batteryPercent;
    irc_connection* conInfo;
};

void setTimeString(struct irc_state* state);

void mainMenuHandler(struct irc_state* state, u32 kDown);
void newConnectionHandler(struct irc_state* state, u32 kDown);
void informationHandler(struct irc_state* state, u32 kDown);

bool getUserInput(const char* prompt, char *buffer, size_t bufferSize, const char* leftOption, const char* rightOption);
bool getUserInputInteger(const char* prompt, int* integer, const char* leftOption, const char* rightOption);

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
    current_state = (struct irc_state*)calloc(1, sizeof(struct irc_state));
    if (!current_state) {
        mcuHwcExit();
        gfxExit();
        return 1;
    }
    current_state->state = 0;
    current_state->selection = 0;
    current_state->needsScreenRefresh = true;
    current_state->batteryPercent = 0;
    current_state->timeString = (char*)calloc(1, 7 * sizeof(char));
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
        } else if (current_state->state == 1) {
            newConnectionHandler(current_state, kDown);
        } else if (current_state->state == 2) {
            current_state->state = 0;
        } else if (current_state->state == 3) {
            informationHandler(current_state, kDown);
        }

        // Flush buffer and show da screen
        gfxFlushBuffers();
        gfxSwapBuffers();
    }

    // cleanup
    if (current_state->conInfo != NULL)
        free(current_state->conInfo);
    if (current_state->timeString != NULL)
        free(current_state->timeString);
    if (current_state != NULL)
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

            // setup a new connection
            if (state->conInfo == NULL) {
                state->conInfo = (struct irc_connection*)calloc(1, sizeof(struct irc_connection));
                if (state->conInfo == NULL) {
                    state->state = 0;
                    state->needsScreenRefresh = true;
                    // Panic back to the main-menu
                    // TODO: Error screen using state and selection possibly?
                    return;
                }
                state->conInfo->doSave = false;
                state->conInfo->port = 6667;
            }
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
        state->selection = 0;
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

void newConnectionHandler(struct irc_state* state, u32 kDown) {
    char* items[] = {"Server Name:", "Server IP:", "Server Port:", "Save Connection:", "[CONNECT]"};
    int num_items = sizeof(items) / sizeof(items[0]);

    if (state->needsScreenRefresh) {
        // clear console and reset state
        consoleClear();
        state->needsScreenRefresh = false;

        printf("%3u%%-----------------3D_Irc-----------------%s\n\n", state->batteryPercent, state->timeString);

        for (int i = 0; i < num_items; i++) {
            char line[64];
            snprintf(line, sizeof(line), "%s", items[i]);
            if (strcmp(items[i],"Save Connection:") == 0)
                snprintf(line + strlen(line), sizeof(line) - strlen(line), " %s", state->conInfo->doSave ? "true" : "false");
            else if (strcmp(items[i],"Server Name:") == 0)
                snprintf(line + strlen(line), sizeof(line) - strlen(line), " %s", strcmp(state->conInfo->name, "") == 0 ? "Unnamed" : state->conInfo->name);
            else if (strcmp(items[i],"Server IP:") == 0)
                snprintf(line + strlen(line), sizeof(line) - strlen(line), " %s", strcmp(state->conInfo->ip, "") == 0 ? "Not Provided" : state->conInfo->ip);
            else if (strcmp(items[i],"Server Port:") == 0)
                snprintf(line + strlen(line), sizeof(line) - strlen(line), " %d", state->conInfo->port);

            if (state->selection == i) {
                printf("\033[47m\033[30m%s\033[0m\n", line);
            } else {
                printf("%s\n", line);
            }
        }

        printf("\n\nPress A to edit an option.\nPress B to return to Main Menu");
    }

    // Allow return to main-menu
    if (kDown & KEY_B) {
        state->state = 0;
        state->selection = 0;
        state->needsScreenRefresh = true;

        free(state->conInfo);
        state->conInfo = NULL;

        return;
    }

    // Selection making
    if (isDown(kDown)) {
        state->selection = (state->selection + 1) % num_items;
        state->needsScreenRefresh = true;
    } else if (isUp(kDown)) {
        state->selection = (state->selection - 1 + num_items) % num_items;
        state->needsScreenRefresh = true;
    }

    // TODO: editing options and connecting
    if (kDown & KEY_A) {
        if (state->selection == 3) {
            state->conInfo->doSave = ! state->conInfo->doSave;
        } else if (state->selection == 0) {
            // Get server name
            getUserInput("Enter Server Name", state->conInfo->name, sizeof(state->conInfo->name), "Cancel", "Submit");
        } else if (state->selection == 1) {
            getUserInput("Enter Server IP", state->conInfo->ip, sizeof(state->conInfo->ip), "Cancel", "Submit");
        } else if (state->selection == 2) {
            getUserInputInteger("Enter Server Port", &(state->conInfo->port), "Cancel", "Submit");
        }
        state->needsScreenRefresh = true;
    }
}

void informationHandler(struct irc_state *state, u32 kDown) {
    if (state->needsScreenRefresh) {
        consoleClear();
        state->needsScreenRefresh = false;
        printf("%3u%%-----------------3D_Irc-----------------%s\n\n", state->batteryPercent, state->timeString);

        printf("3D_IRC is a 3DS native IRC chat client.\nIt remembers your last 10 servers you have connected to in order to quickly permit you to reconnect to them.\nBattery percentage is displayed in the upper-left corner. Time in the upper-right.\nCreated by Allison Gibson (OverseerAllison).\n\nPress B to return to the menu.");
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

bool getUserInput(const char* prompt, char *buffer, size_t bufferSize, const char* leftOption, const char* rightOption) {
    SwkbdState swkbd;
    SwkbdButton button;

    // clear the buffer
    memset(buffer, 0, bufferSize);

    // Initialize the keyboard
    swkbdInit(&swkbd, SWKBD_TYPE_NORMAL, 2, -1);

    // Set texts
    swkbdSetHintText(&swkbd, prompt);
    swkbdSetButton(&swkbd, SWKBD_BUTTON_LEFT, leftOption, false);
    swkbdSetButton(&swkbd, SWKBD_BUTTON_RIGHT, rightOption, true);

    SwkbdButton result = swkbdInputText(&swkbd, buffer, bufferSize);

    if (result == SWKBD_BUTTON_RIGHT) {
        return true;
    }

    return false;
}

bool getUserInputInteger(const char* prompt, int* integer, const char* leftOption, const char* rightOption) {
    SwkbdState swkbd;
    char buffer[10] = {0};

    swkbdInit(&swkbd, SWKBD_TYPE_NUMPAD, 2, -1);

    swkbdSetHintText(&swkbd, prompt);
    swkbdSetButton(&swkbd, SWKBD_BUTTON_LEFT, leftOption, false);
    swkbdSetButton(&swkbd, SWKBD_BUTTON_RIGHT, rightOption, true);

    SwkbdButton result = swkbdInputText(&swkbd, buffer, 10);

    if (result != SWKBD_BUTTON_RIGHT) {
        return false;
    }

    char *end;
    long value = strtol(buffer, &end, 10);

    // validate
    if (end == buffer || *end != '\0')
        return false;

    if (value < 1 || value > 65535)
        return false;

    *integer = (int)value;
    return true;
}