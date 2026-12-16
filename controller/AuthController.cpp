#include "Controllers.h"
#include <set>

UserPtr AuthController::login(const std::string& email, const std::string& password) const {
    std::string e = util::trim(email);
    for (auto& u : users.getAll())
        if (u->getEmail() == e && u->role() != "Visitor" && u->checkPassword(password)) return u;
    return nullptr;
}

bool AuthController::canPerform(const User& user, const std::string& action) {
    static const std::map<std::string, std::set<std::string>> perms = {
        {"Student", {"register_vehicle", "view_my_vehicles", "view_my_permits", "view_availability",
                     "preregister_visitor", "view_my_fines", "pay_fine", "appeal_fine"}},
        {"Staff",   {"register_vehicle", "view_my_vehicles", "view_my_permits", "view_availability",
                     "preregister_visitor", "view_my_fines", "pay_fine", "appeal_fine"}},
        {"ParkingAdmin",      {"approve_vehicle", "manage_permits", "send_reminders", "view_availability", "view_reports"}},
        {"SecurityOfficer",   {"validate_gate", "manual_override", "record_violation", "register_visitor_gate",
                               "update_occupancy", "view_availability"}},
        {"ViolationsOfficer", {"review_fines", "decide_appeal", "view_availability"}},
        {"SystemAdmin",       {"manage_users", "view_reports", "view_availability"}},
    };
    auto it = perms.find(user.role());
    return it != perms.end() && it->second.count(action) > 0;
}
