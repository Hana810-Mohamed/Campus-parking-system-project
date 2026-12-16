#include "Controllers.h"

bool VehicleController::registerVehicle(int userId, const std::string& plate, const std::string& model, std::string& error) {
    auto u = users.findById(userId);
    if (!u) { error = "User not found"; return false; }
    std::string p = util::normalizePlate(plate), m = util::trim(model);
    if (p.empty() || m.empty()) { error = "Plate number and model are required"; return false; }
    if (findVehicleByPlate(vehicles, p)) { error = "This plate number is already registered"; return false; }
    int count = 0;
    for (auto& v : vehicles.getAll())
        if (v.getOwnerId() == userId && v.getStatus() != RegStatus::Rejected) ++count;
    int limit = (*u)->maxVehicles();
    if (count >= limit) { error = "Vehicle limit reached (maximum " + std::to_string(limit) + ")"; return false; }
    vehicles.add(Vehicle(vehicles.nextId(), p, m, userId));
    notifyUser(notifier, users, userId, "Vehicle " + p + " was submitted and is waiting for approval.");
    return true;
}

bool VehicleController::approve(int vehicleId, std::string& error) {
    auto v = vehicles.findById(vehicleId);
    if (!v) { error = "Vehicle not found"; return false; }
    if (v->getStatus() != RegStatus::Pending) { error = "Request was already processed"; return false; }
    v->setStatus(RegStatus::Approved); vehicles.update(*v);
    notifyUser(notifier, users, v->getOwnerId(), "Vehicle " + v->getPlate() + " was approved.");
    return true;
}

bool VehicleController::reject(int vehicleId, std::string& error) {
    auto v = vehicles.findById(vehicleId);
    if (!v) { error = "Vehicle not found"; return false; }
    if (v->getStatus() != RegStatus::Pending) { error = "Request was already processed"; return false; }
    v->setStatus(RegStatus::Rejected); vehicles.update(*v);
    notifyUser(notifier, users, v->getOwnerId(), "Vehicle " + v->getPlate() + " was rejected.");
    return true;
}

std::vector<Vehicle> VehicleController::pending() const {
    std::vector<Vehicle> out;
    for (auto& v : vehicles.getAll()) if (v.getStatus() == RegStatus::Pending) out.push_back(v);
    return out;
}

std::vector<Vehicle> VehicleController::vehiclesOf(int userId) const {
    std::vector<Vehicle> out;
    for (auto& v : vehicles.getAll()) if (v.getOwnerId() == userId) out.push_back(v);
    return out;
}
