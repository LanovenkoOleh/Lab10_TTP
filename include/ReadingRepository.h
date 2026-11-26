#pragma once
#include "Database.h"
#include <stdexcept>
#include <ctime>
#include <iomanip>
#include <sstream>

// отримання поточного часу
inline std::string timestamp() {
    auto now = std::time(nullptr); std::tm t{};
#ifdef _WIN32
    localtime_s(&t, &now);
#else
    localtime_r(&now, &t);
#endif
    std::ostringstream out; out << std::put_time(&t, "%Y-%m-%d %H:%M:%S"); return out.str();
}

class ReadingRepository {

    Storage& storage;

public:

    explicit ReadingRepository(Storage& s) : storage(s) {}

    int add(const MeterReading& r) { return storage.insert(r); }

    MeterReading findById(int id) { return storage.get<MeterReading>(id); }

    auto findAll() { return storage.get_all<MeterReading>(); }

    void remove(int id) { storage.remove<MeterReading>(id); }

    //метод показу історії
    auto history(int id) {
        using namespace sqlite_orm;
        return storage.get_all<ReadingHistory>(where(c(&ReadingHistory::readingId) == id), order_by(&ReadingHistory::id));
    }

    // зміна статусу запису
    void changeStatus(int id, const std::string& oldStatus, const std::string& newStatus) {
        storage.transaction([&] {
            auto r = findById(id);
            if (r.status != oldStatus) throw std::logic_error("Status changed concurrently");
            r.status = newStatus;
            storage.update(r);
            storage.insert(ReadingHistory{0, id, oldStatus, newStatus, timestamp()});
            return true;
        });
    }
};
