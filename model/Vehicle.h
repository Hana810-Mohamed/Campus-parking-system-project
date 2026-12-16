#pragma once
#include "Types.h"

class Vehicle {
    int id; std::string plate, model; int ownerId; RegStatus status = RegStatus::Pending;
public:
    Vehicle(int id, std::string plate, std::string model, int ownerId)
        : id(id), plate(std::move(plate)), model(std::move(model)), ownerId(ownerId) {}
    int getId() const { return id; }
    const std::string& getPlate() const { return plate; }
    const std::string& getModel() const { return model; }
    int getOwnerId() const { return ownerId; }
    RegStatus getStatus() const { return status; }
    void setStatus(RegStatus s) { status = s; }
};
