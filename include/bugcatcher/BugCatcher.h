#pragma once

// Umbrella header of the portable core. Platform adapters are included separately:
//   <bugcatcher/arduino/ArduinoHttpTransport.h>  (ESP32, Arduino framework)
//   <bugcatcher/curl/CurlHttpTransport.h>        (desktop, CMake target bugcatcher::curl)

#include <bugcatcher/HttpTransport.h>
#include <bugcatcher/Level.h>
#include <bugcatcher/Limits.h>
#include <bugcatcher/Report.h>
#include <bugcatcher/Reporter.h>
