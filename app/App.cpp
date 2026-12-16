#include "App.h"
#include <sstream>

App::App(const std::string& dir)
    : dataDir(dir),
      auth(repos.users),
      vehicleCtl(repos.vehicles, repos.users, notifier),
      permitCtl(repos.permits, repos.vehicles, repos.users, notifier),
      parkingCtl(repos.lots),
      gateCtl(repos.vehicles, repos.permits),
      visitorCtl(repos.users, repos.vehicles, repos.permits),
      violationCtl(repos.violations, repos.fines, repos.vehicles, repos.users, notifier, gateway) {
    if (!storage::load(dataDir, repos)) seed();
}

void App::seed() {
    auto add = [&](const std::string& role, const std::string& name, const std::string& email, const std::string& phone) {
        auto u = makeUser(role, repos.users.nextId(), name, email, phone); u->setPassword("1234"); repos.users.add(u);
    };
    add("Student", "Ali Hassan", "student@campus.edu", "01000000001");
    add("Staff", "Dr. Sara Ahmed", "staff@campus.edu", "01000000002");
    add("ParkingAdmin", "Parking Admin", "padmin@campus.edu", "01000000003");
    add("ViolationsOfficer", "Violations Officer", "vofficer@campus.edu", "01000000004");
    add("SystemAdmin", "System Admin", "sysadmin@campus.edu", "01000000005");
    add("SecurityOfficer", "Security Officer", "security@campus.edu", "01000000006");
    repos.lots.add(ParkingLot(1, "Main Lot", 50));
    repos.lots.add(ParkingLot(2, "Engineering Lot", 30));
    repos.lots.add(ParkingLot(3, "Library Lot", 20));
    std::string err;                                   // one approved demo vehicle with a permit
    vehicleCtl.registerVehicle(1, "ABC123", "Toyota Corolla", err);
    vehicleCtl.approve(1, err);
    permitCtl.issuePermit(1, util::today(), err);
    save();
}

bool App::need(const User& u, const char* action) const {
    if (AuthController::canPerform(u, action)) return true;
    view.line("Access denied for your role."); return false;
}

Date App::promptDate(const std::string& label) const {
    std::string s = view.prompt(label + " [Enter = today]");
    return s.empty() ? util::today() : s;
}

std::string App::plateOf(int vehicleId) const {
    auto v = repos.vehicles.findById(vehicleId); return v ? v->getPlate() : "?";
}
std::string App::userName(int userId) const {
    auto u = repos.users.findById(userId); return u ? (*u)->getName() : "?";
}

void App::showVehicles(const std::vector<Vehicle>& list) const {
    std::vector<std::vector<std::string>> rows;
    for (auto& v : list) rows.push_back({std::to_string(v.getId()), v.getPlate(), v.getModel(), userName(v.getOwnerId()), toString(v.getStatus())});
    view.table({"ID", "Plate", "Model", "Owner", "Status"}, rows);
}
void App::showPermits(const std::vector<PermitPtr>& list) const {
    std::vector<std::vector<std::string>> rows;
    for (auto& p : list) rows.push_back({std::to_string(p->getId()), plateOf(p->getVehicleId()), p->category(),
                                         p->getStart(), p->getExpiry(), toString(p->getStatus())});
    view.table({"ID", "Plate", "Type", "Start", "Expiry", "Status"}, rows);
}
void App::showLots() const {
    std::vector<std::vector<std::string>> rows;
    for (auto& l : parkingCtl.allLots())
        rows.push_back({std::to_string(l.getId()), l.getName(), std::to_string(l.getOccupied()) + "/" + std::to_string(l.getCapacity()),
                        std::to_string(l.available()), l.isFull() ? "FULL" : "Available"});
    view.table({"ID", "Lot", "Occupied", "Free", "Status"}, rows);
}
void App::showFines(const std::vector<Fine>& list) const {
    std::vector<std::vector<std::string>> rows;
    for (auto& f : list) {
        auto v = repos.violations.findById(f.getViolationId());
        rows.push_back({std::to_string(f.getId()), v ? v->getType() : "?", v ? v->getPlate() : "?", userName(f.getUserId()),
                        std::to_string((int)f.getAmount()), f.getIssued(), toString(f.getStatus())});
    }
    view.table({"ID", "Violation", "Plate", "User", "Amount", "Issued", "Status"}, rows);
}

