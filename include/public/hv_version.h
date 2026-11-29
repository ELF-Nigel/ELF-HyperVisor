#pragma once
#define HV_VERSION "0.1.0-alpha.2"
#ifndef HV_BUILD_REVISION
#define HV_BUILD_REVISION unknown
#endif
#define HV_STRINGIFY_INNER(value) #value
#define HV_STRINGIFY(value) HV_STRINGIFY_INNER(value)
#define HV_BUILD_SHA HV_STRINGIFY(HV_BUILD_REVISION)
