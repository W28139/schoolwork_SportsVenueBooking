#include "UserModel.h"
#include "CommonConnectionPool.h"
#include <iostream>

bool UserModel::insert(User &user) {
    char sql[256] = {0};
    sprintf(sql, "INSERT INTO user(name, password, role) VALUES('%s', '%s', '%s')",
            user.getName().c_str(), user.getPwd().c_str(), user.getRole().c_str());

    auto mysql = ConnectionPool::getConnectionPool()->getConnection();
    if (mysql) {
        if (mysql->update(sql)) {
            // 获取自动生成的自增ID
            user.setId(mysql_insert_id(mysql->getRawConn())); 
            return true;
        }
    }
    return false;
}

User UserModel::queryByName(string name) {
    char sql[256] = {0};
    sprintf(sql, "SELECT id, name, password, role FROM user WHERE name='%s'", name.c_str());

    auto mysql = ConnectionPool::getConnectionPool()->getConnection();
    if (mysql) {
        MYSQL_RES *res = mysql->query(sql);
        if (res != nullptr) {
            MYSQL_ROW row = mysql_fetch_row(res);
            if (row != nullptr) {
                User user(atoi(row[0]), row[1], row[2], row[3]);
                mysql_free_result(res);
                return user;
            }
        }
    }
    return User(); // 返回空对象标识未找到
}