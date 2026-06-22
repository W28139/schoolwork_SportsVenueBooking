#pragma once
#include <string>
#include <queue>
#include <mutex>
#include <atomic>
#include <condition_variable>
#include <memory>
#include <thread>
#include <functional>
#include "RedisConnection.h"
#include"RedisConnection.h"

class RedisConnectionPool {
public:
    static RedisConnectionPool* getInstance();

    // 外部获取连接的接口
    std::shared_ptr<RedisConnection> getConnection();

private:
    RedisConnectionPool();
    bool loadConfigFile();

    // 独立线程：负责生产新连接
    void produceConnectionTask();
    // 独立线程：负责扫描并回收超时的多余连接
    void scannerConnectionTask();

    std::string _ip;
    int _port;
    std::string _password;

    int _initSize;          // 初始连接数
    int _maxSize;           // 最大连接数
    int _maxIdleTime;       // 最大空闲时间
    int _connectionTimeout; // 获取连接的超时时间

    std::queue<RedisConnection*> _connectionQue;
    std::mutex _queueMutex;
    std::atomic_int _connectionCnt; // 记录当前已创建的连接总数
    std::condition_variable cv;
};