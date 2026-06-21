#pragma once
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

using namespace std;
using json = nlohmann::json;

class VenueModel {
public:
    // 查询所有场地及其当天的预约情况
    json queryAllVenues(string date);

    // 预约场地
    bool bookVenue(int userId, int venueId, string date, int slot);

    // 取消预约
    bool cancelBooking(int userId, int venueId, string date, int slot);
};