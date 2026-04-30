#include "AsyncLoader.h"
#include <iostream>
#include <chrono>
#include <thread>

AsyncLoader::AsyncLoader() {
    state = LoadState::IDLE;
    cancelled = false;
    lastResult = {false, "", 0, 0};
}

AsyncLoader::~AsyncLoader() {
    if (currentTask.valid()) {
        currentTask.wait();
    }
}

void AsyncLoader::StartLoad(const std::string& resourceName) {
    if (state != LoadState::IDLE) {
        std::cout << "已有加载任务在进行中" << std::endl;
        return;
    }
    
    cancelled = false;
    state = LoadState::LOADING;
    std::cout << "开始异步加载: " << resourceName << std::endl;
    
    currentTask = std::async(std::launch::async, [this, resourceName]() -> LoadResult {
        for (int i = 0; i <= 15; i++) {
            if (cancelled.load()) {
                return LoadResult{false, "加载取消: " + resourceName, 0, 0};
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        
        LoadResult result;
        result.success = true;
        result.message = "加载完成: " + resourceName;
        result.textureId = 12345;
        result.duration = 1.5f;
        
        return result;
    });
}

bool AsyncLoader::IsLoading() {
    return state == LoadState::LOADING;
}

bool AsyncLoader::IsDone() {
    return state == LoadState::DONE;
}

bool AsyncLoader::IsIdle() {
    return state == LoadState::IDLE;
}

LoadResult AsyncLoader::GetResult() {
    std::lock_guard<std::mutex> lock(resultMutex);
    LoadResult result = lastResult;
    lastResult = {false, "", 0, 0};
    state = LoadState::IDLE;
    cancelled = false;
    return result;
}

void AsyncLoader::CancelLoad() {
    cancelled = true;
}

void AsyncLoader::Update() {
    if (state == LoadState::LOADING && currentTask.valid()) {
        if (currentTask.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            LoadResult result = currentTask.get();
            {
                std::lock_guard<std::mutex> lock(resultMutex);
                lastResult = result;
            }
            state = LoadState::DONE;
            std::cout << "异步加载完成: " << result.message << std::endl;
        }
    }
}

LoadState AsyncLoader::GetState() {
    return state.load();
}
