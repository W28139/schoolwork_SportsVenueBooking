#include "VenueModel.h"
#include "CommonConnectionPool.h"

json VenueModel::queryAllVenues(string date) {
    char sql[512] = {0};
    // 使用左连接，查询所有场地以及指定日期的预约信息
    sprintf(sql, "SELECT v.id, v.name, v.type, v.price, r.time_slot "
                 "FROM venue v LEFT JOIN reservation r ON v.id = r.venue_id "
                 "AND r.res_date = '%s' AND r.status = 0", date.c_str());

    json response;
    auto mysql = ConnectionPool::getConnectionPool()->getConnection();
    if (mysql) {
        MYSQL_RES *res = mysql->query(sql);
        if (res != nullptr) {
            MYSQL_ROW row;
            while ((row = mysql_fetch_row(res))) {
                json item;
                item["id"] = atoi(row[0]);
                item["name"] = row[1];
                item["type"] = row[2];
                item["price"] = atof(row[3]);
                item["occupied_slot"] = row[4] ? atoi(row[4]) : -1; // -1表示未被预约
                response.push_back(item);
            }
            mysql_free_result(res);
        }
    }
    return response;
}

bool VenueModel::bookVenue(int userId, int venueId, string date, int slot) {
    char sql[256] = {0};
    sprintf(sql, "INSERT INTO reservation(user_id, venue_id, res_date, time_slot, status) "
                 "VALUES(%d, %d, '%s', %d, 0)", userId, venueId, date.c_str(), slot);

    auto mysql = ConnectionPool::getConnectionPool()->getConnection();
    if (mysql) {
        // 由于我们在数据库设置了联合唯一索引 (venue_id, res_date, time_slot)
        // 如果该时段已被预约，此处的 insert 会失败，返回 false
        return mysql->update(sql);
    }
    return false;
}

bool VenueModel::cancelBooking(int userId, int venueId, string date, int slot) {
    char sql[256] = {0};
    sprintf(sql, "UPDATE reservation SET status = 1 WHERE user_id=%d AND venue_id=%d "
                 "AND res_date='%s' AND time_slot=%d", userId, venueId, date.c_str(), slot);

    auto mysql = ConnectionPool::getConnectionPool()->getConnection();
    if (mysql) {
        return mysql->update(sql);
    }
    return false;
}