void App::run() {
    try {
        while (true) {
            int c = view.menu("Smart Campus Parking & Permit Management", {"Login"});
            if (c == 0) break;
            if (c == 1) loginFlow();
        }
    } catch (const InputClosed&) {}
    save();
    view.line("\nData saved. Goodbye.");
}

void App::loginFlow() {
    std::string email = view.prompt("Email");
    std::string pass = view.prompt("Password");
    UserPtr u = auth.login(email, pass);
    if (!u) { view.line("Invalid email or password."); return; }
    int expired = permitCtl.refreshStatuses(util::today());
    view.line("Welcome, " + u->getName() + " (" + u->role() + ")." + (expired ? "  " + std::to_string(expired) + " permit(s) expired." : ""));
    std::string r = u->role();
    if (r == "Student" || r == "Staff") memberMenu(*u);
    else if (r == "ParkingAdmin") adminMenu(*u);
    else if (r == "SecurityOfficer") securityMenu(*u);
    else if (r == "ViolationsOfficer") officerMenu(*u);
    else if (r == "SystemAdmin") sysAdminMenu(*u);
    save();
}

void App::memberMenu(User& u) {
    while (true) {
        int c = view.menu(u.role() + " menu", {"Register a vehicle", "My vehicles", "My permits", "Parking availability",
                                               "Pre-register a visitor", "My fines", "Pay a fine", "Appeal a fine"});
        if (c == 0) return;
        std::string err;
        switch (c) {
        case 1: if (!need(u, "register_vehicle")) break;
            { std::string plate = view.prompt("Plate number");      // prompts must run in this order
              std::string model = view.prompt("Vehicle model");
              if (vehicleCtl.registerVehicle(u.getId(), plate, model, err))
                  view.line("Submitted. An administrator will review your request.");
              else view.line("Error: " + err); }
            break;
        case 2: if (need(u, "view_my_vehicles")) showVehicles(vehicleCtl.vehiclesOf(u.getId())); break;
        case 3: if (need(u, "view_my_permits")) showPermits(permitCtl.permitsOfUser(u.getId())); break;
        case 4: if (need(u, "view_availability")) showLots(); break;
        case 5: if (!need(u, "preregister_visitor")) break; {
            std::string name = view.prompt("Visitor name"), plate = view.prompt("Visitor plate number");
            Date day = promptDate("Visit date (YYYY-MM-DD)");
            int days = view.promptInt("Days valid (1-7)");
            auto p = visitorCtl.preRegister(u.getId(), name, plate, day, days < 1 ? 1 : days, err);
            view.line(p ? "Visitor registered. Temporary permit #" + std::to_string(p->getId()) + " valid until " + p->getExpiry() + "."
                        : "Error: " + err); }
            break;
        case 6: if (need(u, "view_my_fines")) showFines(violationCtl.finesOf(u.getId())); break;
        case 7: if (!need(u, "pay_fine")) break;
            if (violationCtl.payFine(view.promptInt("Fine ID"), u.getId(), err)) view.line("Fine paid. Thank you.");
            else view.line("Error: " + err);
            break;
        case 8: if (!need(u, "appeal_fine")) break;
            if (violationCtl.appealFine(view.promptInt("Fine ID"), u.getId(), util::today(), err)) view.line("Appeal submitted for review.");
            else view.line("Error: " + err);
            break;
        }
        save();
    }
}

