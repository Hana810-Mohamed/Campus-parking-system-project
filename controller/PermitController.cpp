#include "Controllers.h"

PermitPtr PermitController::issuePermit(int vehicleId, const Date& today, std::string& error) {
    auto v = vehicles.findById(vehicleId);
    if (!v) { error = "Vehicle not found"; return nullptr; }
    if (v->getStatus() != RegStatus::Approved) { error = "Vehicle is not approved"; return nullptr; }
    for (auto& p : permits.getAll())
        if (p->getVehicleId() == vehicleId && p->isValid(today)) { error = "Vehicle already has an active permit"; return nullptr; }
    auto u = users.findById(v->getOwnerId());
    std::string role = u ? (*u)->role() : "Staff";
    std::string category = (role == "Student" || role == "Visitor") ? role : "Staff";
    auto p = makePermit(category, permits.nextId(), vehicleId, v->getOwnerId(), today, today);
    p->setExpiry(util::addDays(today, p->validityDays()));
    permits.add(p);
    notifyUser(notifier, users, v->getOwnerId(),
               category + " permit #" + std::to_string(p->getId()) + " issued for " + v->getPlate() +
               ", valid until " + p->getExpiry() + ".");
    return p;
}

bool PermitController::renewPermit(int permitId, const Date& today, std::string& error) {
    auto p = permits.findById(permitId);
    if (!p) { error = "Permit not found"; return false; }
    if ((*p)->getStatus() == PermitStatus::Revoked) { error = "A revoked permit cannot be renewed"; return false; }
    Date base = std::max(today, (*p)->getExpiry());
    (*p)->setExpiry(util::addDays(base, (*p)->validityDays()));
    (*p)->setStatus(PermitStatus::Active);
    notifyUser(notifier, users, (*p)->getUserId(),
               "Permit #" + std::to_string(permitId) + " renewed until " + (*p)->getExpiry() + ".");
    return true;
}

bool PermitController::suspendPermit(int permitId, std::string& error) {
    auto p = permits.findById(permitId);
    if (!p) { error = "Permit not found"; return false; }
    (*p)->setStatus(PermitStatus::Suspended);
    notifyUser(notifier, users, (*p)->getUserId(), "Permit #" + std::to_string(permitId) + " was suspended.");
    return true;
}

bool PermitController::revokePermit(int permitId, std::string& error) {
    auto p = permits.findById(permitId);
    if (!p) { error = "Permit not found"; return false; }
    (*p)->setStatus(PermitStatus::Revoked);
    notifyUser(notifier, users, (*p)->getUserId(), "Permit #" + std::to_string(permitId) + " was revoked.");
    return true;
}

std::vector<PermitPtr> PermitController::findExpiring(const Date& today, int daysAhead) const {
    std::vector<PermitPtr> out; Date limit = util::addDays(today, daysAhead);
    for (auto& p : permits.getAll())
        if (p->getStatus() == PermitStatus::Active && p->getExpiry() >= today && p->getExpiry() <= limit) out.push_back(p);
    return out;
}

int PermitController::notifyExpiring(const Date& today, int daysAhead) {
    auto list = findExpiring(today, daysAhead);
    for (auto& p : list)
        notifyUser(notifier, users, p->getUserId(),
                   "Reminder: permit #" + std::to_string(p->getId()) + " expires on " + p->getExpiry() + ".");
    return (int)list.size();
}

int PermitController::refreshStatuses(const Date& today) {
    int n = 0;
    for (auto& p : permits.getAll())
        if (p->getStatus() == PermitStatus::Active && p->getExpiry() < today) { p->setStatus(PermitStatus::Expired); ++n; }
    return n;
}

std::vector<PermitPtr> PermitController::permitsOfUser(int userId) const {
    std::vector<PermitPtr> out;
    for (auto& p : permits.getAll()) if (p->getUserId() == userId) out.push_back(p);
    return out;
}
