#pragma once
#include <hiredis/hiredis.h>
#include <string>
#include <chrono>

class RedisConnection {
public:
    RedisConnection();
    ~RedisConnection();

    RedisConnection(const RedisConnection&) = delete;
    RedisConnection& operator=(const RedisConnection&) = delete;

    bool connect(const std::string& ip, int port, const std::string& password = "");

    redisReply* execute(const char* format, ...);

    redisContext* getContext();

    void refreshAliveTime();
    long long getAliveTimeMs() const;

private:
    redisContext* _context;
    std::chrono::steady_clock::time_point _aliveTime;
};