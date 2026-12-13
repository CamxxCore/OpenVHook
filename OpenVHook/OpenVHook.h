#pragma once

#define OPEN_V

// What every part of OpenVHook builds on. A header that only some of the code needs is included where it is used.
#include <windows.h>
#include <stdint.h>
#include <string>
#include <vector>

// How far a piece of startup has come; one that is Pending is tried again on the next update.
enum class StartupStatus { Pending, Done, Failed };
