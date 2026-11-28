#pragma once

#include "course_mgmt/Models.hpp"
#include "course_mgmt/Repository.hpp"
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace course_mgmt {

struct DescriptiveStatisticsReport {
    std::size_t totalCourses = 0;
    std::map<std::string, std::size_t> coursesByCategory;
    std::optional<double> averageDurationHours;
    std::optional<double> averagePrice;
    std::map<std::string, std::size_t> enrollmentsByStatus;
};

struct CoursePerformanceItem {
    int courseId = 0;
    std::string courseTitle;
    std::size_t enrollmentCount = 0;
    std::optional<double> averageGrade;
    std::optional<double> completionRate;
};

struct LearningResultsReport {
    std::vector<CoursePerformanceItem> topByEnrollmentCount;
    std::vector<CoursePerformanceItem> sortedByAverageGradeDesc;
};

struct HighValueSuccessReportItem {
    int courseId = 0;
    std::string courseTitle;
    std::string category;
    double price = 0.0;
    double successRate = 0.0;
    double valueEfficiencyScore = 0.0;
};

class AnalyticsService {
public:
    AnalyticsService(CourseRepository& courseRepo, EnrollmentRepository& enrollmentRepo);

    DescriptiveStatisticsReport buildDescriptiveReport() const;
    LearningResultsReport buildLearningResultsReport() const;
    std::vector<HighValueSuccessReportItem> buildHighValueSuccessReport(double minSuccessRate = 0.5) const;

private:
    CourseRepository& courseRepo_;
    EnrollmentRepository& enrollmentRepo_;
};

} // namespace course_mgmt
