#pragma once

#include <muduo/net/TcpServer.h>
#include <muduo/net/EventLoop.h>
#include <muduo/net/InetAddress.h>

using namespace muduo;
using namespace muduo::net;

class VenueServer {
public:
    VenueServer(EventLoop* loop,
                const InetAddress& listenAddr,
                const string& nameArg);
    void start();

private:
    
    // 新连接建立/断开
    void onConnection(const TcpConnectionPtr& conn);

    // 收到消息
    void onMessage(const TcpConnectionPtr& conn,
                   Buffer* buffer,
                   Timestamp time);

private:
    TcpServer server_;
    EventLoop* loop_;
};