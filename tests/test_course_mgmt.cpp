#include "course_mgmt/AnalyticsService.hpp"
#include "course_mgmt/BusinessRules.hpp"
#include "course_mgmt/DatabaseManager.hpp"
#include "course_mgmt/EnrollmentState.hpp"
#include "course_mgmt/Exceptions.hpp"
#include "course_mgmt/GradeStrategy.hpp"
#include "course_mgmt/Repository.hpp"
#include <gtest/gtest.h>

using namespace course_mgmt;

class CourseMgmtTestFixture : public ::testing::Test {
protected:
    void SetUp() override {
        db = std::make_unique<DatabaseManager>(":memory:");
        db->initializeSchema();
        courseRepo = std::make_unique<CourseRepository>(*db);
        enrollmentRepo = std::make_unique<EnrollmentRepository>(*db);
        validator = std::make_unique<BusinessRuleValidator>(*courseRepo, *enrollmentRepo);
        analytics = std::make_unique<AnalyticsService>(*courseRepo, *enrollmentRepo);

        sampleCourseId = courseRepo->add(
            {0, "C++ Fundamentals", "Programming", 40, 2, 5000.0});
    }

    std::unique_ptr<DatabaseManager> db;
    std::unique_ptr<CourseRepository> courseRepo;
    std::unique_ptr<EnrollmentRepository> enrollmentRepo;
    std::unique_ptr<BusinessRuleValidator> validator;
    std::unique_ptr<AnalyticsService> analytics;
    int sampleCourseId = 0;
};

TEST_F(CourseMgmtTestFixture, Rule1_AvailableSeatsValidAndExceeding) {
    EXPECT_NO_THROW(validator->validateAvailableSeats(sampleCourseId));

    enrollmentRepo->add({0, sampleCourseId, "Student 1", "2026-09-01", std::nullopt, EnrollmentStatus::Registered});
    enrollmentRepo->add({0, sampleCourseId, "Student 2", "2026-09-02", std::nullopt, EnrollmentStatus::Studying});

    EXPECT_THROW(validator->validateAvailableSeats(sampleCourseId), BusinessRuleException);
}

TEST_F(CourseMgmtTestFixture, Rule2_NoDuplicateEnrollmentValidAndDuplicate) {
    EXPECT_NO_THROW(validator->validateNoDuplicateEnrollment(sampleCourseId, "Іван Петренко"));

    enrollmentRepo->add({0, sampleCourseId, "Іван Петренко", "2026-09-01", std::nullopt, EnrollmentStatus::Registered});

    EXPECT_THROW(validator->validateNoDuplicateEnrollment(sampleCourseId, "Іван Петренко"),
                 BusinessRuleException);
}

TEST_F(CourseMgmtTestFixture, Rule3_FinalGradeOnlyForCompletedWithinScale) {
    Enrollment notCompleted{1, sampleCourseId, "Олена К.", "2026-09-01", std::nullopt, EnrollmentStatus::Studying};
    EXPECT_THROW(validator->validateFinalGrade(notCompleted, 85.0), BusinessRuleException);

    Enrollment completed{2, sampleCourseId, "Олена К.", "2026-09-01", std::nullopt, EnrollmentStatus::Completed};
    EXPECT_NO_THROW(validator->validateFinalGrade(completed, 85.0));
    EXPECT_THROW(validator->validateFinalGrade(completed, 120.0), BusinessRuleException);
    EXPECT_THROW(validator->validateFinalGrade(completed, -5.0), BusinessRuleException);
}

TEST_F(CourseMgmtTestFixture, StrategiesProduceDistinctValidScores) {
    GradeInput input{80.0, 90.0, 85.0, 1.0};
    GradeCalculatorContext ctx(std::make_unique<WeightedGradeStrategy>());
    double weighted = ctx.compute(input);

    ctx.setStrategy(std::make_unique<ThresholdGradeStrategy>());
    double threshold = ctx.compute(input);

    ctx.setStrategy(std::make_unique<ComprehensiveGradeStrategy>());
    double comprehensive = ctx.compute(input);

    EXPECT_NEAR(weighted, 85.5, 1e-6);
    EXPECT_NEAR(threshold, 85.0, 1e-6);
    EXPECT_NEAR(comprehensive, 85.75, 1e-6);
}

