#include "course_mgmt/Repository.hpp"
#include "course_mgmt/Exceptions.hpp"
#include <sqlite_orm/sqlite_orm.h>

namespace course_mgmt {

using namespace sqlite_orm;

CourseRepository::CourseRepository(DatabaseManager& db) : db_(db) {}

int CourseRepository::add(const Course& course) {
    try {
        Course copy = course;
        copy.id = 0;
        return db_.storage().insert(copy);
    } catch (const std::exception& ex) {
        throw StorageException(std::string("Помилка додавання курсу: ") + ex.what());
    }
}

std::optional<Course> CourseRepository::getById(int id) {
    try {
        auto ptr = db_.storage().get_pointer<Course>(id);
        if (!ptr) return std::nullopt;
        return *ptr;
    } catch (const std::exception& ex) {
        throw StorageException(std::string("Помилка отримання курсу за ID: ") + ex.what());
    }
}

std::vector<Course> CourseRepository::getAll() {
    try {
        return db_.storage().get_all<Course>();
    } catch (const std::exception& ex) {
        throw StorageException(std::string("Помилка читання списку курсів: ") + ex.what());
    }
}

std::vector<Course> CourseRepository::findByCriteria(const std::optional<std::string>& category,
                                                   std::optional<double> maxPrice) {
    try {
        auto all = db_.storage().get_all<Course>();
        std::vector<Course> result;
        for (const auto& c : all) {
            if (category.has_value() && c.category != *category) continue;
            if (maxPrice.has_value() && c.price > *maxPrice) continue;
            result.push_back(c);
        }
        return result;
    } catch (const std::exception& ex) {
        throw StorageException(std::string("Помилка пошуку курсів за критеріями: ") + ex.what());
    }
}

bool CourseRepository::remove(int id) {
    try {
        auto existing = getById(id);
        if (!existing.has_value()) return false;
        db_.storage().remove<Course>(id);
        return true;
    } catch (const std::exception& ex) {
        throw StorageException(std::string("Помилка видалення курсу: ") + ex.what());
    }
}

EnrollmentRepository::EnrollmentRepository(DatabaseManager& db) : db_(db) {}

int EnrollmentRepository::add(const Enrollment& enrollment) {
    try {
        auto row = enrollmentToRow(enrollment);
        row.id = 0;
        return db_.storage().insert(row);
    } catch (const std::exception& ex) {
        throw StorageException(std::string("Помилка додавання реєстрації: ") + ex.what());
    }
}

std::optional<Enrollment> EnrollmentRepository::getById(int id) {
    try {
        auto ptr = db_.storage().get_pointer<EnrollmentRow>(id);
        if (!ptr) return std::nullopt;
        return rowToEnrollment(*ptr);
    } catch (const std::exception& ex) {
        throw StorageException(std::string("Помилка отримання реєстрації за ID: ") + ex.what());
    }
}

std::vector<Enrollment> EnrollmentRepository::getAll() {
    try {
        auto rows = db_.storage().get_all<EnrollmentRow>();
        std::vector<Enrollment> result;
        result.reserve(rows.size());
        for (const auto& r : rows)
            result.push_back(rowToEnrollment(r));
        return result;
    } catch (const std::exception& ex) {
        throw StorageException(std::string("Помилка читання реєстрацій: ") + ex.what());
    }
}

std::vector<Enrollment> EnrollmentRepository::findByCriteria(
    std::optional<int> courseId,
    std::optional<EnrollmentStatus> status,
    const std::optional<std::string>& studentName) {
    try {
        auto all = getAll();
        std::vector<Enrollment> result;
        for (const auto& e : all) {
            if (courseId.has_value() && e.courseId != *courseId) continue;
            if (status.has_value() && e.status != *status) continue;
            if (studentName.has_value() && e.studentName != *studentName) continue;
            result.push_back(e);
        }
        return result;
    } catch (const StorageException&) {
        throw;
    } catch (const std::exception& ex) {
        throw StorageException(std::string("Помилка пошуку реєстрацій за критеріями: ") + ex.what());
    }
}

void EnrollmentRepository::update(const Enrollment& enrollment) {
    try {
        auto row = enrollmentToRow(enrollment);
        db_.storage().update(row);
    } catch (const std::exception& ex) {
        throw StorageException(std::string("Помилка оновлення реєстрації: ") + ex.what());
    }
}

bool EnrollmentRepository::remove(int id) {
    try {
        auto existing = getById(id);
        if (!existing.has_value()) return false;
        db_.storage().remove<EnrollmentRow>(id);
        return true;
    } catch (const std::exception& ex) {
        throw StorageException(std::string("Помилка видалення реєстрації: ") + ex.what());
    }
}

std::vector<int> EnrollmentRepository::enrollStudentsTransaction(
    int courseId,
    const std::vector<std::string>& studentNames,
    const std::string& date,
    bool simulateFailure) {
    auto& st = db_.storage();
    auto guard = st.transaction_guard();
    std::vector<int> insertedIds;

    try {
        auto coursePtr = st.get_pointer<Course>(courseId);
        if (!coursePtr) {
            throw StorageException("Курс із вказаним ID не знайдено для транзакції");
        }

        for (const auto& name : studentNames) {
            if (simulateFailure && name.empty()) {
                throw StorageException("Ім'я слухача не може бути порожнім (ініційовано відкат)");
            }
            EnrollmentRow row{0, courseId, name, date, std::nullopt, "Registered"};
            int id = st.insert(row);
            insertedIds.push_back(id);
        }

        guard.commit();
        return insertedIds;
    } catch (const StorageException&) {
        guard.rollback();
        throw;
    } catch (const std::exception& ex) {
        guard.rollback();
        throw StorageException(std::string("Транзакцію відкочено через помилку: ") + ex.what());
    }
}

} // namespace course_mgmt
