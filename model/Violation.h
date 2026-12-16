#pragma once
#include "Types.h"

class Violation {
    int id; std::string plate, type; Date date;
public:
    Violation(int id, std::string plate, std::string type, Date date)
        : id(id), plate(std::move(plate)), type(std::move(type)), date(std::move(date)) {}
    int getId() const { return id; }
    const std::string& getPlate() const { return plate; }
    const std::string& getType() const { return type; }
    const Date& getDate() const { return date; }
};
class Fine {
    int id, violationId, userId; double amount; Date issued; FineStatus status = FineStatus::Unpaid;
public:
    Fine(int id, int violationId, int userId, double amount, Date issued)
        : id(id), violationId(violationId), userId(userId), amount(amount), issued(std::move(issued)) {}
    int getId() const { return id; }
    int getViolationId() const { return violationId; }
    int getUserId() const { return userId; }
    double getAmount() const { return amount; }
    const Date& getIssued() const { return issued; }   // A6: appeal within 14 days
    FineStatus getStatus() const { return status; }
    void setStatus(FineStatus s) { status = s; }
};
