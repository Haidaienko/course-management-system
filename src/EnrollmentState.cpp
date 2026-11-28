#include "course_mgmt/EnrollmentState.hpp"
#include "course_mgmt/Exceptions.hpp"

namespace course_mgmt {

namespace {

class RegisteredState final : public IEnrollmentState {
public:
    EnrollmentStatus status() const override { return EnrollmentStatus::Registered; }
    std::string name() const override { return "Registered"; }

    void startStudying(EnrollmentContext& ctx) override {
        ctx.enrollment().status = EnrollmentStatus::Studying;
    }
    void complete(EnrollmentContext&, double) override {
        throw BusinessRuleException("Неможливо завершити навчання до переходу в стан Studying");
    }
    void fail(EnrollmentContext&, std::optional<double>) override {
        throw BusinessRuleException("Неможливо зафіксувати неуспішність до початку навчання");
    }
    void cancel(EnrollmentContext& ctx) override {
        ctx.enrollment().status = EnrollmentStatus::Cancelled;
    }
};

class StudyingState final : public IEnrollmentState {
public:
    EnrollmentStatus status() const override { return EnrollmentStatus::Studying; }
    std::string name() const override { return "Studying"; }

    void startStudying(EnrollmentContext&) override {
        throw BusinessRuleException("Навчання вже розпочато (статус Studying)");
    }
    void complete(EnrollmentContext& ctx, double grade) override {
        if (grade < 60.0 || grade > 100.0) {
            throw BusinessRuleException("Для завершення (Completed) оцінка має бути від 60 до 100");
        }
        ctx.enrollment().finalGrade = grade;
        ctx.enrollment().status = EnrollmentStatus::Completed;
    }
    void fail(EnrollmentContext& ctx, std::optional<double> grade) override {
        if (grade.has_value() && (*grade < 0.0 || *grade > 100.0)) {
            throw BusinessRuleException("Оцінка повинна перебувати в межах 0..100");
        }
        ctx.enrollment().finalGrade = grade;
        ctx.enrollment().status = EnrollmentStatus::Failed;
    }
    void cancel(EnrollmentContext& ctx) override {
        ctx.enrollment().status = EnrollmentStatus::Cancelled;
    }
};

class CompletedState final : public IEnrollmentState {
public:
    EnrollmentStatus status() const override { return EnrollmentStatus::Completed; }
    std::string name() const override { return "Completed"; }

    void startStudying(EnrollmentContext&) override {
        throw BusinessRuleException("Завершену реєстрацію не можна повернути до Studying");
    }
    void complete(EnrollmentContext&, double) override {
        throw BusinessRuleException("Реєстрація вже має статус Completed");
    }
    void fail(EnrollmentContext&, std::optional<double>) override {
        throw BusinessRuleException("Неможливо змінити Completed на Failed");
    }
    void cancel(EnrollmentContext&) override {
        throw BusinessRuleException("Неможливо скасувати завершене навчання");
    }
};

class FailedState final : public IEnrollmentState {
public:
    EnrollmentStatus status() const override { return EnrollmentStatus::Failed; }
    std::string name() const override { return "Failed"; }

    void startStudying(EnrollmentContext&) override {
        throw BusinessRuleException("Неможливо повернути реєстрацію зі статусу Failed до Studying");
    }
    void complete(EnrollmentContext&, double) override {
        throw BusinessRuleException("Неможливо перевести Failed напряму до Completed");
    }
    void fail(EnrollmentContext&, std::optional<double>) override {
        throw BusinessRuleException("Статус Failed уже встановлено");
    }
    void cancel(EnrollmentContext&) override {
        throw BusinessRuleException("Неможливо скасувати реєстрацію зі статусом Failed");
    }
};

class CancelledState final : public IEnrollmentState {
public:
    EnrollmentStatus status() const override { return EnrollmentStatus::Cancelled; }
    std::string name() const override { return "Cancelled"; }

    void startStudying(EnrollmentContext&) override {
        throw BusinessRuleException("Скасовану реєстрацію не можна перевести в стан навчання");
    }
    void complete(EnrollmentContext&, double) override {
        throw BusinessRuleException("Неможливо завершити скасовану реєстрацію");
    }
    void fail(EnrollmentContext&, std::optional<double>) override {
        throw BusinessRuleException("Неможливо позначити скасовану реєстрацію як Failed");
    }
    void cancel(EnrollmentContext&) override {
        throw BusinessRuleException("Реєстрація вже скасована");
    }
};

} // namespace

std::unique_ptr<IEnrollmentState> EnrollmentContext::createStateFor(EnrollmentStatus status) {
    switch (status) {
        case EnrollmentStatus::Registered: return std::make_unique<RegisteredState>();
        case EnrollmentStatus::Studying:   return std::make_unique<StudyingState>();
        case EnrollmentStatus::Completed:  return std::make_unique<CompletedState>();
        case EnrollmentStatus::Failed:     return std::make_unique<FailedState>();
        case EnrollmentStatus::Cancelled:  return std::make_unique<CancelledState>();
    }
    return std::make_unique<RegisteredState>();
}

EnrollmentContext::EnrollmentContext(Enrollment enrollment)
    : enrollment_(std::move(enrollment)),
      state_(createStateFor(enrollment_.status)) {}

void EnrollmentContext::setState(std::unique_ptr<IEnrollmentState> state) {
    state_ = std::move(state);
    if (state_) {
        enrollment_.status = state_->status();
    }
}

void EnrollmentContext::startStudying() {
    state_->startStudying(*this);
    state_ = createStateFor(enrollment_.status);
}

void EnrollmentContext::complete(double grade) {
    state_->complete(*this, grade);
    state_ = createStateFor(enrollment_.status);
}

void EnrollmentContext::fail(std::optional<double> grade) {
    state_->fail(*this, grade);
    state_ = createStateFor(enrollment_.status);
}

void EnrollmentContext::cancel() {
    state_->cancel(*this);
    state_ = createStateFor(enrollment_.status);
}

} // namespace course_mgmt
