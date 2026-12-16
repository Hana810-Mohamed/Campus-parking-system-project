#pragma once
#include <string>

using Date = std::string;
enum class RegStatus    { Pending, Approved, Rejected };
enum class PermitStatus { Active, Expired, Suspended, Revoked };
enum class FineStatus   { Unpaid, Paid, Appealed, Cancelled };
enum class GateDecision { Open, Deny };

inline std::string toString(RegStatus s) {
    switch (s) { case RegStatus::Pending: return "Pending"; case RegStatus::Approved: return "Approved"; default: return "Rejected"; }
}
inline std::string toString(PermitStatus s) {
    switch (s) { case PermitStatus::Active: return "Active"; case PermitStatus::Expired: return "Expired";
                 case PermitStatus::Suspended: return "Suspended"; default: return "Revoked"; }
}
inline std::string toString(FineStatus s) {
    switch (s) { case FineStatus::Unpaid: return "Unpaid"; case FineStatus::Paid: return "Paid";
                 case FineStatus::Appealed: return "Appealed"; default: return "Cancelled"; }
}
