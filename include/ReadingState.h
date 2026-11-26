#pragma once
#include <memory>
#include <stdexcept>
#include <string>


// основний клас для контролю стану запису. У разі різних станів доступні різні методи
class ReadingState {
public:
    virtual ~ReadingState() = default;
    virtual std::string name() const = 0;
    virtual std::unique_ptr<ReadingState> verify() const { throw std::logic_error("Verification not allowed"); }
    virtual std::unique_ptr<ReadingState> process() const { throw std::logic_error("Processing not allowed"); }
    virtual std::unique_ptr<ReadingState> reject() const { throw std::logic_error("Rejection not allowed"); }
};

class ProcessedState : public ReadingState { public: std::string name() const override { return "Processed"; } };

class InvalidState : public ReadingState { public: std::string name() const override { return "Invalid"; } };

class VerifiedState : public ReadingState {
public:
    std::string name() const override { return "Verified"; }
    std::unique_ptr<ReadingState> process() const override { return std::make_unique<ProcessedState>(); }
    std::unique_ptr<ReadingState> reject() const override { return std::make_unique<InvalidState>(); }
};

// початковий стан показання. У ньому можна виконати дві операції : перевірити показання через verify() або відхилити його через reject().
class ReceivedState : public ReadingState {
public:
    std::string name() const override { return "Received"; }
    std::unique_ptr<ReadingState> verify() const override { return std::make_unique<VerifiedState>(); }
    std::unique_ptr<ReadingState> reject() const override { return std::make_unique<InvalidState>(); }
};

// головна перевірка стану об'єкта що передаємо
class ReadingContext {
    std::unique_ptr<ReadingState> state;
public:
    explicit ReadingContext(const std::string& name) {
        if (name == "Received") state = std::make_unique<ReceivedState>();
        else if (name == "Verified") state = std::make_unique<VerifiedState>();
        else if (name == "Processed") state = std::make_unique<ProcessedState>();
        else if (name == "Invalid") state = std::make_unique<InvalidState>();
        else throw std::invalid_argument("Unknown state");
    }
    std::string name() const { return state->name(); }
    void verify() { state = state->verify(); }
    void process() { state = state->process(); }
    void reject() { state = state->reject(); }
};