void App::adminMenu(User& u) {
    while (true) {
        int c = view.menu("Parking Administrator menu",
            {"Pending vehicle registrations", "Approve a registration (and issue permit)", "Reject a registration", "All permits",
             "Renew a permit", "Suspend a permit", "Revoke a permit", "Send expiry reminders", "Parking availability", "Summary report"});
        if (c == 0) return;
        std::string err; Date today = util::today();
        switch (c) {
        case 1: if (need(u, "approve_vehicle")) showVehicles(vehicleCtl.pending()); break;
        case 2: if (!need(u, "approve_vehicle")) break; {
            int id = view.promptInt("Vehicle ID");
            if (!vehicleCtl.approve(id, err)) { view.line("Error: " + err); break; }
            auto p = permitCtl.issuePermit(id, today, err);
            view.line(p ? "Approved. Permit #" + std::to_string(p->getId()) + " issued until " + p->getExpiry() + "." : "Approved, but: " + err); }
            break;
        case 3: if (need(u, "approve_vehicle")) view.line(vehicleCtl.reject(view.promptInt("Vehicle ID"), err) ? "Rejected." : "Error: " + err); break;
        case 4: if (need(u, "manage_permits")) showPermits(permitCtl.allPermits()); break;
        case 5: if (need(u, "manage_permits")) view.line(permitCtl.renewPermit(view.promptInt("Permit ID"), today, err) ? "Permit renewed." : "Error: " + err); break;
        case 6: if (need(u, "manage_permits")) view.line(permitCtl.suspendPermit(view.promptInt("Permit ID"), err) ? "Permit suspended." : "Error: " + err); break;
        case 7: if (need(u, "manage_permits")) view.line(permitCtl.revokePermit(view.promptInt("Permit ID"), err) ? "Permit revoked." : "Error: " + err); break;
        case 8: if (!need(u, "send_reminders")) break; {
            int d = view.promptInt("Notify permits expiring within how many days"); if (d < 1) d = 30;
            view.line(std::to_string(permitCtl.notifyExpiring(today, d)) + " reminder(s) sent."); }
            break;
        case 9: if (need(u, "view_availability")) showLots(); break;
        case 10: if (!need(u, "view_reports")) break; {
            int active = 0; for (auto& p : permitCtl.allPermits()) if (p->isValid(today)) ++active;
            double unpaid = 0; for (auto& f : violationCtl.allFines()) if (f.getStatus() == FineStatus::Unpaid) unpaid += f.getAmount();
            view.line("Pending registrations : " + std::to_string(vehicleCtl.pending().size()));
            view.line("Active permits        : " + std::to_string(active));
            view.line("Violations recorded   : " + std::to_string(violationCtl.allViolations().size()));
            view.line("Unpaid fines total    : " + std::to_string((int)unpaid) + " EGP"); }
            break;
        }
        save();
    }
}

void App::securityMenu(User& u) {
    while (true) {
        int c = view.menu("Security Officer menu",
            {"Gate check (validate permit)", "Manual gate override", "Record a violation", "Register visitor at gate",
             "Vehicle entered a lot", "Vehicle left a lot", "Set lot occupancy (sensor)", "Parking availability"});
        if (c == 0) return;
        std::string err; Date today = util::today();
        switch (c) {
        case 1: if (!need(u, "validate_gate")) break; {
            std::string reason;
            auto d = gateCtl.validateEntry(view.prompt("Plate number"), today, &reason);
            view.line(std::string(d == GateDecision::Open ? "GATE OPEN" : "GATE DENIED") + " - " + reason); }
            break;
        case 2: if (!need(u, "manual_override")) break;
            gateCtl.manualOverride(view.prompt("Plate number"), u.getId()); view.line("GATE OPEN (manual override logged)."); break;
        case 3: if (!need(u, "record_violation")) break; {
            std::string plate = view.prompt("Plate number");
            std::vector<std::string> types; int i = 1;
            for (auto& kv : ViolationController::fineSchedule()) { view.line(std::to_string(i++) + ". " + kv.first + " (" + std::to_string((int)kv.second) + " EGP)"); types.push_back(kv.first); }
            int t = view.promptInt("Violation type");
            if (t < 1 || t > (int)types.size()) { view.line("Invalid type."); break; }
            auto f = violationCtl.processViolation(plate, types[t - 1], today, err);
            view.line(f ? "Violation recorded. Fine #" + std::to_string(f->getId()) + " issued." : "Violation recorded, but: " + err); }
            break;
        case 4: if (!need(u, "register_visitor_gate")) break; {
            std::string name = view.prompt("Visitor name"), plate = view.prompt("Plate number");
            int days = view.promptInt("Days valid (1-7)");
            auto p = visitorCtl.registerAtGate(name, plate, today, days < 1 ? 1 : days, err);
            view.line(p ? "Temporary permit #" + std::to_string(p->getId()) + " valid until " + p->getExpiry() + "." : "Error: " + err); }
            break;
        case 5: if (need(u, "update_occupancy")) view.line(parkingCtl.vehicleEntered(view.promptInt("Lot ID"), err) ? "Occupancy updated." : "Error: " + err); break;
        case 6: if (need(u, "update_occupancy")) view.line(parkingCtl.vehicleLeft(view.promptInt("Lot ID"), err) ? "Occupancy updated." : "Error: " + err); break;
        case 7: if (!need(u, "update_occupancy")) break; {
            int lot = view.promptInt("Lot ID"), n = view.promptInt("Occupied spaces");
            view.line(parkingCtl.updateOccupancy(lot, n) ? "Occupancy updated." : "Error: invalid lot or value"); }
            break;
        case 8: if (need(u, "view_availability")) showLots(); break;
        }
        save();
    }
}

