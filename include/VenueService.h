#pragma once
#include <muduo/net/TcpConnection.h>
#include <unordered_map>
#include <functional>
#include <mutex>
#include "UserModel.h"
#include "VenueModel.h"
#include <nlohmann/json.hpp>

using namespace muduo;
using namespace muduo::net;
using json = nlohmann::json;

using MsgHandler = std::function<void(const TcpConnectionPtr&, json&)>;

class VenueService {
public:
    static VenueService* instance();
    
    // 处理登录业务
    void login(const TcpConnectionPtr& conn, json& js);
    // 处理注册业务
    void reg(const TcpConnectionPtr& conn, json& js);
    // 处理查询业务
    void queryVenue(const TcpConnectionPtr& conn, json& js);
    // 处理预约业务
    void bookVenue(const TcpConnectionPtr& conn, json& js);

    // 获取消息对应的处理器
    MsgHandler getHandler(int msgid);

private:
    VenueService();
    
    // 存储消息id和对应的业务处理方法
    std::unordered_map<int, MsgHandler> _handlerMap;

    // 数据操作对象
    UserModel _userModel;
    VenueModel _venueModel;
};