TEST_F(CourseMgmtTestFixture, StateLifecycleValidAndInvalidTransitions) {
    Enrollment e{10, sampleCourseId, "Марко В.", "2026-09-01", std::nullopt, EnrollmentStatus::Registered};
    EnrollmentContext ctx(e);

    EXPECT_THROW(ctx.complete(90.0), BusinessRuleException);

    ctx.startStudying();
    EXPECT_EQ(ctx.enrollment().status, EnrollmentStatus::Studying);

    ctx.complete(92.0);
    EXPECT_EQ(ctx.enrollment().status, EnrollmentStatus::Completed);
    EXPECT_EQ(ctx.enrollment().finalGrade.value(), 92.0);

    Enrollment cancelled{11, sampleCourseId, "Софія Д.", "2026-09-01", std::nullopt, EnrollmentStatus::Cancelled};
    EnrollmentContext cancelledCtx(cancelled);
    EXPECT_THROW(cancelledCtx.startStudying(), BusinessRuleException);
}

TEST_F(CourseMgmtTestFixture, RepositoryCrudAndCriteriaQuery) {
    int id = enrollmentRepo->add({0, sampleCourseId, "Тест Слухач", "2026-09-10", std::nullopt, EnrollmentStatus::Registered});
    auto fetched = enrollmentRepo->getById(id);
    ASSERT_TRUE(fetched.has_value());
    EXPECT_EQ(fetched->studentName, "Тест Слухач");

    auto filtered = enrollmentRepo->findByCriteria(sampleCourseId, EnrollmentStatus::Registered, std::nullopt);
    EXPECT_EQ(filtered.size(), 1u);

    EXPECT_TRUE(enrollmentRepo->remove(id));
    EXPECT_FALSE(enrollmentRepo->getById(id).has_value());
}

TEST_F(CourseMgmtTestFixture, TransactionCommitAndRollback) {
    auto ids = enrollmentRepo->enrollStudentsTransaction(
        sampleCourseId, {"Слухач А", "Слухач Б"}, "2026-09-15", false);
    EXPECT_EQ(ids.size(), 2u);
    EXPECT_EQ(enrollmentRepo->getAll().size(), 2u);

    EXPECT_THROW(
        enrollmentRepo->enrollStudentsTransaction(
            sampleCourseId, {"Слухач В", ""}, "2026-09-16", true),
        StorageException);
    EXPECT_EQ(enrollmentRepo->getAll().size(), 2u);
}

TEST_F(CourseMgmtTestFixture, AnalyticsAndEmptyOptionalHandling) {
    DatabaseManager emptyDb(":memory:");
    emptyDb.initializeSchema();
    CourseRepository emptyCourses(emptyDb);
    EnrollmentRepository emptyEnrollments(emptyDb);
    AnalyticsService emptyAnalytics(emptyCourses, emptyEnrollments);

    auto emptyReport = emptyAnalytics.buildDescriptiveReport();
    EXPECT_EQ(emptyReport.totalCourses, 0u);
    EXPECT_FALSE(emptyReport.averagePrice.has_value());

    enrollmentRepo->add({0, sampleCourseId, "Успішний", "2026-09-01", 90.0, EnrollmentStatus::Completed});
    auto perf = analytics->buildLearningResultsReport();
    ASSERT_FALSE(perf.sortedByAverageGradeDesc.empty());
    EXPECT_TRUE(perf.sortedByAverageGradeDesc.front().averageGrade.has_value());
    EXPECT_DOUBLE_EQ(*perf.sortedByAverageGradeDesc.front().averageGrade, 90.0);
}
