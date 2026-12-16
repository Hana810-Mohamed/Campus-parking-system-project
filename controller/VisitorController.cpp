#include "Controllers.h"

PermitPtr VisitorController::createVisitorPermit(const std::string& name, const std::string& plate, const Date& day,
                                                 int validDays, std::string& error) {
    std::string n = util::trim(name), p = util::normalizePlate(plate);
    if (n.empty() || p.empty()) { error = "Visitor name and plate number are required"; return nullptr; }
    if (!util::isValidDate(day)) { error = "Invalid date (use YYYY-MM-DD)"; return nullptr; }
    if (findVehicleByPlate(vehicles, p)) { error = "This plate number is already registered"; return nullptr; }
    validDays = std::max(1, std::min(7, validDays));                 // A5: one day to one week
    int uid = users.nextId();
    users.add(std::make_shared<Visitor>(uid, n, "", ""));
    Vehicle v(vehicles.nextId(), p, "Visitor vehicle", uid);
    v.setStatus(RegStatus::Approved); vehicles.add(v);
    auto permit = makePermit("Visitor", permits.nextId(), v.getId(), uid, day, util::addDays(day, validDays - 1));
    permits.add(permit);
    return permit;
}

PermitPtr VisitorController::preRegister(int hostId, const std::string& visitorName, const std::string& plate,
                                         const Date& day, int validDays, std::string& error) {
    auto host = users.findById(hostId);
    if (!host || ((*host)->role() != "Student" && (*host)->role() != "Staff")) {
        error = "Only students or staff can host visitors"; return nullptr;
    }
    return createVisitorPermit(visitorName, plate, day, validDays, error);
}

PermitPtr VisitorController::registerAtGate(const std::string& visitorName, const std::string& plate,
                                            const Date& day, int validDays, std::string& error) {
    return createVisitorPermit(visitorName, plate, day, validDays, error);
}
