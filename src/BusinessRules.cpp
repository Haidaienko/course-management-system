#include "course_mgmt/BusinessRules.hpp"
#include "course_mgmt/Exceptions.hpp"
#include <algorithm>

namespace course_mgmt {

BusinessRuleValidator::BusinessRuleValidator(CourseRepository& courseRepo,
                                             EnrollmentRepository& enrollmentRepo)
    : courseRepo_(courseRepo), enrollmentRepo_(enrollmentRepo) {}

void BusinessRuleValidator::validateAvailableSeats(int courseId) const {
    auto courseOpt = courseRepo_.getById(courseId);
    if (!courseOpt.has_value()) {
        throw BusinessRuleException("Курс з ID=" + std::to_string(courseId) + " не існує");
    }

    auto existing = enrollmentRepo_.findByCriteria(courseId, std::nullopt, std::nullopt);
    long activeCount = std::count_if(existing.begin(), existing.end(), [](const Enrollment& e) {
        return e.status != EnrollmentStatus::Cancelled;
    });

    if (activeCount >= courseOpt->maxParticipants) {
        throw BusinessRuleException("На курсі '" + courseOpt->title + "' немає вільних місць");
    }
}

void BusinessRuleValidator::validateNoDuplicateEnrollment(int courseId,
                                                        const std::string& studentName) const {
    auto existing = enrollmentRepo_.findByCriteria(courseId, std::nullopt, studentName);
    bool hasDuplicate = std::any_of(existing.begin(), existing.end(), [](const Enrollment& e) {
        return e.status != EnrollmentStatus::Cancelled;
    });

    if (hasDuplicate) {
        throw BusinessRuleException("Слухач '" + studentName +
                                    "' уже зареєстрований на курс ID=" + std::to_string(courseId));
    }
}

void BusinessRuleValidator::validateFinalGrade(const Enrollment& enrollment, double grade) const {
    if (enrollment.status != EnrollmentStatus::Completed) {
        throw BusinessRuleException(
            "Підсумкову оцінку можна внести лише для слухача зі статусом Completed");
    }
    if (grade < 0.0 || grade > 100.0) {
        throw BusinessRuleException(
            "Підсумкова оцінка повинна перебувати в межах шкали від 0 до 100");
    }
}

} // namespace course_mgmt
