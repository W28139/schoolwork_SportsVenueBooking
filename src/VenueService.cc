#include "VenueService.h"
#include "Common.h"
#include <muduo/base/Logging.h>
#include <iostream>
#include"Venue.h"
#include"RedisConnectionPool.h"
#include"RedisModel.h"

// 单例模式的实现
VenueService* VenueService::_instance = nullptr;
std::once_flag VenueService::_onceFlag;

VenueService* VenueService::instance() {
    std::call_once(_onceFlag, []() {
        _instance = new VenueService();
    });
    return _instance;
}

// 注册消息以及对应的Handler回调操作
VenueService::VenueService() {
    // 获取Redis客户端实例
    // _redisClient = RedisClientSingleton::instance();

    // 注册各种消息处理函数
    _handlerMap[LOGIN_MSG] = std::bind(&VenueService::login, this, std::placeholders::_1, std::placeholders::_2);
    _handlerMap[REG_MSG] = std::bind(&VenueService::reg, this, std::placeholders::_1, std::placeholders::_2);
    _handlerMap[QUERY_VENUE_MSG] = std::bind(&VenueService::queryVenue, this, std::placeholders::_1, std::placeholders::_2);
    _handlerMap[BOOK_VENUE_MSG] = std::bind(&VenueService::bookVenue, this, std::placeholders::_1, std::placeholders::_2);
    // 管理员的
    _handlerMap[ADD_VENUE_MSG] = std::bind(&VenueService::addVenue, this, _1, _2);
    _handlerMap[DEL_VENUE_MSG] = std::bind(&VenueService::delVenue, this, _1, _2);
}

// void VenueService::connectRedis(const std::string& ip, int port) 
// {
//     if (!_redisClient->connect(ip, port)) 
//     {
//         std::cerr << "VenueService: Failed to connect to Redis!" << std::endl;
//     }
// }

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
        response["role"] = user.getRole();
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
    if (_userModel.insert(user)) 
    {
        // 注册成功
        response["errno"] = 0;
        response["id"] = user.getId(); // insert 成功后，id 会被自动赋值（取决于你 UserModel 的实现）
        response["errmsg"] = "注册成功";
    } 
    else 
    {
        // 注册失败（通常是因为用户名在数据库中设置了 UNIQUE 约束，导致插入重复用户名失败）
        response["errno"] = 1;
        response["errmsg"] = "注册失败，用户名可能已存在";
    }

    conn->send(response.dump());
}

// 预约逻辑 
// void VenueService::bookVenue(const TcpConnectionPtr& conn, json& js) {
//     int uid = js["user_id"];
//     int vid = js["venue_id"];
//     string date = js["date"];
//     int slot = js["slot"];

//     json response;
//     response["msgid"] = BOOK_VENUE_ACK;

//     if (_venueModel.bookVenue(uid, vid, date, slot)) {
//         response["errno"] = 0;
//         response["errmsg"] = "预约成功";
//     } else {
//         response["errno"] = 1;
//         response["errmsg"] = "该时段已被预约，请选择其他时段";
//     }
//     conn->send(response.dump());
// }

// 预约逻辑 (包含Redis 逻辑)
void VenueService::bookVenue(const TcpConnectionPtr& conn, json& js) 
{
    int user_id = js["user_id"].get<int>();
    int venue_id = js["venue_id"].get<int>();
    string date = js["date"].get<string>();
    int slot = js["time_slot"].get<int>();

    // 1. 尝试 Redis 抢占锁
    if (_redisModel.tryLockVenue(venue_id, date, slot, user_id)) 
    {
        
        // 2. 抢占成功，写入 MySQL 持久化
        if (_venueModel.addReservation(user_id, venue_id, date, slot)) 
        {
            // 成功，返回响应
            json response;
            response["msgid"] = BOOK_VENUE_ACK;
            response["errno"] = 0;
            response["errmsg"] = "预约成功";
            conn->send(response.dump());

            // 3. 既然数据变了，可以删掉该日期的查询缓存，强制下次查询落库
            _redisModel.delVenueCache(date);
        } 
        else 
        {
            _redisModel.delVenueLock(venue_id, date, slot);
            json response;
            response["msgid"] = 8;
            response["errno"] = 1;
            response["errmsg"] = "写入数据库失败";
            conn->send(response.dump());
        }
    } 
    else 
    {
        json response;
        response["msgid"] = 8;
        response["errno"] = 1;
        response["errmsg"] = "该场地时段已被预约，请选择其他时段";
        conn->send(response.dump()); 
    }
}

// 查询逻辑
// void VenueService::queryVenue(const TcpConnectionPtr& conn, json& js) {
//     string date = js["date"];
//     json venuesInfo = _venueModel.queryAllVenues(date);
    
//     json response;
//     response["msgid"] = QUERY_VENUE_ACK;
//     response["venues"] = venuesInfo;
//     conn->send(response.dump());
// }

// 查询逻辑 (包含Redis 逻辑)
void VenueService::queryVenue(const TcpConnectionPtr& conn, json& js) {
    string date = js["date"];
    std::cout << "DEBUG: 收到查询请求，日期 = " << date << std::endl;

    // 1. 查 Redis 缓存
    string cached_str = _redisModel.getVenueCache(date);
    if (!cached_str.empty()) {
        json response;
        response["msgid"] = QUERY_VENUE_ACK;
        response["venue"] = json::parse(cached_str);
        conn->send(response.dump());
        return;
    }

    // 2. 缓存失效，查 MySQL
    std::vector<VenueReservationInfo> availableVenues = _venueModel.queryAvailable(date);
    std::cout << "DEBUG: 数据库返回场地数量 = " << availableVenues.size() << std::endl;
    nlohmann::json venues_json = availableVenues; 
    std::cout << "DEBUG: 序列化后的 JSON = " << venues_json.dump() << std::endl;

    // 3. 回写 Redis
    _redisModel.setVenueCache(date, venues_json.dump());

    // 4. 返回响应
    json response;
    response["msgid"] = QUERY_VENUE_ACK;
    response["venue"] = venues_json;
    conn->send(response.dump());
}


// 管理员操作
void VenueService::addVenue(const TcpConnectionPtr& conn, json& js) {
    string vname = js["venue_name"];

    json response;
    response["msgid"] = ADD_VENUE_ACK;
    if (_venueModel.addVenue(vname)) {
        _redisModel.clearAllVenueCache(); 
        response["errno"] = 0;
        response["errmsg"] = "添加成功";
    } else {
        response["errno"] = 1;
        response["errmsg"] = "添加失败";
    }
    conn->send(response.dump());
}

void VenueService::delVenue(const TcpConnectionPtr& conn, json& js) {
    int vid = js["venue_id"];

    json response;
    response["msgid"] = DEL_VENUE_ACK;
    if (_venueModel.delVenue(vid)) {
        _redisModel.clearAllVenueCache(); 
        response["errno"] = 0;
        response["errmsg"] = "删除成功";
    } else {
        response["errno"] = 1;
        response["errmsg"] = "删除失败";
    }
    conn->send(response.dump());
}