#include "PerformanceTest.h"
#include <iostream>
#include <chrono>

// 实现 PerformanceTest
PerformanceTest::PerformanceTest() {
    totalTime = 0;
    frameCount = 0;
    lastFrameTime = GetTime();
    lastFrameTimeMs = 0;
    lastReportTime = lastFrameTime;

    logFile.open("performance_log.csv");
    if (logFile.is_open()) {
        logFile << "Frame,FrameTime(ms),AverageTime(ms),FPS" << std::endl;
    }
}

PerformanceTest::~PerformanceTest() {
    if (logFile.is_open()) logFile.close();
}

void PerformanceTest::BeginFrame() {
    lastFrameTime = GetTime();
}

void PerformanceTest::EndFrame() {
    double currentTime = GetTime();
    double frameTime = (currentTime - lastFrameTime) * 1000.0;
    frameTimes.push_back(frameTime);
    totalTime += frameTime;
    frameCount++;

    if (logFile.is_open()) {
        double avgTime = totalTime / frameCount;
        logFile << frameCount << "," << frameTime << "," << avgTime << "," << 1000.0 / avgTime << std::endl;
    }

    lastFrameTimeMs = frameTime;

    if (currentTime - lastReportTime >= 1.0) {
        lastReportTime = currentTime;
        double avgTime = totalTime / frameCount;
        std::cout << "[性能] 帧数: " << frameCount << ", 平均帧耗时: " << avgTime << " ms (" << 1000.0 / avgTime << " FPS)" << std::endl;
    }
}

void PerformanceTest::PrintFinalReport() {
    if (frameTimes.empty()) return;
    double sum = 0, minTime = 1e9, maxTime = 0;
    for (double t : frameTimes) {
        sum += t;
        if (t < minTime) minTime = t;
        if (t > maxTime) maxTime = t;
    }
    double avgTime = sum / frameTimes.size();

    std::cout << "\n========== 性能报告 ==========" << std::endl;
    std::cout << "测试帧数: " << frameTimes.size() << std::endl;
    std::cout << "平均帧耗时: " << avgTime << " ms" << std::endl;
    std::cout << "平均 FPS: " << 1000.0 / avgTime << std::endl;
    std::cout << "最小帧耗时: " << minTime << " ms" << std::endl;
    std::cout << "最大帧耗时: " << maxTime << " ms" << std::endl;
    std::cout << "===============================" << std::endl;
    std::cout << "详细数据已保存到 performance_log.csv" << std::endl;
}

double PerformanceTest::GetAverageFrameTime() {
    if (frameCount == 0) return 0;
    return totalTime / frameCount;
}

double PerformanceTest::GetFPS() {
    if (frameCount == 0 || lastFrameTimeMs <= 0) return 0;
    return 1000.0 / lastFrameTimeMs;
}

double PerformanceTest::GetLastFrameTime() {
    return lastFrameTimeMs;
}

// 全局性能测试对象
PerformanceTest perfTest;