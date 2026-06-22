#pragma once
#include <string>

// 场地基础信息
class Venue {
public:
    Venue(int id = -1, std::string name = "", std::string desc = "")
        : id_(id), name_(name), description_(desc) {}

    int id_;
    std::string name_;
    std::string description_;
};

// 将预约信息结构体放在这里，供 Model 和 Service 共享
struct VenueReservationInfo {
    int venue_id;
    std::string venue_name;
    std::string date;
    int time_slot;
    bool is_available;
};

inline void to_json(nlohmann::json& j, const VenueReservationInfo& p) {
    j = nlohmann::json{
        {"venue_id", p.venue_id},
        {"venue_name", p.venue_name},
        {"date", p.date},
        {"time_slot", p.time_slot},
        {"is_available", p.is_available}
    };
}