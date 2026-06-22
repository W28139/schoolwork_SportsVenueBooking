#pragma once
#include <string>
using namespace std;

class User {
public:
    User(int id = -1, string name = "", string pwd = "", string role = "user")
        : id_(id), name_(name), password_(pwd), role_(role) {}

    void setId(int id) { id_ = id; }
    void setName(string name) { name_ = name; }
    void setPwd(string pwd) { password_ = pwd; }
    
    int getId() { return id_; }
    string getName() { return name_; }
    string getPwd() { return password_; }
    string getRole() { return role_; }

private:
    int id_;
    string name_;
    string password_;
    string role_;
};