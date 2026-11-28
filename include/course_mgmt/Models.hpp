#pragma once

#include <optional>
#include <string>

namespace course_mgmt {

enum class EnrollmentStatus {
    Registered,
    Studying,
    Completed,
    Failed,
    Cancelled
};

inline std::string statusToString(EnrollmentStatus status) {
    switch (status) {
        case EnrollmentStatus::Registered: return "Registered";
        case EnrollmentStatus::Studying:   return "Studying";
        case EnrollmentStatus::Completed:  return "Completed";
        case EnrollmentStatus::Failed:     return "Failed";
        case EnrollmentStatus::Cancelled:  return "Cancelled";
    }
    return "Unknown";
}

inline EnrollmentStatus statusFromString(const std::string& s) {
    if (s == "Registered") return EnrollmentStatus::Registered;
    if (s == "Studying")   return EnrollmentStatus::Studying;
    if (s == "Completed")  return EnrollmentStatus::Completed;
    if (s == "Failed")     return EnrollmentStatus::Failed;
    if (s == "Cancelled")  return EnrollmentStatus::Cancelled;
    return EnrollmentStatus::Registered;
}

struct Course {
    int id = 0;
    std::string title;
    std::string category;
    int durationHours = 0;
    int maxParticipants = 0;
    double price = 0.0;
};

struct Enrollment {
    int id = 0;
    int courseId = 0;
    std::string studentName;
    std::string registrationDate; // YYYY-MM-DD
    std::optional<double> finalGrade; // 0..100
    EnrollmentStatus status = EnrollmentStatus::Registered;
};

} // namespace course_mgmt
