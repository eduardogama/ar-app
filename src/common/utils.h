#include <thread>

#include "defs.h"


uint32_t periodUs;
uint32_t lastTs, exePeriod;

void setFrequency(int targetFrequency) {
    if (targetFrequency == 0) {
        periodUs = 5000;
    } else { 
        periodUs = (uint32_t)(1000000/targetFrequency);
    }

    lastTs = getTsUs();
}

void adjust() {
    exePeriod = getTsUs() - lastTs;
    if (exePeriod < periodUs) {
        std::this_thread::sleep_for(std::chrono::microseconds(periodUs - exePeriod));
    }
    lastTs = getTsUs();
}
