// 消息类型
enum MsgType {
    LOGIN_MSG = 1,      // 登录
    LOGIN_MSG_ACK,      // 登录响应
    REG_MSG,            // 注册
    REG_MSG_ACK,        // 注册响应
    QUERY_VENUE_MSG,    // 查询所有场地及预约状态
    QUERY_VENUE_ACK,    // 查询响应
    BOOK_VENUE_MSG,     // 发起预约
    BOOK_VENUE_ACK,     // 预约响应

    ADD_VENUE_MSG = 9,      // 管理员添加场地
    ADD_VENUE_ACK = 10,
    DEL_VENUE_MSG = 11,     // 管理员删除场地
    DEL_VENUE_ACK = 12
};

/* 
JSON 格式示例：

1. 登录 (LOGIN_MSG):
   发送: {"msgid":1, "name":"zhang san", "password":"123"}
   接收: {"msgid":2, "errno":0, "id":1, "name":"zhang san", "errmsg":""}

2. 查询 (QUERY_VENUE_MSG):
   发送: {"msgid":5, "date":"2023-10-27"}
   接收: {"msgid":6, "venues":[{"id":1, "name":"A场", "slots":[1,2,5]}]} (slots表示已被占用的时段)

3. 预约 (BOOK_VENUE_MSG):
   发送: {"msgid":7, "user_id":1, "venue_id":2, "date":"2023-10-27", "slot":3}
   接收: {"msgid":8, "errno":0, "errmsg":"success"}
*/