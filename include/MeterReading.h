#pragma once
#include <string>
struct MeterReading {
    int id = 0, buildingId = 0;
    std::string meterType, readingDate;
    double value = 0;
    // нове поле для стану запису, прочитан, оброблен і т.д.
    std::string status = "Received";
};
// нова структтура для показання історії змін кожного запису 
struct ReadingHistory {
    int id = 0, readingId = 0;
    std::string oldStatus, newStatus, changedAt;
};
