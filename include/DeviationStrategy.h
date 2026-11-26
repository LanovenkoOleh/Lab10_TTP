#pragma once
#include <cmath>
#include <memory>
#include <stdexcept>
#include <string>


struct DeviationInput { double current, average, tolerance; };

// перевірка коректності даних
inline void validate(const DeviationInput& x) {
    if (!std::isfinite(x.current) || !std::isfinite(x.average) || !std::isfinite(x.tolerance) || x.current < 0 || x.average < 0 || x.tolerance <= 0)
        throw std::invalid_argument("Invalid consumption parameters");
}


class DeviationStrategy {
public:
    virtual ~DeviationStrategy() = default;
    virtual double calculate(const DeviationInput&) const = 0;
};


class AbsoluteDeviation : public DeviationStrategy {
public: double calculate(const DeviationInput& x) const override { validate(x); return std::abs(x.current - x.average); }
};


class RelativeDeviation : public DeviationStrategy {
public: double calculate(const DeviationInput& x) const override { validate(x); if (x.average == 0) throw std::invalid_argument("Average is zero"); return 100 * std::abs(x.current - x.average) / x.average; }
};


class NormalizedDeviation : public DeviationStrategy {
public: double calculate(const DeviationInput& x) const override { validate(x); return std::abs(x.current - x.average) / x.tolerance; }
};

// об'єднання методів в один калькулятор
class DeviationCalculator {
    std::unique_ptr<DeviationStrategy> strategy = std::make_unique<AbsoluteDeviation>();
public:
    void setStrategy(std::unique_ptr<DeviationStrategy> s) { if (!s) throw std::invalid_argument("Null strategy"); strategy = std::move(s); }
    double calculate(const DeviationInput& x) const { return strategy->calculate(x); }
};
