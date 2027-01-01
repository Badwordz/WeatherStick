// WeatherStick - Wi-Fi, weather data, setup page and the voice
#pragma once
#include "data.h"

// net.cpp
extern volatile bool onUsb;                 // set by the main loop
extern volatile bool updateFailed;
extern volatile bool newData;
extern const char* volatile netStatus;      // shown while there is no weather data yet
extern volatile bool portalActive;
void netStart();                            // starts the task on core 0
bool netUp();
bool clockOk();
bool httpGet(const String& url, uint8_t* buf, size_t max, size_t& len);

// portal.cpp
#define AP_NAME   "WeatherStick-Setup"
#define HOST_NAME "weatherstick"
void cfgLoad();
void cfgSave();
void portalBegin();                         // own network with the setup page
void portalLoop();                          // also serves http://weatherstick.local during normal use

// speech.cpp
void  speechToggle();                       // start, or stop when already reading
void  speechLoop();                         // on the main core
bool  speechWanted();
void  speechFetch();                        // on the network task
uint8_t speechState();                      // Speak
int   speechPage();                         // page that belongs to the current sentence, -1 = none
float speechLevel();
const char* speechError();                  // once, after a failure
bool  speechQuiet();                        // nothing running and no memory in use
