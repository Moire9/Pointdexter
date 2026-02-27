// This file should be included after STDIO!

#ifndef POINTER_COMPILE_FLAGS_H
#define POINTER_COMPILE_FLAGS_H

// -DEBUG: Human-readable mode: not to be used with plotter
#ifdef EBUG_LOGS
#define DEBUG 1
#define LOG(...) printf(__VA_ARGS__)
#else
#define LOG(...)
#endif

// -DEGREES
#ifdef EGREES
#define DEGREE_MODE 1
#endif
// else radians

// -DO_FAST_CALIB
#ifdef O_FAST_CALIB
#define FAST_CALIB 1
#endif

// -DO_NO_CALIB
#ifdef O_NO_CALIB
#define SKIP_CALIB 1
#endif

// -DEBUG_LEDS
#ifdef EBUG_LEDS
#define DEBUG_LEDS 1
#endif

#endif //POINTER_COMPILE_FLAGS_H
