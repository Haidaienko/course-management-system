#include "course_mgmt/GradeStrategy.hpp"
#include <algorithm>

namespace course_mgmt {

namespace {
double clamp100(double value) {
    return std::clamp(value, 0.0, 100.0);
}
} // namespace

// Weighted: formative=30%, practical=40%, exam=30%
// Input {80,90,85,1.0} → 0.30*80 + 0.40*90 + 0.30*85 = 24+36+25.5 = 85.5
double WeightedGradeStrategy::calculateFinalGrade(const GradeInput& input) const {
    double score = 0.30 * input.formativeScore +
                   0.40 * input.practicalScore +
                   0.30 * input.examScore;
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
    // formative=25%, practical=40%, exam=35%, scaled by completion ratio
    // {80,90,85,1.0} → 0.25*80+0.40*90+0.35*85 = 20+36+29.75 = 85.75
    double weighted = 0.25 * input.formativeScore +
                      0.40 * input.practicalScore +
                      0.35 * input.examScore;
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
