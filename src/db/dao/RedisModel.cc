#include "RedisModel.h"
#include <muduo/base/Logging.h>
#include <iostream>

// 生成锁 Key: lock:v:{venue_id}:{date}:{slot}
std::string RedisModel::makeLockKey(int vid, const std::string& date, int slot) 
{
    return "lock:v:" + std::to_string(vid) + ":" + date + ":" + std::to_string(slot);
}

// 生成缓存 Key: cache:v_status:{date}
std::string RedisModel::makeCacheKey(const std::string& date) 
{
    return "cache:v_status:" + date;
}

bool RedisModel::tryLockVenue(int venue_id, const std::string& date, int slot, int user_id) 
{
    auto redis = RedisConnectionPool::getInstance()->getConnection();
    if (!redis) return false;

    std::string key = makeLockKey(venue_id, date, slot);
    
    // 使用原子命令 SET key value EX seconds NX
    // NX: 只有 Key 不存在时才设置成功 (分布式锁核心)
    // EX: 设置过期时间，防止程序异常导致死锁
    redisReply* reply = (redisReply*)redis->execute("SET %s %d EX 3600 NX", key.c_str(), user_id);

    bool success = false;
    if (reply != nullptr) {
        // SET ... NX 成功时返回 "OK" (Status类型)，失败返回 NULL
        if (reply->type == REDIS_REPLY_STATUS && std::string(reply->str) == "OK") {
            success = true;
        }
        freeReplyObject(reply);
    }
    
    return success;
}

void RedisModel::delVenueLock(int venue_id, const std::string& date, int slot) 
{
    auto redis = RedisConnectionPool::getInstance()->getConnection();
    if (!redis) return;

    std::string key = makeLockKey(venue_id, date, slot);
    redisReply* reply = (redisReply*)redis->execute("DEL %s", key.c_str());
    if (reply) freeReplyObject(reply);
}

std::string RedisModel::getVenueCache(const std::string& date) 
{
    auto redis = RedisConnectionPool::getInstance()->getConnection();
    if (!redis) return "";

    std::string key = makeCacheKey(date);
    redisReply* reply = (redisReply*)redis->execute("GET %s", key.c_str());

    std::string result = "";
    if (reply != nullptr) {
        if (reply->type == REDIS_REPLY_STRING) {
            result = reply->str;
        }
        freeReplyObject(reply);
    }
    return result;
}

void RedisModel::setVenueCache(const std::string& date, const std::string& json_data, int timeout) 
{
    auto redis = RedisConnectionPool::getInstance()->getConnection();
    if (!redis) return;

    std::string key = makeCacheKey(date);
    redisReply* reply = (redisReply*)redis->execute("SETEX %s %d %s", key.c_str(), timeout, json_data.c_str());
    if (reply) freeReplyObject(reply);
}

void RedisModel::delVenueCache(const std::string& date) 
{
    auto redis = RedisConnectionPool::getInstance()->getConnection();
    if (!redis) return;

    std::string key = makeCacheKey(date);
    redisReply* reply = (redisReply*)redis->execute("DEL %s", key.c_str());
    if (reply) freeReplyObject(reply);
}

void RedisModel::clearAllVenueCache() {
    auto redis = RedisConnectionPool::getInstance()->getConnection();
    if (!redis) return;

    // 关键修改：匹配你 Redis 里真实的键名格式
    const char* lua_script = 
        "local keys = redis.call('keys', 'cache:v_status:*') "
        "if #keys > 0 then "
        "  return redis.call('del', unpack(keys)) "
        "else "
        "  return 0 "
        "end";

    redisReply* reply = (redisReply*)redis->execute("EVAL %s 0", lua_script);
    if (reply) {
        std::cout << "DEBUG: 成功清除场地缓存，受影响的 Key 数量: " << reply->integer << std::endl;
        freeReplyObject(reply);
    }
}