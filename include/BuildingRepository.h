#pragma once
#include "Database.h"
#include <optional>
#include <vector>



class IBuildingRepository {
public:

    virtual ~IBuildingRepository() = default;

    virtual int add(const Building&) = 0;

    virtual std::optional<Building> findById(int) = 0;

    virtual std::vector<Building> findAll() = 0;

    virtual void update(const Building&) = 0;

    virtual void remove(int) = 0;
};

class BuildingRepository : public IBuildingRepository {
    Storage& storage;

public:
    explicit BuildingRepository(Storage& s) : storage(s) {}

    int add(const Building& b) override { return storage.insert(b); }

    std::optional<Building> findById(int id) override { return storage.get_optional<Building>(id); }

    std::vector<Building> findAll() override { return storage.get_all<Building>(); }

    void update(const Building& b) override { storage.update(b); }

    void remove(int id) override { storage.remove<Building>(id); }
};
