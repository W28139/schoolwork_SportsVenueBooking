#include "VenueServer.h"
#include "VenueService.h"
#include"public.h"
#include <functional>
#include <iostream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;
using namespace std::placeholders;

VenueServer::VenueServer(EventLoop* loop,
                         const InetAddress& listenAddr,
                         const string& nameArg)
    : server_(loop, listenAddr, nameArg),
      loop_(loop)
{
    // 设置连接回调
    server_.setConnectionCallback(
        std::bind(&VenueServer::onConnection,
                  this,
                  _1));

    // 设置读写回调
    server_.setMessageCallback(
        std::bind(&VenueServer::onMessage,
                  this,
                  _1,
                  _2,
                  _3));

    // 设置线程数量（根据需要修改）
    server_.setThreadNum(4);
}

void VenueServer::start()
{
    std::cout << "VenueServer start..." << std::endl;
    server_.start();
}

void VenueServer::onConnection(const TcpConnectionPtr& conn)
{
    if (conn->connected())
    {
        std::cout << "New connection : "
                  << conn->peerAddress().toIpPort()
                  << std::endl;
    }
}

void VenueServer::onMessage(const TcpConnectionPtr& conn, Buffer* buffer, Timestamp time) {
    // 1. 将接收到的数据转为字符串
    string buf = buffer->retrieveAllAsString();
    
    // 2. 解析 JSON (增加异常捕获，防止非法包导致进程崩溃)
    try {
        json js = json::parse(buf);
        
        // 3. 根据业务 msgid 获取处理器
        // 每一个不同的业务请求，在发送时都必须带上 "msgid"
        int msgid = js["msgid"].get<int>();
        
        auto handler = VenueService::instance()->getHandler(msgid);
        
        // 4. 执行回调执行业务逻辑
        handler(conn, js);
    } 
    catch (const std::exception& e) {
        cout << "JSON parse error or msgid missing: " << e.what() <<endl;
        // 可以选择关闭非法连接
        // conn->shutdown(); 
    }
}