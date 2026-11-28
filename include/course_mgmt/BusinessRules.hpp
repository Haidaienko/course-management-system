#pragma once

#include "course_mgmt/Models.hpp"
#include "course_mgmt/Repository.hpp"

namespace course_mgmt {

class BusinessRuleValidator {
public:
    BusinessRuleValidator(CourseRepository& courseRepo, EnrollmentRepository& enrollmentRepo);

    // Правило 1: Реєстрація можлива лише за наявності вільних місць
    void validateAvailableSeats(int courseId) const;

    // Правило 2: Один слухач не може бути зареєстрований на той самий курс більше одного разу
    void validateNoDuplicateEnrollment(int courseId, const std::string& studentName) const;

    // Правило 3: Підсумкова оцінка вноситься лише для слухача, який завершив навчання, у межах 0..100
    void validateFinalGrade(const Enrollment& enrollment, double grade) const;

private:
    CourseRepository& courseRepo_;
    EnrollmentRepository& enrollmentRepo_;
};

} // namespace course_mgmt
