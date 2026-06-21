#include "VenueService.h"
#include "Common.h"
#include <muduo/base/Logging.h>

VenueService* VenueService::instance() {
    static VenueService service;
    return &service;
}

// 注册消息以及对应的Handler回调操作
VenueService::VenueService() {
    _handlerMap[LOGIN_MSG] = std::bind(&VenueService::login, this, std::placeholders::_1, std::placeholders::_2);
    _handlerMap[REG_MSG] = std::bind(&VenueService::reg, this, std::placeholders::_1, std::placeholders::_2);
    _handlerMap[QUERY_VENUE_MSG] = std::bind(&VenueService::queryVenue, this, std::placeholders::_1, std::placeholders::_2);
    _handlerMap[BOOK_VENUE_MSG] = std::bind(&VenueService::bookVenue, this, std::placeholders::_1, std::placeholders::_2);
}

MsgHandler VenueService::getHandler(int msgid) {
    auto it = _handlerMap.find(msgid);
    if (it == _handlerMap.end()) {
        // 返回一个默认处理器，打印错误日志
        return [=](const TcpConnectionPtr& conn, json& js) {
            LOG_ERROR << "msgid: " << msgid << " can not find handler!";
        };
    }
    return _handlerMap[msgid];
}

// 登录逻辑
void VenueService::login(const TcpConnectionPtr& conn, json& js) {
    string name = js["name"];
    string pwd = js["password"];

    User user = _userModel.queryByName(name);
    json response;
    response["msgid"] = LOGIN_MSG_ACK;

    if (user.getId() != -1 && user.getPwd() == pwd) {
        // 登录成功
        response["errno"] = 0;
        response["id"] = user.getId();
        response["name"] = user.getName();
    } else {
        // 登录失败
        response["errno"] = 1;
        response["errmsg"] = "用户名或密码错误";
    }
    conn->send(response.dump());
}

// 注册逻辑
void VenueService::reg(const TcpConnectionPtr& conn, json& js) {
    string name = js["name"];
    string pwd = js["password"];

    // 默认注册为普通用户 "user"，如果是管理员可以手动改数据库或增加逻辑
    User user(-1, name, pwd, "user"); 
    
    json response;
    response["msgid"] = REG_MSG_ACK;

    // 调用 UserModel 将用户信息持久化到数据库
    if (_userModel.insert(user)) {
        // 注册成功
        response["errno"] = 0;
        response["id"] = user.getId(); // insert 成功后，id 会被自动赋值（取决于你 UserModel 的实现）
        response["errmsg"] = "注册成功";
    } else {
        // 注册失败（通常是因为用户名在数据库中设置了 UNIQUE 约束，导致插入重复用户名失败）
        response["errno"] = 1;
        response["errmsg"] = "注册失败，用户名可能已存在";
    }

    conn->send(response.dump());
}

// 预约逻辑
void VenueService::bookVenue(const TcpConnectionPtr& conn, json& js) {
    int uid = js["user_id"];
    int vid = js["venue_id"];
    string date = js["date"];
    int slot = js["slot"];

    json response;
    response["msgid"] = BOOK_VENUE_ACK;

    if (_venueModel.bookVenue(uid, vid, date, slot)) {
        response["errno"] = 0;
        response["errmsg"] = "预约成功";
    } else {
        response["errno"] = 1;
        response["errmsg"] = "该时段已被预约，请选择其他时段";
    }
    conn->send(response.dump());
}

// 查询逻辑
void VenueService::queryVenue(const TcpConnectionPtr& conn, json& js) {
    string date = js["date"];
    json venuesInfo = _venueModel.queryAllVenues(date);
    
    json response;
    response["msgid"] = QUERY_VENUE_ACK;
    response["venues"] = venuesInfo;
    conn->send(response.dump());
}