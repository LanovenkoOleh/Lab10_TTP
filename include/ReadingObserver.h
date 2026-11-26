#pragma once
#include "MeterReading.h"
#include <algorithm>
#include <memory>
#include <vector>
#include <iostream>
#include <fstream>
#include <stdexcept>


enum class EventType { Received, Anomaly };

struct ReadingEvent { EventType type; MeterReading reading; };

class ReadingObserver {
public: virtual ~ReadingObserver() = default; virtual void update(const ReadingEvent&) = 0;
};

// список усіх зареєстрованих підписників
class ReadingPublisher {
    std::vector<std::weak_ptr<ReadingObserver>> observers;
public:
    void subscribe(const std::shared_ptr<ReadingObserver>& o) {
        if (o && std::none_of(observers.begin(), observers.end(), [&](auto& p){ return p.lock() == o; })) observers.push_back(o);
    }
    void unsubscribe(const std::shared_ptr<ReadingObserver>& o) { std::erase_if(observers, [&](auto& p){ return p.expired() || p.lock() == o; }); }
    void notify(const ReadingEvent& event) {
        std::erase_if(observers, [](auto& p){ return p.expired(); });
        auto snapshot = observers;
        for (auto& p : snapshot) if (auto o = p.lock()) {
            try { o->update(event); } catch (const std::exception& e) { std::cerr << "Observer error: " << e.what() << '\n'; } catch (...) { std::cerr << "Observer error\n"; }
        }
    }
};

// записує в журнал
class ReadingLogger : public ReadingObserver {
    std::string path;
public:
    explicit ReadingLogger(std::string file) : path(std::move(file)) {}
    void update(const ReadingEvent& e) override {
        std::ofstream out(path, std::ios::app);
        if (!out) throw std::runtime_error("Cannot open log");
        const char* type = e.type == EventType::Received ? "Received" : "Anomaly";
        out << type << " reading " << e.reading.id << " value=" << e.reading.value << '\n';
        if (!out) throw std::runtime_error("Cannot write log");
        std::cout << "[Log] " << type << " #" << e.reading.id << '\n';
    }
};

// оновлює статистику
class ConsumptionStatistics : public ReadingObserver {
    int received = 0, anomalies = 0; double total = 0;
public:
    void update(const ReadingEvent& e) override {
        if (e.type == EventType::Received) { ++received; total += e.reading.value; } else ++anomalies;
        std::cout << "[Statistics] received=" << received << " anomalies=" << anomalies << '\n';
    }
    int count() const { return received; }
    int anomalyCount() const { return anomalies; }
    double average() const { return received ? total / received : 0; }
};
