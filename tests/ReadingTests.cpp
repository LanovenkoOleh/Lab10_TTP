#include <gtest/gtest.h>
#include "BuildingRepository.h"
#include "ReadingCommand.h"
#include <sqlite3.h>
#include <filesystem>

TEST(State, ValidTransitions) {
    ReadingContext c("Received"); c.verify(); EXPECT_EQ(c.name(), "Verified");
    c.process(); EXPECT_EQ(c.name(), "Processed");
    EXPECT_THROW(c.reject(), std::logic_error);
}
TEST(State, InvalidTransitions) {
    ReadingContext c("Received"); EXPECT_THROW(c.process(), std::logic_error);
    EXPECT_EQ(c.name(), "Received"); c.reject(); EXPECT_EQ(c.name(), "Invalid");
    EXPECT_THROW(c.verify(), std::logic_error);
}
TEST(State, RejectVerified) {
    ReadingContext c("Verified"); c.reject(); EXPECT_EQ(c.name(), "Invalid");
}
TEST(Strategy, RuntimeReplacement) {
    DeviationCalculator c; DeviationInput x{150,120,20};
    EXPECT_DOUBLE_EQ(c.calculate(x),30);
    c.setStrategy(std::make_unique<RelativeDeviation>()); EXPECT_DOUBLE_EQ(c.calculate(x),25);
    c.setStrategy(std::make_unique<NormalizedDeviation>()); EXPECT_DOUBLE_EQ(c.calculate(x),1.5);
}
TEST(Strategy, InvalidParameters) {
    RelativeDeviation r; NormalizedDeviation n;
    EXPECT_THROW(r.calculate({10,0,2}),std::invalid_argument);
    EXPECT_THROW(n.calculate({10,5,0}),std::invalid_argument);
    EXPECT_THROW(n.calculate({-10,5,2}),std::invalid_argument);
}
class Counter : public ReadingObserver {
public:
    int received=0, anomalies=0;
    void update(const ReadingEvent& e) override { if(e.type==EventType::Received) ++received; else ++anomalies; }
};
TEST(Observer, SubscribeUnsubscribeAndExpiry) {
    ReadingPublisher p; auto a=std::make_shared<Counter>(); auto b=std::make_shared<Counter>();
    p.subscribe(a); p.subscribe(a); p.subscribe(b);
    p.notify({EventType::Received,{}}); p.notify({EventType::Anomaly,{}});
    EXPECT_EQ(a->received,1); EXPECT_EQ(b->anomalies,1);
    p.unsubscribe(b); p.notify({EventType::Received,{}});
    EXPECT_EQ(a->received,2); EXPECT_EQ(b->received,1);
    a.reset(); EXPECT_NO_THROW(p.notify({EventType::Anomaly,{}}));
}
TEST(Observer, Statistics) {
    ConsumptionStatistics s;
    s.update({EventType::Received,{0,1,"Electricity","2026-11-25",100}});
    s.update({EventType::Received,{0,1,"Electricity","2026-11-26",200}});
    s.update({EventType::Anomaly,{}});
    EXPECT_EQ(s.count(),2); EXPECT_EQ(s.anomalyCount(),1); EXPECT_DOUBLE_EQ(s.average(),150);
}
class Integration : public testing::Test {
protected:
    Storage storage = createStorage(":memory:");
    BuildingRepository buildings{storage}; ReadingRepository readings{storage};
    ReadingPublisher publisher; ReadingService service{readings,publisher}; int building=0;
    void SetUp() override { storage.sync_schema(); building=buildings.add({0,"Test","Center",10}); }
    int receive(double value=150) { return service.receive({0,building,"Electricity","2026-11-25",value}); }
};
TEST_F(Integration, StateHistoryAndCommand) {
    int id=receive(); CommandInvoker invoker; VerifyCommand v(service,id); ProcessCommand p(service,id);
    EXPECT_THROW(invoker.run(p),std::logic_error); EXPECT_TRUE(readings.history(id).empty());
    invoker.run(v); invoker.run(p); auto h=readings.history(id);
    ASSERT_EQ(h.size(),2); EXPECT_EQ(h[0].oldStatus,"Received"); EXPECT_EQ(h[1].newStatus,"Processed");
    EXPECT_EQ(readings.findById(id).status,"Processed");
}
TEST_F(Integration, EventsAndAnomalyThreshold) {
    auto counter=std::make_shared<Counter>(); publisher.subscribe(counter);
    int id=receive(); DeviationCalculator c;
    EXPECT_DOUBLE_EQ(service.evaluate(id,120,30,c),30); EXPECT_EQ(counter->anomalies,0);
    EXPECT_DOUBLE_EQ(service.evaluate(id,120,20,c),30); EXPECT_EQ(counter->anomalies,1); EXPECT_EQ(counter->received,1);
}
TEST_F(Integration, BadReading) {
    EXPECT_THROW(receive(-1),std::invalid_argument); EXPECT_TRUE(readings.findAll().empty());
    EXPECT_THROW(service.receive({0,999999,"Electricity","2026-11-25",150}),std::exception);
    EXPECT_TRUE(readings.findAll().empty());
}
TEST(Database, RollbackWhenHistoryInsertFails) {
    const auto file=std::filesystem::temp_directory_path()/"lab10_rollback_test.sqlite";
    std::filesystem::remove(file);
    struct Cleanup { std::filesystem::path file; ~Cleanup(){ std::error_code ec; std::filesystem::remove(file,ec); } } cleanup{file};
    auto s=createStorage(file.string()); s.sync_schema();
    BuildingRepository b(s); ReadingRepository r(s); ReadingPublisher p; ReadingService service(r,p);
    int building=b.add({0,"Test","Center",10}); int id=service.receive({0,building,"Water","2026-11-25",50});
    sqlite3* raw=nullptr; int rc=sqlite3_open(file.string().c_str(),&raw);
    std::unique_ptr<sqlite3,decltype(&sqlite3_close)> db(raw,sqlite3_close);
    ASSERT_EQ(rc,SQLITE_OK);
    ASSERT_EQ(sqlite3_exec(db.get(),"CREATE TRIGGER fail_history BEFORE INSERT ON ReadingHistory BEGIN SELECT RAISE(ABORT, 'test failure'); END;",nullptr,nullptr,nullptr),SQLITE_OK);
    EXPECT_THROW(service.verify(id),std::exception);
    EXPECT_EQ(r.findById(id).status,"Received"); EXPECT_TRUE(r.history(id).empty());
    ASSERT_EQ(sqlite3_exec(db.get(),"DROP TRIGGER fail_history",nullptr,nullptr,nullptr),SQLITE_OK);
    service.verify(id); EXPECT_EQ(r.findById(id).status,"Verified"); ASSERT_EQ(r.history(id).size(),1);
}
