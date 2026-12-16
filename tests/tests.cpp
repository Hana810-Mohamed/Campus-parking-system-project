// Automated tests (bonus): acceptance tests derived from the functional requirements.
#include <iostream>
#include <functional>
#include <vector>
#include "../repository/Storage.h"
#include "../controller/Controllers.h"

struct RecordingNotifier : INotifier {
    std::vector<std::string> sent;
    void send(const std::string& to, const std::string& m) override { sent.push_back(to + ": " + m); }
};

static int failures = 0, checks = 0;
#define CHECK(cond) do { ++checks; if (!(cond)) { ++failures; std::cout << "    FAILED: " #cond " (line " << __LINE__ << ")\n"; } } while (0)

struct Fixture {
    Repositories r; RecordingNotifier notifier; MockPaymentGateway gateway;
    VehicleController vehicles{r.vehicles, r.users, notifier};
    PermitController permits{r.permits, r.vehicles, r.users, notifier};
    ParkingController parking{r.lots};
    GateController gate{r.vehicles, r.permits};
    VisitorController visitors{r.users, r.vehicles, r.permits};
    ViolationController violations{r.violations, r.fines, r.vehicles, r.users, notifier, gateway};
    Fixture() {
        auto s = makeUser("Student", 1, "Ali", "ali@campus.edu", "0100"); s->setPassword("pw"); r.users.add(s);
        r.users.add(makeUser("Staff", 2, "Sara", "sara@campus.edu", "0101"));
        r.lots.add(ParkingLot(1, "Main", 10));
    }
};

static std::vector<std::pair<std::string, std::function<void()>>>& registry() {
    static std::vector<std::pair<std::string, std::function<void()>>> v; return v;
}
struct Reg { Reg(const std::string& n, std::function<void()> f) { registry().push_back({n, f}); } };
#define TEST(name) static void name(); static Reg reg_##name(#name, name); static void name()

TEST(Date_utilities) {
    CHECK(util::addDays("2024-02-28", 1) == "2024-02-29");          // leap year
    CHECK(util::addDays("2026-12-31", 1) == "2027-01-01");
    CHECK(util::daysBetween("2026-01-01", "2026-01-15") == 14);
    CHECK(!util::isValidDate("2026-02-31"));
}

TEST(FR1_register_up_to_2_vehicles_and_reject_duplicate_plates) {
    Fixture f; std::string err;
    CHECK(f.vehicles.registerVehicle(1, "ABC 123", "Kia", err));
    CHECK(!f.vehicles.registerVehicle(2, "abc123", "BMW", err));    // duplicate (normalized)
    CHECK(f.vehicles.registerVehicle(1, "XYZ789", "Fiat", err));
    CHECK(!f.vehicles.registerVehicle(1, "LMN456", "Honda", err));  // third vehicle
    CHECK(err.find("limit") != std::string::npos);
}

TEST(FR2_FR3_approve_registration_and_issue_digital_permit) {
    Fixture f; std::string err;
    f.vehicles.registerVehicle(1, "ABC123", "Kia", err);
    CHECK(f.permits.issuePermit(1, "2026-09-01", err) == nullptr);  // not approved yet
    CHECK(f.vehicles.approve(1, err));
    auto p = f.permits.issuePermit(1, "2026-09-01", err);
    CHECK(p != nullptr);
    CHECK(p->category() == "Student" && p->getExpiry() == "2027-09-01");
    CHECK(f.permits.issuePermit(1, "2026-09-02", err) == nullptr);  // already active
    CHECK(f.permits.renewPermit(p->getId(), "2027-08-20", err));
    CHECK(p->getExpiry() == "2028-08-31");
    CHECK(f.permits.revokePermit(p->getId(), err));
    CHECK(!f.permits.renewPermit(p->getId(), "2027-08-20", err));
}

TEST(FR4_FR5_track_and_display_availability) {
    Fixture f; std::string err;
    CHECK(f.parking.updateOccupancy(1, 7));
    CHECK(f.parking.availableSpaces(1) == 3);
    CHECK(!f.parking.updateOccupancy(1, 11));                       // above capacity
    CHECK(f.parking.vehicleEntered(1, err) && f.parking.vehicleEntered(1, err) && f.parking.vehicleEntered(1, err));
    CHECK(!f.parking.vehicleEntered(1, err));                       // full
    CHECK(f.parking.vehicleLeft(1, err) && f.parking.availableSpaces(1) == 1);
}

TEST(FR6_visitor_registration_in_advance_and_at_gate) {
    Fixture f; std::string err;
    auto p = f.visitors.preRegister(1, "Guest", "VIS111", "2026-10-10", 1, err);
    CHECK(p != nullptr && p->getExpiry() == "2026-10-10");
    CHECK(f.gate.validateEntry("VIS111", "2026-10-10") == GateDecision::Open);
    CHECK(f.gate.validateEntry("VIS111", "2026-10-11") == GateDecision::Deny);
    auto g = f.visitors.registerAtGate("Walk-in", "VIS222", "2026-10-10", 30, err);   // clamped to 7 days
    CHECK(g != nullptr && g->getExpiry() == "2026-10-16");
    CHECK(f.visitors.preRegister(99, "X", "VIS333", "2026-10-10", 1, err) == nullptr); // unknown host
}

