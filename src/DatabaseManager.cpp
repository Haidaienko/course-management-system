#include "course_mgmt/DatabaseManager.hpp"
#include "course_mgmt/Exceptions.hpp"

namespace course_mgmt {

DatabaseManager::DatabaseManager(const std::string& dbPath)
    : dbPath_(dbPath) {
    try {
        storage_ = std::make_unique<StorageType>(makeStorage(dbPath_));
        // foreign_keys pragma is set via open callback in sqlite_orm v1.8
    } catch (const std::exception& ex) {
        throw StorageException(std::string("Не вдалося відкрити БД: ") + ex.what());
    }
}

DatabaseManager::~DatabaseManager() = default;

void DatabaseManager::initializeSchema() {
    try {
        storage_->sync_schema();
    } catch (const std::exception& ex) {
        throw StorageException(std::string("Помилка ініціалізації схеми БД: ") + ex.what());
    }
}

StorageType& DatabaseManager::storage() {
    if (!storage_) {
        throw StorageException("Сховище бази даних не ініціалізовано");
    }
    return *storage_;
}

} // namespace course_mgmt
