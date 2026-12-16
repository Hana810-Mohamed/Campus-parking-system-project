#pragma once
#include <string>
#include "IRepository.h"
#include "../model/User.h"
#include "../model/Vehicle.h"
#include "../model/Permit.h"
#include "../model/ParkingLot.h"
#include "../model/Violation.h"

// All data of the system (Data Management requirement).
struct Repositories {
    InMemoryRepository<UserPtr>    users;
    InMemoryRepository<Vehicle>    vehicles;
    InMemoryRepository<PermitPtr>  permits;
    InMemoryRepository<ParkingLot> lots;
    InMemoryRepository<Violation>  violations;
    InMemoryRepository<Fine>       fines;
};

// Local CSV persistence: one file per entity inside `dir`.
namespace storage {
bool load(const std::string& dir, Repositories& r);   // false if no saved data was found
void save(const std::string& dir, const Repositories& r);
}
