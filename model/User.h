#pragma once
#include <string>
#include <memory>
#include <cstdint>
// Abstraction + Inheritance + Polymorphism: role() and maxVehicles() differ per subclass.
class User {
protected:
    int id; std::string name, email, phone, pwdHash;
public:
    User(int id, std::string name, std::string email, std::string phone)
        : id(id), name(std::move(name)), email(std::move(email)), phone(std::move(phone)) {}
    virtual ~User() = default;
    virtual std::string role() const = 0;
    virtual int maxVehicles() const { return 2; }          // A4: up to 2 vehicles

    // FNV-1a 64-bit demo hash (passwords are never stored in plain text).
    // For a real deployment use bcrypt/Argon2 instead.
    static std::string hashPassword(const std::string& p) {
        std::uint64_t h = 1469598103934665603ULL;
        for (unsigned char c : p) { h ^= c; h *= 1099511628211ULL; }
        return std::to_string(h);
    }
    void setPassword(const std::string& p) { pwdHash = hashPassword(p); }
    void setPasswordHash(const std::string& h) { pwdHash = h; }
    const std::string& getPasswordHash() const { return pwdHash; }
    bool checkPassword(const std::string& p) const { return !pwdHash.empty() && pwdHash == hashPassword(p); }

    int getId() const { return id; }
    const std::string& getName() const { return name; }
    const std::string& getEmail() const { return email; }
    const std::string& getPhone() const { return phone; }
};
using UserPtr = std::shared_ptr<User>;

class Student : public User {
public: using User::User; std::string role() const override { return "Student"; }
};
class Staff : public User {
public: using User::User; std::string role() const override { return "Staff"; }
};
class Visitor : public User {
public: using User::User;
    std::string role() const override { return "Visitor"; }
    int maxVehicles() const override { return 1; }
};
// ParkingAdmin, ViolationsOfficer, SystemAdmin, SecurityOfficer
class AdminUser : public User {
    std::string roleName;
public:
    AdminUser(int id, std::string n, std::string e, std::string p, std::string roleName)
        : User(id, std::move(n), std::move(e), std::move(p)), roleName(std::move(roleName)) {}
    std::string role() const override { return roleName; }
};

inline UserPtr makeUser(const std::string& role, int id, const std::string& n,
                        const std::string& e, const std::string& p) {
    if (role == "Student") return std::make_shared<Student>(id, n, e, p);
    if (role == "Staff")   return std::make_shared<Staff>(id, n, e, p);
    if (role == "Visitor") return std::make_shared<Visitor>(id, n, e, p);
    return std::make_shared<AdminUser>(id, n, e, p, role);
}
