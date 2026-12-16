#include "Storage.h"
#include <filesystem>
#include <fstream>
#include "../services/Util.h"

namespace {
std::vector<std::vector<std::string>> readCsv(const std::string& path) {
    std::vector<std::vector<std::string>> rows; std::ifstream in(path); std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty()) rows.push_back(util::split(line, ','));
    }
    return rows;
}
}

namespace storage {

bool load(const std::string& dir, Repositories& r) {
    r.users.clear(); r.vehicles.clear(); r.permits.clear(); r.lots.clear(); r.violations.clear(); r.fines.clear();
    for (auto& c : readCsv(dir + "/users.csv")) try {
        if (c.size() < 6) continue;
        auto u = makeUser(c[1], std::stoi(c[0]), c[2], c[3], c[4]); u->setPasswordHash(c[5]); r.users.add(u);
    } catch (...) {}
    for (auto& c : readCsv(dir + "/vehicles.csv")) try {
        if (c.size() < 5) continue;
        Vehicle v(std::stoi(c[0]), c[1], c[2], std::stoi(c[3])); v.setStatus((RegStatus)std::stoi(c[4])); r.vehicles.add(v);
    } catch (...) {}
    for (auto& c : readCsv(dir + "/permits.csv")) try {
        if (c.size() < 7) continue;
        auto p = makePermit(c[1], std::stoi(c[0]), std::stoi(c[2]), std::stoi(c[3]), c[4], c[5]);
        p->setStatus((PermitStatus)std::stoi(c[6])); r.permits.add(p);
    } catch (...) {}
    for (auto& c : readCsv(dir + "/lots.csv")) try {
        if (c.size() < 4) continue;
        ParkingLot l(std::stoi(c[0]), c[1], std::stoi(c[2])); l.setOccupied(std::stoi(c[3])); r.lots.add(l);
    } catch (...) {}
    for (auto& c : readCsv(dir + "/violations.csv")) try {
        if (c.size() < 4) continue;
        r.violations.add(Violation(std::stoi(c[0]), c[1], c[2], c[3]));
    } catch (...) {}
    for (auto& c : readCsv(dir + "/fines.csv")) try {
        if (c.size() < 6) continue;
        Fine f(std::stoi(c[0]), std::stoi(c[1]), std::stoi(c[2]), std::stod(c[3]), c[4]);
        f.setStatus((FineStatus)std::stoi(c[5])); r.fines.add(f);
    } catch (...) {}
    return !r.users.getAll().empty();
}

void save(const std::string& dir, const Repositories& r) {
    std::filesystem::create_directories(dir);
    { std::ofstream o(dir + "/users.csv");
      for (auto& u : r.users.getAll()) o << u->getId() << ',' << u->role() << ',' << util::clean(u->getName()) << ','
          << util::clean(u->getEmail()) << ',' << util::clean(u->getPhone()) << ',' << u->getPasswordHash() << '\n'; }
    { std::ofstream o(dir + "/vehicles.csv");
      for (auto& v : r.vehicles.getAll()) o << v.getId() << ',' << v.getPlate() << ',' << util::clean(v.getModel()) << ','
          << v.getOwnerId() << ',' << (int)v.getStatus() << '\n'; }
    { std::ofstream o(dir + "/permits.csv");
      for (auto& p : r.permits.getAll()) o << p->getId() << ',' << p->category() << ',' << p->getVehicleId() << ','
          << p->getUserId() << ',' << p->getStart() << ',' << p->getExpiry() << ',' << (int)p->getStatus() << '\n'; }
    { std::ofstream o(dir + "/lots.csv");
      for (auto& l : r.lots.getAll()) o << l.getId() << ',' << util::clean(l.getName()) << ',' << l.getCapacity() << ',' << l.getOccupied() << '\n'; }
    { std::ofstream o(dir + "/violations.csv");
      for (auto& v : r.violations.getAll()) o << v.getId() << ',' << v.getPlate() << ',' << util::clean(v.getType()) << ',' << v.getDate() << '\n'; }
    { std::ofstream o(dir + "/fines.csv");
      for (auto& f : r.fines.getAll()) o << f.getId() << ',' << f.getViolationId() << ',' << f.getUserId() << ','
          << f.getAmount() << ',' << f.getIssued() << ',' << (int)f.getStatus() << '\n'; }
}
} // namespace storage
