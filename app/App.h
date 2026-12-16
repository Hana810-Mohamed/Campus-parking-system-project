#pragma once
#include <string>
#include "../repository/Storage.h"
#include "../controller/Controllers.h"
#include "../view/ConsoleView.h"

// Application shell: wires views + controllers and runs the role-based menus.
class App {
    std::string dataDir;
    Repositories repos;
    ConsoleNotifier notifier;
    MockPaymentGateway gateway;
    ConsoleView view;
    AuthController auth;
    VehicleController vehicleCtl;
    PermitController permitCtl;
    ParkingController parkingCtl;
    GateController gateCtl;
    VisitorController visitorCtl;
    ViolationController violationCtl;

    void seed();
    void save() const { storage::save(dataDir, repos); }
    Date promptDate(const std::string& label) const;
    bool need(const User& u, const char* action) const;

    void loginFlow();
    void memberMenu(User& u);
    void adminMenu(User& u);
    void securityMenu(User& u);
    void officerMenu(User& u);
    void sysAdminMenu(User& u);

    void showVehicles(const std::vector<Vehicle>& list) const;
    void showPermits(const std::vector<PermitPtr>& list) const;
    void showLots() const;
    void showFines(const std::vector<Fine>& list) const;
    std::string plateOf(int vehicleId) const;
    std::string userName(int userId) const;
public:
    explicit App(const std::string& dir);
    void run();
};
