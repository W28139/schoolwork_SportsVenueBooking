#include "RedisConnectionPool.h"
#include <fstream>
#include <iostream>

RedisConnectionPool* RedisConnectionPool::getInstance() {
    static RedisConnectionPool pool;
    return &pool;
}

// 从配置文件加载参数
bool RedisConnectionPool::loadConfigFile() {
    FILE* pf = fopen("redis.cnf", "r");
    if (pf == nullptr) {
        // 默认配置
        _ip = "127.0.0.1"; _port = 6379; _initSize = 10;
        _maxSize = 100; _maxIdleTime = 60; _connectionTimeout = 100;
        return false;
    }

    while (!feof(pf)) {
        char line[1024] = {0};
        fgets(line, 1024, pf);
        std::string str = line;
        int idx = str.find('=', 0);
        if (idx == -1) continue;

        int end = str.find('\n', idx);
        std::string key = str.substr(0, idx);
        std::string val = str.substr(idx + 1, end - idx - 1);

        if (key == "ip") _ip = val;
        else if (key == "port") _port = stoi(val);
        else if (key == "password") _password = val;
        else if (key == "initSize") _initSize = stoi(val);
        else if (key == "maxSize") _maxSize = stoi(val);
        else if (key == "maxIdleTime") _maxIdleTime = stoi(val);
        else if (key == "connectionTimeout") _connectionTimeout = stoi(val);
    }
    fclose(pf);
    return true;
}

RedisConnectionPool::RedisConnectionPool() {
    if (!loadConfigFile()) return;

    // 创建初始连接
    for (int i = 0; i < _initSize; ++i) {
        RedisConnection* p = new RedisConnection();
        if (p->connect(_ip, _port, _password)) {
            p->refreshAliveTime();
            _connectionQue.push(p);
            _connectionCnt++;
        }
    }

    // 启动生产者线程
    std::thread produce(std::bind(&RedisConnectionPool::produceConnectionTask, this));
    produce.detach();

    // 启动回收线程
    std::thread scanner(std::bind(&RedisConnectionPool::scannerConnectionTask, this));
    scanner.detach();
}

void RedisConnectionPool::produceConnectionTask() {
    for (;;) {
        std::unique_lock<std::mutex> lock(_queueMutex);
        while (!_connectionQue.empty()) {
            cv.wait(lock); // 队列不为空，生产者等待
        }

        // 连接数没达到上限，继续创建
        if (_connectionCnt < _maxSize) {
            RedisConnection* p = new RedisConnection();
            if (p->connect(_ip, _port, _password)) {
                p->refreshAliveTime();
                _connectionQue.push(p);
                _connectionCnt++;
            }
        }
        cv.notify_all(); // 通知消费者
    }
}

std::shared_ptr<RedisConnection> RedisConnectionPool::getConnection() {
    std::unique_lock<std::mutex> lock(_queueMutex);
    if (_connectionQue.empty()) {
        // 等待一段时间
        if (std::cv_status::timeout == cv.wait_for(lock, std::chrono::milliseconds(_connectionTimeout))) {
            if (_connectionQue.empty()) {
                return nullptr;
            }
        }
    }

    // 智能指针析构时，把连接归还队列而非释放
    std::shared_ptr<RedisConnection> sp(_connectionQue.front(), [&](RedisConnection* pcon) {
        std::unique_lock<std::mutex> lock(_queueMutex);
        pcon->refreshAliveTime();
        _connectionQue.push(pcon);
        cv.notify_all();
    });

    _connectionQue.pop();
    cv.notify_all(); // 消费后通知生产者（如果队列为空了）

    return sp;
}

void RedisConnectionPool::scannerConnectionTask() {
    for (;;) {
        std::this_thread::sleep_for(std::chrono::seconds(_maxIdleTime));

        std::unique_lock<std::mutex> lock(_queueMutex);
        while (_connectionCnt > _initSize) {
            RedisConnection* p = _connectionQue.front();
            if (p->getAliveTimeMs() >= (_maxIdleTime * 1000)) {
                _connectionQue.pop();
                _connectionCnt--;
                delete p; 
            } else {
                break; // 队头的连接都没超时，后面的肯定没超时
            }
        }
    }
}