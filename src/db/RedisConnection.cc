#include "RedisConnection.h"
#include <cstdarg>

RedisConnection::RedisConnection()
    : _context(nullptr),
      _aliveTime(std::chrono::steady_clock::now()) {}

RedisConnection::~RedisConnection() {
    if (_context) {
        redisFree(_context);
        _context = nullptr;
    }
}

bool RedisConnection::connect(const std::string& ip, int port, const std::string& password) {
    _context = redisConnect(ip.c_str(), port);

    if (!_context || _context->err) {
        if (_context) {
            redisFree(_context);
            _context = nullptr;
        }
        return false;
    }

    if (!password.empty()) {
        redisReply* reply = (redisReply*)redisCommand(_context, "AUTH %s", password.c_str());
        if (!reply || reply->type == REDIS_REPLY_ERROR) {
            if (reply) freeReplyObject(reply);
            return false;
        }
        freeReplyObject(reply);
    }

    refreshAliveTime();
    return true;
}

redisReply* RedisConnection::execute(const char* format, ...) {
    if (!_context) return nullptr;

    va_list args;
    va_start(args, format);
    redisReply* reply = (redisReply*)redisvCommand(_context, format, args);
    va_end(args);

    return reply;
}

redisContext* RedisConnection::getContext() {
    return _context;
}

void RedisConnection::refreshAliveTime() {
    _aliveTime = std::chrono::steady_clock::now();
}

long long RedisConnection::getAliveTimeMs() const {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - _aliveTime
    ).count();
}