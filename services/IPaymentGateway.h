#pragma once
// External payment gateway (out of scope of the system itself, Section 2).
class IPaymentGateway {
public:
    virtual ~IPaymentGateway() = default;
    virtual bool charge(int userId, double amount) = 0;
};
class MockPaymentGateway : public IPaymentGateway {
public:
    bool charge(int, double amount) override { return amount > 0; }
};
