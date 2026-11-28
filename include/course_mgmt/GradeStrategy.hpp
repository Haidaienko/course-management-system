#pragma once

#include <memory>
#include <string>

namespace course_mgmt {

struct GradeInput {
    double formativeScore = 0.0; // поточний контроль (0..100)
    double practicalScore = 0.0; // практичні роботи (0..100)
    double examScore = 0.0;      // підсумкове тестування (0..100)
    double practicalCompletionRatio = 1.0; // частка виконаних практичних (0.0..1.2)
};

class IGradeCalculationStrategy {
public:
    virtual ~IGradeCalculationStrategy() = default;
    virtual std::string name() const = 0;
    virtual double calculateFinalGrade(const GradeInput& input) const = 0;
};

class WeightedGradeStrategy final : public IGradeCalculationStrategy {
public:
    std::string name() const override { return "Середньозважена стратегія"; }
    double calculateFinalGrade(const GradeInput& input) const override;
};

class ThresholdGradeStrategy final : public IGradeCalculationStrategy {
public:
    std::string name() const override { return "Порогова стратегія"; }
    double calculateFinalGrade(const GradeInput& input) const override;
};

class ComprehensiveGradeStrategy final : public IGradeCalculationStrategy {
public:
    std::string name() const override { return "Комплексна стратегія"; }
    double calculateFinalGrade(const GradeInput& input) const override;
};

class GradeCalculatorContext {
public:
    explicit GradeCalculatorContext(std::unique_ptr<IGradeCalculationStrategy> strategy);
    void setStrategy(std::unique_ptr<IGradeCalculationStrategy> strategy);
    std::string strategyName() const;
    double compute(const GradeInput& input) const;

private:
    std::unique_ptr<IGradeCalculationStrategy> strategy_;
};

} // namespace course_mgmt
