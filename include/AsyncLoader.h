#ifndef ASYNC_LOADER_H
#define ASYNC_LOADER_H

#include <future>
#include <atomic>
#include <mutex>
#include <functional>
#include <string>

// 加载状态
enum class LoadState {
    IDLE,       // 空闲
    LOADING,    // 加载中
    DONE        // 加载完成
};

// 加载结果
struct LoadResult {
    bool success;
    std::string message;
    int textureId;      // 模拟纹理ID
    float duration;     // 加载耗时
};

class AsyncLoader {
private:
    std::future<LoadResult> currentTask;
    std::atomic<LoadState> state;  // 原子变量，线程安全
    std::atomic<bool> cancelled;
    std::mutex resultMutex;
    LoadResult lastResult;
    
public:
    AsyncLoader();
    ~AsyncLoader();
    
    void CancelLoad();
    
    // 开始异步加载（模拟耗时操作）
    void StartLoad(const std::string& resourceName);
    
    // 检查加载是否完成
    bool IsLoading();
    bool IsDone();
    bool IsIdle();
    
    // 获取加载结果（会移动，只能调用一次）
    LoadResult GetResult();
    
    // 更新状态（每帧调用）
    void Update();
    
    // 获取当前状态（线程安全）
    LoadState GetState();
};

#endif
