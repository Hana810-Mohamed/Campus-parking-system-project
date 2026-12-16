#pragma once
#include <string>
#include <iostream>
// Simulated Email/SMS service (FR10).
class INotifier {
public:
    virtual ~INotifier() = default;
    virtual void send(const std::string& to, const std::string& message) = 0;
};
class ConsoleNotifier : public INotifier {
public:
    void send(const std::string& to, const std::string& message) override {
        std::cout << "  [Email/SMS to " << to << "] " << message << "\n";
    }
};
