#pragma once
#include <sqlite_orm/sqlite_orm.h>
#include "Building.h"
#include "MeterReading.h"



inline auto createStorage(const std::string& file) {

    using namespace sqlite_orm;

    return make_storage(file,
        make_table("Building", make_column("id", &Building::id, primary_key().autoincrement()),
            make_column("address", &Building::address), make_column("district", &Building::district), make_column("apartments", &Building::apartments)),
        make_table("MeterReading", make_column("id", &MeterReading::id, primary_key().autoincrement()),
            make_column("building_id", &MeterReading::buildingId), make_column("meter_type", &MeterReading::meterType),
            make_column("reading_date", &MeterReading::readingDate), make_column("value", &MeterReading::value),
            make_column("status", &MeterReading::status, default_value("Received")),
            foreign_key(&MeterReading::buildingId).references(&Building::id)),
        // нова таблиця для кожного запису про його історію змін
        make_table("ReadingHistory", make_column("id", &ReadingHistory::id, primary_key().autoincrement()),
            make_column("reading_id", &ReadingHistory::readingId), make_column("old_status", &ReadingHistory::oldStatus),
            make_column("new_status", &ReadingHistory::newStatus), make_column("changed_at", &ReadingHistory::changedAt),
            foreign_key(&ReadingHistory::readingId).references(&MeterReading::id)));
}

using Storage = decltype(createStorage(""));
