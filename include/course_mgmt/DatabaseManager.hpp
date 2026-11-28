#pragma once

#include "course_mgmt/Models.hpp"
#include <sqlite_orm/sqlite_orm.h>
#include <memory>
#include <string>

namespace course_mgmt {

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
            make_column("id", &Enrollment::id, primary_key().autoincrement()),
            make_column("course_id", &Enrollment::courseId),
            make_column("student_name", &Enrollment::studentName),
            make_column("registration_date", &Enrollment::registrationDate),
            make_column("final_grade", &Enrollment::finalGrade),
            make_column("status",
                        [](const Enrollment& e) { return statusToString(e.status); },
                        [](Enrollment& e, const std::string& s) { e.status = statusFromString(s); }),
            foreign_key(&Enrollment::courseId).references(&Course::id).on_delete.cascade()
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
