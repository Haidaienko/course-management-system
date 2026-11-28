#include "course_mgmt/AnalyticsService.hpp"
#include <algorithm>
#include <numeric>
#include <ranges>

namespace course_mgmt {

AnalyticsService::AnalyticsService(CourseRepository& courseRepo,
                                   EnrollmentRepository& enrollmentRepo)
    : courseRepo_(courseRepo), enrollmentRepo_(enrollmentRepo) {}

DescriptiveStatisticsReport AnalyticsService::buildDescriptiveReport() const {
    auto courses = courseRepo_.getAll();
    auto enrollments = enrollmentRepo_.getAll();

    DescriptiveStatisticsReport report;
    report.totalCourses = courses.size();

    for (const auto& c : courses) {
        report.coursesByCategory[c.category]++;
    }

    if (!courses.empty()) {
        double sumDuration = std::accumulate(courses.begin(), courses.end(), 0.0,
            [](double acc, const Course& c) { return acc + c.durationHours; });
        double sumPrice = std::accumulate(courses.begin(), courses.end(), 0.0,
            [](double acc, const Course& c) { return acc + c.price; });

        report.averageDurationHours = sumDuration / static_cast<double>(courses.size());
        report.averagePrice = sumPrice / static_cast<double>(courses.size());
    }

    for (const auto& e : enrollments) {
        report.enrollmentsByStatus[statusToString(e.status)]++;
    }

    return report;
}

LearningResultsReport AnalyticsService::buildLearningResultsReport() const {
    auto courses = courseRepo_.getAll();
    auto enrollments = enrollmentRepo_.getAll();

    std::vector<CoursePerformanceItem> items;
    items.reserve(courses.size());

    for (const auto& c : courses) {
        auto courseEnrollmentsView = enrollments
            | std::views::filter([&](const Enrollment& e) { return e.courseId == c.id; });
        std::vector<Enrollment> cEnrollments(courseEnrollmentsView.begin(), courseEnrollmentsView.end());

        CoursePerformanceItem item;
        item.courseId = c.id;
        item.courseTitle = c.title;
        item.enrollmentCount = cEnrollments.size();

        auto gradedView = cEnrollments
            | std::views::filter([](const Enrollment& e) { return e.finalGrade.has_value(); })
            | std::views::transform([](const Enrollment& e) { return *e.finalGrade; });
        std::vector<double> grades(gradedView.begin(), gradedView.end());

        if (!grades.empty()) {
            double total = std::accumulate(grades.begin(), grades.end(), 0.0);
            item.averageGrade = total / static_cast<double>(grades.size());
        }

        auto activeOrFinishedView = cEnrollments
            | std::views::filter([](const Enrollment& e) {
                return e.status != EnrollmentStatus::Cancelled;
            });
        std::vector<Enrollment> activeOrFinished(activeOrFinishedView.begin(), activeOrFinishedView.end());

        if (!activeOrFinished.empty()) {
            long completedCount = std::count_if(activeOrFinished.begin(), activeOrFinished.end(),
                [](const Enrollment& e) { return e.status == EnrollmentStatus::Completed; });
            item.completionRate = static_cast<double>(completedCount) /
                                   static_cast<double>(activeOrFinished.size());
        }

        items.push_back(item);
    }

    LearningResultsReport report;

    report.topByEnrollmentCount = items;
    std::ranges::sort(report.topByEnrollmentCount, [](const auto& a, const auto& b) {
        if (a.enrollmentCount != b.enrollmentCount) return a.enrollmentCount > b.enrollmentCount;
        return a.courseTitle < b.courseTitle;
    });

    report.sortedByAverageGradeDesc = items;
    std::ranges::sort(report.sortedByAverageGradeDesc, [](const auto& a, const auto& b) {
        double gradeA = a.averageGrade.value_or(-1.0);
        double gradeB = b.averageGrade.value_or(-1.0);
        if (gradeA != gradeB) return gradeA > gradeB;
        return a.courseTitle < b.courseTitle;
    });

    return report;
}

std::vector<HighValueSuccessReportItem> AnalyticsService::buildHighValueSuccessReport(
    double minSuccessRate) const {
    auto courses = courseRepo_.getAll();
    auto enrollments = enrollmentRepo_.getAll();

    std::vector<HighValueSuccessReportItem> result;

    for (const auto& c : courses) {
        auto filteredView = enrollments
            | std::views::filter([&](const Enrollment& e) {
                return e.courseId == c.id && e.status != EnrollmentStatus::Cancelled;
            });
        std::vector<Enrollment> relevant(filteredView.begin(), filteredView.end());
        if (relevant.empty()) continue;

        long completed = std::count_if(relevant.begin(), relevant.end(),
            [](const Enrollment& e) { return e.status == EnrollmentStatus::Completed; });
        double rate = static_cast<double>(completed) / static_cast<double>(relevant.size());

        if (rate >= minSuccessRate) {
            double score = (c.price / 1000.0) * rate;
            result.push_back({c.id, c.title, c.category, c.price, rate, score});
        }
    }

    std::ranges::sort(result, [](const auto& a, const auto& b) {
        return a.valueEfficiencyScore > b.valueEfficiencyScore;
    });

    return result;
}

} // namespace course_mgmt
