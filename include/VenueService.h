#pragma once
#include <muduo/net/TcpConnection.h>
#include <unordered_map>
#include <functional>
#include <mutex>
#include "UserModel.h"
#include "VenueModel.h"
#include <nlohmann/json.hpp>
#include "RedisModel.h"

using namespace muduo;
using namespace muduo::net;
using json = nlohmann::json;

using MsgHandler = std::function<void(const TcpConnectionPtr&, json&)>;

class RedisModel;

class VenueService {
public:
    static VenueService* instance();
    VenueService(const VenueService&) = delete;
    VenueService& operator=(const VenueService&) = delete;
    
    // 处理登录业务
    void login(const TcpConnectionPtr& conn, json& js);
    // 处理注册业务
    void reg(const TcpConnectionPtr& conn, json& js);
    // 处理查询业务
    void queryVenue(const TcpConnectionPtr& conn, json& js);
    // 处理预约业务
    void bookVenue(const TcpConnectionPtr& conn, json& js);

    // 管理员添加场地信息
    void addVenue(const TcpConnectionPtr& conn, json& js);
    // 管理员删除场地
    void delVenue(const TcpConnectionPtr& conn, json& js);

    // 获取消息对应的处理器
    MsgHandler getHandler(int msgid);

    // 连接Redis
    // void connectRedis(const std::string& ip, int port);

private:
    VenueService();
    
    // 存储消息id和对应的业务处理方法
    std::unordered_map<int, MsgHandler> _handlerMap;

    // 数据操作对象
    UserModel _userModel;
    VenueModel _venueModel;
    RedisModel _redisModel;

    static std::once_flag _onceFlag; // 用于std::call_once确保单例初始化一次
    static VenueService* _instance;
};