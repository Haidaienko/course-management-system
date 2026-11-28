#include "course_mgmt/AnalyticsService.hpp"
#include "course_mgmt/BusinessRules.hpp"
#include "course_mgmt/DatabaseManager.hpp"
#include "course_mgmt/EnrollmentState.hpp"
#include "course_mgmt/Exceptions.hpp"
#include "course_mgmt/GradeStrategy.hpp"
#include "course_mgmt/Repository.hpp"
#include <iomanip>
#include <iostream>

using namespace course_mgmt;

int main() {
    std::setlocale(LC_ALL, "uk_UA.UTF-8");

    try {
        DatabaseManager db("courses_variant6.sqlite");
        db.initializeSchema();

        CourseRepository courseRepo(db);
        EnrollmentRepository enrollmentRepo(db);
        BusinessRuleValidator validator(courseRepo, enrollmentRepo);
        AnalyticsService analytics(courseRepo, enrollmentRepo);

        if (courseRepo.getAll().empty()) {
            int cppId = courseRepo.add({0, "Modern C++20", "Programming", 48, 2, 8500.0});
            int sqlId = courseRepo.add({0, "SQL & Databases", "Data", 32, 3, 6200.0});

            validator.validateAvailableSeats(cppId);
            validator.validateNoDuplicateEnrollment(cppId, "Іван Коваленко");
            int e1 = enrollmentRepo.add({0, cppId, "Іван Коваленко", "2026-10-01", std::nullopt, EnrollmentStatus::Registered});

            validator.validateAvailableSeats(cppId);
            validator.validateNoDuplicateEnrollment(cppId, "Олена Шевченко");
            int e2 = enrollmentRepo.add({0, cppId, "Олена Шевченко", "2026-10-02", std::nullopt, EnrollmentStatus::Registered});

            GradeCalculatorContext calc(std::make_unique<WeightedGradeStrategy>());
            double grade1 = calc.compute({88.0, 92.0, 90.0, 1.0});

            auto rec1 = enrollmentRepo.getById(e1).value();
            EnrollmentContext ctx1(rec1);
            ctx1.startStudying();
            validator.validateFinalGrade(Enrollment{rec1.id, rec1.courseId, rec1.studentName, rec1.registrationDate, grade1, EnrollmentStatus::Completed}, grade1);
            ctx1.complete(grade1);
            enrollmentRepo.update(ctx1.enrollment());

            auto rec2 = enrollmentRepo.getById(e2).value();
            EnrollmentContext ctx2(rec2);
            ctx2.startStudying();
            ctx2.fail(42.0);
            enrollmentRepo.update(ctx2.enrollment());

            // Транзакція з COMMIT
            enrollmentRepo.enrollStudentsTransaction(
                sqlId, {"Марія Бондар", "Андрій Ткаченко"}, "2026-10-05", false);

            // Демонстрація транзакції з ROLLBACK
            try {
                enrollmentRepo.enrollStudentsTransaction(
                    sqlId, {"Петро Сидоренко", ""}, "2026-10-06", true);
            } catch (const CourseMgmtException& ex) {
                std::cout << "Очікуваний відкат транзакції: " << ex.what() << "\n\n";
            }
        }

        GradeInput sample{80.0, 85.0, 90.0, 1.0};
        GradeCalculatorContext strategyCtx(std::make_unique<WeightedGradeStrategy>());
        std::cout << strategyCtx.strategyName() << ": " << strategyCtx.compute(sample) << "\n";
        strategyCtx.setStrategy(std::make_unique<ThresholdGradeStrategy>());
        std::cout << strategyCtx.strategyName() << ": " << strategyCtx.compute(sample) << "\n";
        strategyCtx.setStrategy(std::make_unique<ComprehensiveGradeStrategy>());
        std::cout << strategyCtx.strategyName() << ": " << strategyCtx.compute(sample) << "\n\n";

        auto desc = analytics.buildDescriptiveReport();
        std::cout << "=== ЗВІТ 1: Описова статистика ===\n";
        std::cout << "Кількість курсів: " << desc.totalCourses << "\n";
        std::cout << "Середня тривалість (год): " << desc.averageDurationHours.value_or(0.0) << "\n";
        std::cout << "Середня вартість: " << desc.averagePrice.value_or(0.0) << "\n";
        for (const auto& [cat, cnt] : desc.coursesByCategory) {
            std::cout << "  Категорія [" << cat << "]: " << cnt << "\n";
        }
        for (const auto& [st, cnt] : desc.enrollmentsByStatus) {
            std::cout << "  Статус [" << st << "]: " << cnt << "\n";
        }

        auto perf = analytics.buildLearningResultsReport();
        std::cout << "\n=== ЗВІТ 2: Курси за середнім балом ===\n";
        for (const auto& item : perf.sortedByAverageGradeDesc) {
            std::cout << "  " << item.courseTitle
                      << " | реєстрацій: " << item.enrollmentCount
                      << " | сер. бал: " << (item.averageGrade ? std::to_string(*item.averageGrade) : std::string("н/д"))
                      << "\n";
        }

        auto extra = analytics.buildHighValueSuccessReport(0.0);
        std::cout << "\n=== Додатковий звіт: Цінність та успішність ===\n";
        for (const auto& item : extra) {
            std::cout << "  " << item.courseTitle
                      << " | успішність: " << std::fixed << std::setprecision(2) << (item.successRate * 100.0) << "%"
                      << " | індекс: " << item.valueEfficiencyScore << "\n";
        }

    } catch (const CourseMgmtException& ex) {
        std::cerr << "Помилка застосунку: " << ex.what() << "\n";
        return 1;
    }

    return 0;
}