TEST(FR7_gate_sends_open_or_deny) {
    Fixture f; std::string err, reason;
    f.vehicles.registerVehicle(1, "ABC123", "Kia", err); f.vehicles.approve(1, err);
    f.permits.issuePermit(1, "2026-09-01", err);
    CHECK(f.gate.validateEntry("ABC123", "2026-12-01", &reason) == GateDecision::Open);
    CHECK(f.gate.validateEntry("ABC123", "2027-09-02", &reason) == GateDecision::Deny);   // expired
    CHECK(f.gate.validateEntry("ZZZ000", "2026-12-01", &reason) == GateDecision::Deny);   // unknown
    CHECK(f.gate.manualOverride("ZZZ000", 6) == GateDecision::Open);                      // NFR4
    CHECK(f.gate.getOverrideLog().size() == 1);
}

TEST(FR8_FR9_violation_creates_fine_and_user_can_pay) {
    Fixture f; std::string err;
    f.vehicles.registerVehicle(1, "ABC123", "Kia", err); f.vehicles.approve(1, err);
    auto fine = f.violations.processViolation("abc123", "No valid permit", "2026-11-01", err);
    CHECK(fine.has_value() && fine->getUserId() == 1 && fine->getStatus() == FineStatus::Unpaid);
    CHECK(fine->getAmount() == 200.0);
    CHECK(!f.violations.payFine(fine->getId(), 2, err));            // someone else's fine
    CHECK(f.violations.payFine(fine->getId(), 1, err));
    CHECK(f.violations.finesOf(1)[0].getStatus() == FineStatus::Paid);
    CHECK(!f.violations.payFine(fine->getId(), 1, err));            // cannot pay twice
    CHECK(!f.violations.processViolation("NOPLATE", "Wrong lot", "2026-11-01", err).has_value());
}

TEST(Appeals_within_14_days) {
    Fixture f; std::string err;
    f.vehicles.registerVehicle(1, "ABC123", "Kia", err); f.vehicles.approve(1, err);
    auto a = f.violations.processViolation("ABC123", "Wrong lot", "2026-11-01", err);
    auto b = f.violations.processViolation("ABC123", "Overstay", "2026-11-01", err);
    CHECK(f.violations.appealFine(a->getId(), 1, "2026-11-15", err));
    CHECK(!f.violations.appealFine(b->getId(), 1, "2026-11-16", err));   // day 15: too late
    CHECK(f.violations.decideAppeal(a->getId(), true, err));
    CHECK(f.violations.allFines()[0].getStatus() == FineStatus::Cancelled);
}

TEST(FR10_notifications_for_expiry_and_fines) {
    Fixture f; std::string err;
    f.vehicles.registerVehicle(1, "ABC123", "Kia", err); f.vehicles.approve(1, err);
    f.permits.issuePermit(1, "2026-01-01", err);                     // expires 2027-01-01
    f.notifier.sent.clear();
    CHECK(f.permits.notifyExpiring("2026-12-20", 30) == 1);
    CHECK(f.notifier.sent.size() == 1 && f.notifier.sent[0].find("expires on 2027-01-01") != std::string::npos);
    CHECK(f.permits.notifyExpiring("2026-06-01", 30) == 0);
    f.notifier.sent.clear();
    f.violations.processViolation("ABC123", "Overstay", "2026-12-01", err);
    CHECK(!f.notifier.sent.empty());
    CHECK(f.permits.refreshStatuses("2027-02-01") == 1);
}

TEST(Security_login_and_role_based_access) {
    Fixture f; AuthController auth(f.r.users);
    CHECK(auth.login("ali@campus.edu", "pw") != nullptr);
    CHECK(auth.login("ali@campus.edu", "wrong") == nullptr);
    auto student = f.r.users.findById(1);
    CHECK(AuthController::canPerform(**student, "pay_fine"));
    CHECK(!AuthController::canPerform(**student, "approve_vehicle"));
    CHECK((*student)->getPasswordHash() != "pw");                    // stored hashed
}

TEST(Data_persistence_roundtrip) {
    Fixture f; std::string err;
    f.vehicles.registerVehicle(1, "ABC123", "Kia", err); f.vehicles.approve(1, err);
    f.permits.issuePermit(1, "2026-09-01", err);
    f.violations.processViolation("ABC123", "Overstay", "2026-11-01", err);
    storage::save("/tmp/parking_test_data", f.r);
    Repositories loaded;
    CHECK(storage::load("/tmp/parking_test_data", loaded));
    CHECK(loaded.users.getAll().size() == 2 && loaded.vehicles.getAll().size() == 1);
    CHECK(loaded.permits.getAll().size() == 1 && loaded.fines.getAll().size() == 1);
    CHECK(loaded.users.findById(1).value()->checkPassword("pw"));
}

int main() {
    for (auto& t : registry()) {
        int before = failures; t.second();
        std::cout << (failures == before ? "[PASS] " : "[FAIL] ") << t.first << "\n";
    }
    std::cout << "\n" << (checks - failures) << "/" << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
