#pragma once
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "../model/User.h"
#include "../model/Vehicle.h"
#include "../model/Permit.h"
#include "../model/ParkingLot.h"
#include "../model/Violation.h"
#include "../repository/IRepository.h"
#include "../services/INotifier.h"
#include "../services/IPaymentGateway.h"
#include "../services/Util.h"


inline std::optional<Vehicle> findVehicleByPlate(const IRepository<Vehicle>& vehicles, const std::string& plate) {
    std::string p = util::normalizePlate(plate);
    for (auto& v : vehicles.getAll())
        if (v.getPlate() == p && v.getStatus() != RegStatus::Rejected) return v;
    return std::nullopt;
}
inline void notifyUser(INotifier& n, const IRepository<UserPtr>& users, int userId, const std::string& msg) {
    auto u = users.findById(userId);
    if (!u) return;
    const std::string& to = !(*u)->getEmail().empty() ? (*u)->getEmail()
                          : (!(*u)->getPhone().empty() ? (*u)->getPhone() : (*u)->getName());
    n.send(to, msg);
}


class AuthController {
    IRepository<UserPtr>& users;
public:
    explicit AuthController(IRepository<UserPtr>& u) : users(u) {}
    UserPtr login(const std::string& email, const std::string& password) const;
    static bool canPerform(const User& user, const std::string& action);
};


class VehicleController {
    IRepository<Vehicle>& vehicles; IRepository<UserPtr>& users; INotifier& notifier;
public:
    VehicleController(IRepository<Vehicle>& v, IRepository<UserPtr>& u, INotifier& n)
        : vehicles(v), users(u), notifier(n) {}
    bool registerVehicle(int userId, const std::string& plate, const std::string& model, std::string& error);
    bool approve(int vehicleId, std::string& error);
    bool reject(int vehicleId, std::string& error);
    std::vector<Vehicle> pending() const;
    std::vector<Vehicle> vehiclesOf(int userId) const;
};


class PermitController {
    IRepository<PermitPtr>& permits; IRepository<Vehicle>& vehicles; IRepository<UserPtr>& users; INotifier& notifier;
public:
    PermitController(IRepository<PermitPtr>& p, IRepository<Vehicle>& v, IRepository<UserPtr>& u, INotifier& n)
        : permits(p), vehicles(v), users(u), notifier(n) {}
    PermitPtr issuePermit(int vehicleId, const Date& today, std::string& error);
    bool renewPermit(int permitId, const Date& today, std::string& error);
    bool suspendPermit(int permitId, std::string& error);
    bool revokePermit(int permitId, std::string& error);
    std::vector<PermitPtr> findExpiring(const Date& today, int daysAhead) const;
    int notifyExpiring(const Date& today, int daysAhead);     // FR10
    int refreshStatuses(const Date& today);                   // Active -> Expired
    std::vector<PermitPtr> permitsOfUser(int userId) const;
    std::vector<PermitPtr> allPermits() const { return permits.getAll(); }
};


class ParkingController {
    IRepository<ParkingLot>& lots;
public:
    explicit ParkingController(IRepository<ParkingLot>& l) : lots(l) {}
    bool updateOccupancy(int lotId, int occupied);            // sensor event
    bool vehicleEntered(int lotId, std::string& error);
    bool vehicleLeft(int lotId, std::string& error);
    int  availableSpaces(int lotId) const;                    // -1 if lot unknown
    std::vector<ParkingLot> allLots() const { return lots.getAll(); }
};


class GateController {
    IRepository<Vehicle>& vehicles; IRepository<PermitPtr>& permits;
    std::vector<std::string> overrideLog;
public:
    GateController(IRepository<Vehicle>& v, IRepository<PermitPtr>& p) : vehicles(v), permits(p) {}
    GateDecision validateEntry(const std::string& plate, const Date& today, std::string* reason = nullptr) const;
    GateDecision manualOverride(const std::string& plate, int securityOfficerId);   // NFR4
    const std::vector<std::string>& getOverrideLog() const { return overrideLog; }
};


class VisitorController {
    IRepository<UserPtr>& users; IRepository<Vehicle>& vehicles; IRepository<PermitPtr>& permits;
    PermitPtr createVisitorPermit(const std::string& name, const std::string& plate, const Date& day,
                                  int validDays, std::string& error);
public:
    VisitorController(IRepository<UserPtr>& u, IRepository<Vehicle>& v, IRepository<PermitPtr>& p)
        : users(u), vehicles(v), permits(p) {}
    PermitPtr preRegister(int hostId, const std::string& visitorName, const std::string& plate,
                          const Date& day, int validDays, std::string& error);
    PermitPtr registerAtGate(const std::string& visitorName, const std::string& plate,
                             const Date& day, int validDays, std::string& error);
};


class ViolationController {
    IRepository<Violation>& violations; IRepository<Fine>& fines; IRepository<Vehicle>& vehicles;
    IRepository<UserPtr>& users; INotifier& notifier; IPaymentGateway& gateway;
public:
    ViolationController(IRepository<Violation>& v, IRepository<Fine>& f, IRepository<Vehicle>& veh,
                        IRepository<UserPtr>& u, INotifier& n, IPaymentGateway& g)
        : violations(v), fines(f), vehicles(veh), users(u), notifier(n), gateway(g) {}
    static const std::map<std::string, double>& fineSchedule();        // C4: approved fine schedule
    Violation recordViolation(const std::string& plate, const std::string& type, const Date& day);
    std::optional<Fine> issueFine(int violationId, const Date& day, std::string& error);
    std::optional<Fine> processViolation(const std::string& plate, const std::string& type,
                                         const Date& day, std::string& error);   // record + fine
    bool payFine(int fineId, int userId, std::string& error);
    bool appealFine(int fineId, int userId, const Date& today, std::string& error);   // within 14 days (A6)
    bool decideAppeal(int fineId, bool accepted, std::string& error);
    std::vector<Fine> finesOf(int userId) const;
    std::vector<Fine> allFines() const { return fines.getAll(); }
    std::vector<Fine> pendingAppeals() const;
    std::vector<Violation> allViolations() const { return violations.getAll(); }
};
