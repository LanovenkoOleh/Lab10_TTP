#pragma once
#include "ReadingRepository.h"
#include "ReadingState.h"
#include "ReadingObserver.h"
#include "DeviationStrategy.h"

//збірка усіх методів в один клас
class ReadingService {
    ReadingRepository& repo;
    ReadingPublisher& publisher;
    void transition(int id, void (ReadingContext::*operation)()) {
        auto r = repo.findById(id);
        ReadingContext context(r.status);
        (context.*operation)();
        repo.changeStatus(id, r.status, context.name());
    }
public:
    ReadingService(ReadingRepository& r, ReadingPublisher& p) : repo(r), publisher(p) {}
    int receive(MeterReading r) {
        if (!std::isfinite(r.value) || r.value < 0 || r.meterType.empty() || r.readingDate.empty()) throw std::invalid_argument("Invalid reading");
        r.status = "Received"; r.id = repo.add(r);
        publisher.notify({EventType::Received, r}); return r.id;
    }
    void verify(int id) { transition(id, &ReadingContext::verify); }
    void process(int id) { transition(id, &ReadingContext::process); }
    void reject(int id) { transition(id, &ReadingContext::reject); }
    double evaluate(int id, double average, double tolerance, const DeviationCalculator& calc) {
        auto r = repo.findById(id);
        DeviationInput x{r.value, average, tolerance};
        double result = calc.calculate(x);
        if (std::abs(x.current - x.average) > tolerance) publisher.notify({EventType::Anomaly, r});
        return result;
    }
};
