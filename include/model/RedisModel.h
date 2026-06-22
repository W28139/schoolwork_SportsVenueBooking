#pragma once

#include <string>
#include <vector>
#include "RedisConnectionPool.h"
#include <nlohmann/json.hpp>

using json = nlohmann::json;

class RedisModel {
public:
    // --- 预约相关操作 (分布式锁/抢占) ---

    /**
     * 尝试抢占场地时段的分布式锁
     * @return true: 抢占成功, false: 已被他人预约或系统错误
     */
    bool tryLockVenue(int venue_id, const std::string& date, int slot, int user_id);

    /**
     * 释放场地锁 (通常用于 MySQL 写入失败后的回滚)
     */
    void delVenueLock(int venue_id, const std::string& date, int slot);

    // --- 查询相关操作 (旁路缓存) ---

    /**
     * 获取指定日期的场地状态缓存
     * @return 缓存的 JSON 字符串，若无缓存返回空字符串
     */
    std::string getVenueCache(const std::string& date);

    /**
     * 设置指定日期的场地状态缓存
     * @param timeout 过期时间（秒），默认 300 秒 (5分钟)
     */
    void setVenueCache(const std::string& date, const std::string& json_data, int timeout = 300);

    /**
     * 针对特定场地的缓存清理 (当场地信息变更时调用)
     */
    void delVenueCache(const std::string& date);

    // 清除所有场地的查询缓存
    void clearAllVenueCache();

private:
    // 统一管理 Key 的生成规则，防止 Service 层拼错
    std::string makeLockKey(int vid, const std::string& date, int slot);
    std::string makeCacheKey(const std::string& date);
};