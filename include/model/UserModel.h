#pragma once
#include "User.h"

class UserModel {
public:
    // 插入新用户（注册）
    bool insert(User &user);

    // 根据用户名查询用户（登录）
    User queryByName(string name);
};