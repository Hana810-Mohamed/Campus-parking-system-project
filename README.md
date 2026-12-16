# Smart Campus Parking & Permit Management System

## Build and run
    # with g++
    g++ -std=c++17 -O2 -o parking main.cpp app/App.cpp controller/*.cpp repository/Storage.cpp
    ./parking

    # run the automated tests
    g++ -std=c++17 -o run_tests tests/tests.cpp controller/*.cpp repository/Storage.cpp app/App.cpp
    ./run_tests

    # or with CMake
    mkdir build && cd build && cmake .. && make && ./parking && ./run_tests

Data is saved as CSV files in `data/` (delete the folder to reset to the demo data).

## Demo logins (password for all: 1234)
| Role | Email |
|---|---|
| Student | student@campus.edu |
| Staff | staff@campus.edu |
| Parking Admin | padmin@campus.edu |
| Violations Officer | vofficer@campus.edu |
| System Admin | sysadmin@campus.edu |
| Security Officer | security@campus.edu |

Demo vehicle ABC123 (student) is pre-approved with a valid permit.

## MVC structure
- model/       User (abstract) + Student/Staff/Visitor/AdminUser, Vehicle, Permit (abstract) + 3 types, ParkingLot, Violation, Fine
- view/        ConsoleView (input/output only)
- controller/  Auth, Vehicle, Permit, Parking, Gate, Visitor, Violation controllers (business logic)
- app/         App (wires views + controllers, role-based menus)
- repository/  IRepository<T>, InMemoryRepository<T>, CSV Storage
- services/    INotifier (Email/SMS), IPaymentGateway, Util (dates, strings)
- tests/       acceptance tests

## Requirement -> code
| Requirement | Where |
|---|---|
| FR1 register up to 2 vehicles, reject duplicate plates | VehicleController::registerVehicle |
| FR2 approve / reject / revoke / renew | VehicleController, PermitController |
| FR3 digital permits with start and expiry | PermitController::issuePermit, Permit classes |
| FR4, FR5 availability tracking + display | ParkingController, App::showLots |
| FR6 visitor / guest registration | VisitorController |
| FR7 gate open / deny | GateController::validateEntry |
| FR8 violations -> automatic fines | ViolationController::processViolation |
| FR9 view and pay fines (+ appeals) | ViolationController::payFine / appealFine / decideAppeal |
| FR10 email/SMS notifications | INotifier, PermitController::notifyExpiring |
| NFR2 login, roles, hashed passwords | AuthController, User::hashPassword |
| NFR3 audit logs | gate override log (GateController); extend as needed |

## SOLID
- S: each controller has one responsibility.
- O: new User / Permit types need no change in existing controllers.
- L: any User / Permit subclass can replace the base class.
- I: small interfaces (INotifier, IPaymentGateway, IRepository).
- D: controllers depend on interfaces, not concrete classes.

## Notes
- The password hash is a demo FNV-1a hash; real systems should use bcrypt/Argon2.
- Tests use a small built-in runner (no external library); convert to GoogleTest/Catch2.
