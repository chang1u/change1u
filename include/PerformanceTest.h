#ifndef PERFORMANCE_TEST_H
#define PERFORMANCE_TEST_H

#include "raylib.h"
#include <vector>
#include <fstream>

class PerformanceTest {
private:
    std::vector<double> frameTimes;
    double totalTime;
    int frameCount;
    double lastFrameTime;
    double lastFrameTimeMs;
    double lastReportTime;
    std::ofstream logFile;

public:
    PerformanceTest();
    ~PerformanceTest();

    void BeginFrame();
    void EndFrame();
    void PrintFinalReport();
    double GetAverageFrameTime();
    double GetFPS();
    double GetLastFrameTime();
};

extern PerformanceTest perfTest;

#endif // PERFORMANCE_TEST_H
