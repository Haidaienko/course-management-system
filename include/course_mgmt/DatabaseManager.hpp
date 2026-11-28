#pragma once

#include "course_mgmt/Models.hpp"
#include <sqlite_orm/sqlite_orm.h>
#include <memory>
#include <string>

namespace course_mgmt {

// Row type used for ORM storage (status stored as TEXT)
struct EnrollmentRow {
    int id = 0;
    int courseId = 0;
    std::string studentName;
    std::string registrationDate;
    std::optional<double> finalGrade;
    std::string status; // stored as TEXT in DB
};

inline Enrollment rowToEnrollment(const EnrollmentRow& r) {
    return Enrollment{r.id, r.courseId, r.studentName, r.registrationDate,
                      r.finalGrade, statusFromString(r.status)};
}

inline EnrollmentRow enrollmentToRow(const Enrollment& e) {
    return EnrollmentRow{e.id, e.courseId, e.studentName, e.registrationDate,
                         e.finalGrade, statusToString(e.status)};
}

inline auto makeStorage(const std::string& dbPath) {
    using namespace sqlite_orm;
    return make_storage(
        dbPath,
        make_table(
            "courses",
            make_column("id", &Course::id, primary_key().autoincrement()),
            make_column("title", &Course::title),
            make_column("category", &Course::category),
            make_column("duration_hours", &Course::durationHours),
            make_column("max_participants", &Course::maxParticipants),
            make_column("price", &Course::price)
        ),
        make_table(
            "enrollments",
            make_column("id", &EnrollmentRow::id, primary_key().autoincrement()),
            make_column("course_id", &EnrollmentRow::courseId),
            make_column("student_name", &EnrollmentRow::studentName),
            make_column("registration_date", &EnrollmentRow::registrationDate),
            make_column("final_grade", &EnrollmentRow::finalGrade),
            make_column("status", &EnrollmentRow::status),
            foreign_key(&EnrollmentRow::courseId).references(&Course::id).on_delete.cascade()
        )
    );
}

using StorageType = decltype(makeStorage(":memory:"));

class DatabaseManager {
public:
    explicit DatabaseManager(const std::string& dbPath);
    ~DatabaseManager();

    void initializeSchema();
    StorageType& storage();

private:
    std::string dbPath_;
    std::unique_ptr<StorageType> storage_;
};

} // namespace course_mgmt
