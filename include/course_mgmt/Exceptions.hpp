#pragma once

#include <stdexcept>
#include <string>

namespace course_mgmt {

class CourseMgmtException : public std::runtime_error {
public:
    explicit CourseMgmtException(const std::string& message)
        : std::runtime_error(message) {}
};

class BusinessRuleException : public CourseMgmtException {
public:
    explicit BusinessRuleException(const std::string& message)
        : CourseMgmtException("[Бізнес-правило] " + message) {}
};

class StorageException : public CourseMgmtException {
public:
    explicit StorageException(const std::string& message)
        : CourseMgmtException("[База даних] " + message) {}
};

} // namespace course_mgmt