void App::officerMenu(User& u) {
    while (true) {
        int c = view.menu("Violations Officer menu", {"All fines", "Pending appeals", "Decide an appeal", "Parking availability"});
        if (c == 0) return;
        std::string err;
        switch (c) {
        case 1: if (need(u, "review_fines")) showFines(violationCtl.allFines()); break;
        case 2: if (need(u, "review_fines")) showFines(violationCtl.pendingAppeals()); break;
        case 3: if (!need(u, "decide_appeal")) break; {
            int id = view.promptInt("Fine ID");
            bool accept = view.confirm("Accept the appeal?");
            view.line(violationCtl.decideAppeal(id, accept, err) ? "Decision recorded." : "Error: " + err); }
            break;
        case 4: if (need(u, "view_availability")) showLots(); break;
        }
        save();
    }
}

void App::sysAdminMenu(User& u) {
    while (true) {
        int c = view.menu("System Administrator menu", {"List users", "Add a user", "Reset a password"});
        if (c == 0) return;
        if (!need(u, "manage_users")) continue;
        switch (c) {
        case 1: {
            std::vector<std::vector<std::string>> rows;
            for (auto& x : repos.users.getAll()) rows.push_back({std::to_string(x->getId()), x->getName(), x->role(), x->getEmail()});
            view.table({"ID", "Name", "Role", "Email"}, rows); }
            break;
        case 2: {
            const std::vector<std::string> roles = {"Student", "Staff", "ParkingAdmin", "ViolationsOfficer", "SystemAdmin", "SecurityOfficer"};
            for (size_t i = 0; i < roles.size(); ++i) view.line(std::to_string(i + 1) + ". " + roles[i]);
            int r = view.promptInt("Role");
            if (r < 1 || r > (int)roles.size()) { view.line("Invalid role."); break; }
            std::string name = view.prompt("Name"), email = view.prompt("Email"), phone = view.prompt("Phone"), pass = view.prompt("Initial password");
            if (name.empty() || email.empty() || pass.empty()) { view.line("Name, email and password are required."); break; }
            for (auto& x : repos.users.getAll()) if (x->getEmail() == email) { view.line("Email already in use."); email.clear(); break; }
            if (email.empty()) break;
            auto nu = makeUser(roles[r - 1], repos.users.nextId(), name, email, phone); nu->setPassword(pass); repos.users.add(nu);
            view.line("User created with ID " + std::to_string(nu->getId()) + "."); }
            break;
        case 3: {
            int id = view.promptInt("User ID"); auto x = repos.users.findById(id);
            if (!x) { view.line("User not found."); break; }
            std::string pass = view.prompt("New password");
            if (pass.empty()) { view.line("Password cannot be empty."); break; }
            (*x)->setPassword(pass); view.line("Password updated."); }
            break;
        }
        save();
    }
}
