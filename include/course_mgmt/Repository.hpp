#pragma once

#include "course_mgmt/DatabaseManager.hpp"
#include "course_mgmt/Models.hpp"
#include <optional>
#include <string>
#include <vector>

namespace course_mgmt {

class CourseRepository {
public:
    explicit CourseRepository(DatabaseManager& db);

    int add(const Course& course);
    std::optional<Course> getById(int id);
    std::vector<Course> getAll();
    std::vector<Course> findByCriteria(const std::optional<std::string>& category,
                                       std::optional<double> maxPrice);
    bool remove(int id);

private:
    DatabaseManager& db_;
};

class EnrollmentRepository {
public:
    explicit EnrollmentRepository(DatabaseManager& db);

    int add(const Enrollment& enrollment);
    std::optional<Enrollment> getById(int id);
    std::vector<Enrollment> getAll();
    std::vector<Enrollment> findByCriteria(std::optional<int> courseId,
                                           std::optional<EnrollmentStatus> status,
                                           const std::optional<std::string>& studentName);
    void update(const Enrollment& enrollment);
    bool remove(int id);

    // Транзакційна операція масової реєстрації слухачів на курс (COMMIT / ROLLBACK)
    std::vector<int> enrollStudentsTransaction(int courseId,
                                               const std::vector<std::string>& studentNames,
                                               const std::string& date,
                                               bool simulateFailure = false);

private:
    DatabaseManager& db_;
};

} // namespace course_mgmt
