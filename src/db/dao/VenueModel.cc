#include "VenueModel.h"
#include "CommonConnectionPool.h"

std::vector<VenueReservationInfo> VenueModel::queryAvailable(std::string date) {
    // 这是一个高效的 SQL，通过左连接一次性查出场地和预约状态
    char sql[512] = {0};
    sprintf(sql, "SELECT v.id, v.name, r.user_id, r.time_slot FROM venue v "
                 "LEFT JOIN reservation r ON v.id = r.venue_id AND r.res_date = '%s'", 
                 date.c_str());

    std::vector<VenueReservationInfo> vec;
    auto sp = ConnectionPool::getConnectionPool()->getConnection();
    if (sp) {
        MYSQL_RES *res = sp->query(sql);
        if (res) {
            MYSQL_ROW row;
            while ((row = mysql_fetch_row(res))) {
                VenueReservationInfo info;
                info.venue_id = atoi(row[0]);
                info.venue_name = row[1];
                info.date = date;
                // 如果 row[3] 不为空，说明该时段已被占，记录占有者的 uid，否则为 0
                info.time_slot = row[3] ? atoi(row[3]) : -1; 
                info.is_available = (row[3] == nullptr);
                vec.push_back(info);
            }
            mysql_free_result(res);
        }
    }
    return vec;
}

// bool VenueModel::bookVenue(int userId, int venueId, string date, int slot) {
//     char sql[256] = {0};
//     sprintf(sql, "INSERT INTO reservation(user_id, venue_id, res_date, time_slot, status) "
//                  "VALUES(%d, %d, '%s', %d, 0)", userId, venueId, date.c_str(), slot);

//     auto mysql = ConnectionPool::getConnectionPool()->getConnection();
//     if (mysql) {
//         // 由于我们在数据库设置了联合唯一索引 (venue_id, res_date, time_slot)
//         // 如果该时段已被预约，此处的 insert 会失败，返回 false
//         return mysql->update(sql);
//     }
//     return false;
// }

bool VenueModel::addReservation(int userId, int venueId, std::string date, int slot) {
    char sql[256] = {0};
    sprintf(sql, "INSERT INTO reservation(user_id, venue_id, res_date, time_slot) VALUES(%d, %d, '%s', %d)",
            userId, venueId, date.c_str(), slot);

    auto sp = ConnectionPool::getConnectionPool()->getConnection();
    if (sp) {
        return sp->update(sql);
    }
    return false;
}

// 取消预约
bool VenueModel::cancelBooking(int userId, int venueId, std::string date, int slot) {
    char sql[256] = {0};
    sprintf(sql, "DELETE FROM reservation WHERE user_id=%d AND venue_id=%d AND res_date='%s' AND time_slot=%d",
            userId, venueId, date.c_str(), slot);

    auto sp = ConnectionPool::getConnectionPool()->getConnection();
    if (sp) {
        return sp->update(sql);
    }
    return false;
}

bool VenueModel::addVenue(string name) {
    char sql[256] = {0};
    // 默认给个价格和类型，实际生产中可以从前端传
    sprintf(sql, "INSERT INTO venue(name, type, price) VALUES('%s', 'general', 50.0)", name.c_str());
    auto sp = ConnectionPool::getConnectionPool()->getConnection();
    if (sp) return sp->update(sql);
    return false;
}

// 删除场地
bool VenueModel::delVenue(int venueId) {
    char sql[256] = {0};
    sprintf(sql, "DELETE FROM venue WHERE id = %d", venueId);
    auto sp = ConnectionPool::getConnectionPool()->getConnection();
    if (sp) return sp->update(sql);
    return false;
}