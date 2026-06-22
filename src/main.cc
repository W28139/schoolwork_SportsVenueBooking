#include "VenueServer.h"
#include "VenueService.h"
#include <muduo/net/EventLoop.h>

int main() {
    
    muduo::net::EventLoop loop;
    muduo::net::InetAddress addr("127.0.0.1", 8888);
    
    VenueServer server(&loop, addr, "SportsBookingSystem");
    
    server.start(); // 启动服务器
    loop.loop();    // 开启事件循环
    
    return 0;
}