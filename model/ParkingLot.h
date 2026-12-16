#pragma once
#include <string>

class ParkingLot {
    int id; std::string name; int capacity, occupied = 0;
public:
    ParkingLot(int id, std::string name, int capacity)
        : id(id), name(std::move(name)), capacity(capacity) {}
    int getId() const { return id; }
    const std::string& getName() const { return name; }
    int getCapacity() const { return capacity; }
    int getOccupied() const { return occupied; }
    int available() const { return capacity - occupied; }
    bool isFull() const { return occupied >= capacity; }
    void setOccupied(int n) { occupied = n < 0 ? 0 : (n > capacity ? capacity : n); }
};
