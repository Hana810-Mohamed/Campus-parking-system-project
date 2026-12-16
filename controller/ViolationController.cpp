#include "Controllers.h"

const std::map<std::string, double>& ViolationController::fineSchedule() {
    static const std::map<std::string, double> s = {
        {"No valid permit", 200.0}, {"Wrong lot", 100.0}, {"Expired permit", 150.0}, {"Overstay", 50.0}};
    return s;
}

Violation ViolationController::recordViolation(const std::string& plate, const std::string& type, const Date& day) {
    Violation v(violations.nextId(), util::normalizePlate(plate), type, day);
    violations.add(v); return v;
}

std::optional<Fine> ViolationController::issueFine(int violationId, const Date& day, std::string& error) {
    auto viol = violations.findById(violationId);
    if (!viol) { error = "Violation not found"; return std::nullopt; }
    for (auto& f : fines.getAll())
        if (f.getViolationId() == violationId) { error = "A fine was already issued for this violation"; return std::nullopt; }
    auto veh = findVehicleByPlate(vehicles, viol->getPlate());
    if (!veh) { error = "Vehicle is not registered, so there is no account to fine"; return std::nullopt; }
    auto it = fineSchedule().find(viol->getType());
    double amount = it != fineSchedule().end() ? it->second : 100.0;
    Fine f(fines.nextId(), violationId, veh->getOwnerId(), amount, day);
    fines.add(f);
    notifyUser(notifier, users, f.getUserId(), "Violation (" + viol->getType() + ") recorded. Fine #" +
               std::to_string(f.getId()) + ": " + std::to_string((int)amount) + " EGP.");
    return f;
}

std::optional<Fine> ViolationController::processViolation(const std::string& plate, const std::string& type,
                                                          const Date& day, std::string& error) {
    Violation v = recordViolation(plate, type, day);
    return issueFine(v.getId(), day, error);
}

bool ViolationController::payFine(int fineId, int userId, std::string& error) {
    auto f = fines.findById(fineId);
    if (!f || f->getUserId() != userId) { error = "Fine not found"; return false; }
    if (f->getStatus() != FineStatus::Unpaid) { error = "Fine is not payable (status: " + toString(f->getStatus()) + ")"; return false; }
    if (!gateway.charge(userId, f->getAmount())) { error = "Payment was declined"; return false; }
    f->setStatus(FineStatus::Paid); fines.update(*f);
    notifyUser(notifier, users, userId, "Payment received for fine #" + std::to_string(fineId) + ".");
    return true;
}

bool ViolationController::appealFine(int fineId, int userId, const Date& today, std::string& error) {
    auto f = fines.findById(fineId);
    if (!f || f->getUserId() != userId) { error = "Fine not found"; return false; }
    if (f->getStatus() != FineStatus::Unpaid) { error = "Only unpaid fines can be appealed"; return false; }
    int age = util::daysBetween(f->getIssued(), today);
    if (age < 0 || age > 14) { error = "The 14-day appeal period has passed"; return false; }
    f->setStatus(FineStatus::Appealed); fines.update(*f);
    return true;
}

bool ViolationController::decideAppeal(int fineId, bool accepted, std::string& error) {
    auto f = fines.findById(fineId);
    if (!f) { error = "Fine not found"; return false; }
    if (f->getStatus() != FineStatus::Appealed) { error = "This fine has no pending appeal"; return false; }
    f->setStatus(accepted ? FineStatus::Cancelled : FineStatus::Unpaid); fines.update(*f);
    notifyUser(notifier, users, f->getUserId(), "Your appeal for fine #" + std::to_string(fineId) +
               (accepted ? " was accepted. The fine is cancelled." : " was rejected. The fine remains payable."));
    return true;
}

std::vector<Fine> ViolationController::finesOf(int userId) const {
    std::vector<Fine> out;
    for (auto& f : fines.getAll()) if (f.getUserId() == userId) out.push_back(f);
    return out;
}

std::vector<Fine> ViolationController::pendingAppeals() const {
    std::vector<Fine> out;
    for (auto& f : fines.getAll()) if (f.getStatus() == FineStatus::Appealed) out.push_back(f);
    return out;
}
