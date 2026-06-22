#pragma once
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include "Venue.h"

using namespace std;
using json = nlohmann::json;

class VenueModel {
public:
    // 查询所有场地及其当天的预约情况
    std::vector<VenueReservationInfo> queryAvailable(std::string date);

    // 预约场地
    // bool bookVenue(int userId, int venueId, string date, int slot);

    // 取消预约
    bool cancelBooking(int userId, int venueId, string date, int slot);

    // 预约场地
    bool addReservation(int userId, int venueId, std::string date, int slot);

    // 添加场地
    bool addVenue(string name);

    // 删除场地
    bool delVenue(int venueId); 
};