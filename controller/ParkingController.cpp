#include "Controllers.h"

bool ParkingController::updateOccupancy(int lotId, int occupied) {
    auto lot = lots.findById(lotId);
    if (!lot || occupied < 0 || occupied > lot->getCapacity()) return false;
    lot->setOccupied(occupied); return lots.update(*lot);
}

bool ParkingController::vehicleEntered(int lotId, std::string& error) {
    auto lot = lots.findById(lotId);
    if (!lot) { error = "Lot not found"; return false; }
    if (lot->isFull()) { error = "Lot is full"; return false; }
    lot->setOccupied(lot->getOccupied() + 1); return lots.update(*lot);
}

bool ParkingController::vehicleLeft(int lotId, std::string& error) {
    auto lot = lots.findById(lotId);
    if (!lot) { error = "Lot not found"; return false; }
    if (lot->getOccupied() == 0) { error = "Lot is already empty"; return false; }
    lot->setOccupied(lot->getOccupied() - 1); return lots.update(*lot);
}

int ParkingController::availableSpaces(int lotId) const {
    auto lot = lots.findById(lotId);
    return lot ? lot->available() : -1;
}
