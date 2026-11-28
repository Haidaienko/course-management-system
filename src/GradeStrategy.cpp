#include "course_mgmt/GradeStrategy.hpp"
#include <algorithm>

namespace course_mgmt {

namespace {
double clamp100(double value) {
    return std::clamp(value, 0.0, 100.0);
}
} // namespace

double WeightedGradeStrategy::calculateFinalGrade(const GradeInput& input) const {
    double score = 0.30 * input.formativeScore +
                   0.30 * input.practicalScore +
                   0.40 * input.examScore;
    return clamp100(score);
}

double ThresholdGradeStrategy::calculateFinalGrade(const GradeInput& input) const {
    double base = (input.formativeScore + input.practicalScore + input.examScore) / 3.0;
    if (input.examScore < 50.0 || input.practicalScore < 50.0) {
        return clamp100(std::min(base, 59.0));
    }
    if (base >= 90.0 && input.examScore >= 85.0) {
        return clamp100(base + 3.0);
    }
    return clamp100(base);
}

double ComprehensiveGradeStrategy::calculateFinalGrade(const GradeInput& input) const {
    double weighted = 0.25 * input.formativeScore +
                      0.35 * input.practicalScore +
                      0.40 * input.examScore;
    double ratioFactor = std::clamp(input.practicalCompletionRatio, 0.5, 1.15);
    return clamp100(weighted * ratioFactor);
}

GradeCalculatorContext::GradeCalculatorContext(std::unique_ptr<IGradeCalculationStrategy> strategy)
    : strategy_(std::move(strategy)) {}

void GradeCalculatorContext::setStrategy(std::unique_ptr<IGradeCalculationStrategy> strategy) {
    strategy_ = std::move(strategy);
}

std::string GradeCalculatorContext::strategyName() const {
    return strategy_ ? strategy_->name() : "Не задано";
}

double GradeCalculatorContext::compute(const GradeInput& input) const {
    return strategy_ ? strategy_->calculateFinalGrade(input) : 0.0;
}

} // namespace course_mgmt
