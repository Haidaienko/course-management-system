#pragma once

#include "course_mgmt/Models.hpp"
#include <memory>
#include <optional>
#include <string>

namespace course_mgmt {

class EnrollmentContext;

class IEnrollmentState {
public:
    virtual ~IEnrollmentState() = default;
    virtual EnrollmentStatus status() const = 0;
    virtual std::string name() const = 0;

    virtual void startStudying(EnrollmentContext& ctx) = 0;
    virtual void complete(EnrollmentContext& ctx, double grade) = 0;
    virtual void fail(EnrollmentContext& ctx, std::optional<double> grade) = 0;
    virtual void cancel(EnrollmentContext& ctx) = 0;
};

class EnrollmentContext {
public:
    explicit EnrollmentContext(Enrollment enrollment);

    void setState(std::unique_ptr<IEnrollmentState> state);
    Enrollment& enrollment() { return enrollment_; }
    const Enrollment& enrollment() const { return enrollment_; }

    void startStudying();
    void complete(double grade);
    void fail(std::optional<double> grade = std::nullopt);
    void cancel();

private:
    static std::unique_ptr<IEnrollmentState> createStateFor(EnrollmentStatus status);

    Enrollment enrollment_;
    std::unique_ptr<IEnrollmentState> state_;
};

} // namespace course_mgmt
