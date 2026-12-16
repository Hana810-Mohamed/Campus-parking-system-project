#pragma once
#include <memory>
#include "Types.h"

class Permit {
protected:
    int id, vehicleId, userId; Date start, expiry; PermitStatus status = PermitStatus::Active;
public:
    Permit(int id, int vehicleId, int userId, Date start, Date expiry)
        : id(id), vehicleId(vehicleId), userId(userId), start(std::move(start)), expiry(std::move(expiry)) {}
    virtual ~Permit() = default;
    virtual int validityDays() const = 0;         
    virtual std::string category() const = 0;
    bool isValid(const Date& today) const {
        return status == PermitStatus::Active && today >= start && today <= expiry;
    }
    int getId() const { return id; }
    int getVehicleId() const { return vehicleId; }
    int getUserId() const { return userId; }
    const Date& getStart() const { return start; }
    const Date& getExpiry() const { return expiry; }
    PermitStatus getStatus() const { return status; }
    void setStatus(PermitStatus s) { status = s; }
    void setExpiry(const Date& d) { expiry = d; }
};
using PermitPtr = std::shared_ptr<Permit>;

class StudentPermit : public Permit {
public: using Permit::Permit;
    int validityDays() const override { return 365; }
    std::string category() const override { return "Student"; }
};
class StaffPermit : public Permit {
public: using Permit::Permit;
    int validityDays() const override { return 365; }
    std::string category() const override { return "Staff"; }
};
class VisitorPermit : public Permit {
public: using Permit::Permit;
    int validityDays() const override { return 7; }
    std::string category() const override { return "Visitor"; }
};
inline PermitPtr makePermit(const std::string& category, int id, int vehicleId, int userId,
                            const Date& start, const Date& expiry) {
    if (category == "Student") return std::make_shared<StudentPermit>(id, vehicleId, userId, start, expiry);
    if (category == "Visitor") return std::make_shared<VisitorPermit>(id, vehicleId, userId, start, expiry);
    return std::make_shared<StaffPermit>(id, vehicleId, userId, start, expiry);
}
