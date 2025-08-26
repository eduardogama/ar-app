#ifndef TIMER_H
#define TIMER_H

#include <chrono>


using namespace std;
using namespace chrono;


class Timer { 
public:
    Timer()
        : startTime(high_resolution_clock::now()), 
        stopTime(high_resolution_clock::now()), 
        running(false)
    {}

    ~Timer()
    {}

    void Start()
    {
        startTime = high_resolution_clock::now();
        running = true;
    }

    void Stop()
    {
        stopTime = high_resolution_clock::now();
        running = false;
    }

    void Reset()
    {
        startTime = high_resolution_clock::now();
        stopTime = high_resolution_clock::now();
    }

    double GetElapsedTime()
    {
        if (running) {
            return duration_cast<chrono::duration<double>>(high_resolution_clock::now() - startTime).count();
        } else {
            return duration_cast<chrono::duration<double>>(stopTime - startTime).count();
        }
    }

private:
    time_point<high_resolution_clock> startTime;
    time_point<high_resolution_clock> stopTime;

    bool running;
};

class ScopedTimer {
public:
    explicit ScopedTimer(Timer& timer, const string& stageName = "") 
        : timer_(timer), stageName_(stageName) {
        timer_.Start();
    }
    ~ScopedTimer() {
        timer_.Stop();
        if (!stageName_.empty()) {
            std::cout << stageName_ << " took " << timer_.GetElapsedTime() << " seconds." << std::endl;
        }
    }

private:
    Timer& timer_;
    string stageName_;
};


#endif