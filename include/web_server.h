#pragma once
#include <Arduino.h>
#include "config.h"
void webServerBegin(AppSettings *settings);
void webServerLoop();
void saveSettings();
void loadSettings(AppSettings &settings);
