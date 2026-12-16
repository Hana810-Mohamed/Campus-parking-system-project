#include "Controllers.h"

GateDecision GateController::validateEntry(const std::string& plate, const Date& today, std::string* reason) const {
    auto set = [&](const std::string& r) { if (reason) *reason = r; };
    auto v = findVehicleByPlate(vehicles, plate);
    if (!v) { set("Unknown vehicle"); return GateDecision::Deny; }
    if (v->getStatus() != RegStatus::Approved) { set("Vehicle registration is not approved"); return GateDecision::Deny; }
    for (auto& p : permits.getAll())
        if (p->getVehicleId() == v->getId() && p->isValid(today)) { set("Valid " + p->category() + " permit"); return GateDecision::Open; }
    set("No valid permit"); return GateDecision::Deny;
}

GateDecision GateController::manualOverride(const std::string& plate, int securityOfficerId) {
    overrideLog.push_back("Manual override for " + util::normalizePlate(plate) + " by officer #" + std::to_string(securityOfficerId));
    return GateDecision::Open;
}
