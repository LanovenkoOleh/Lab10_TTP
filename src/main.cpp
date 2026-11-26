#include "BuildingRepository.h"
#include "ReadingCommand.h"
#include <iostream>
int main() {

    try {

        auto storage = createStorage("meters_lab10.db"); storage.sync_schema(true);

        BuildingRepository buildings(storage); ReadingRepository readings(storage);

        ReadingPublisher publisher;

        auto logger = std::make_shared<ReadingLogger>("readings.log");

        auto stats = std::make_shared<ConsumptionStatistics>();

        publisher.subscribe(logger); publisher.subscribe(stats);

        ReadingService service(readings, publisher);

        int building = buildings.add({0, "10 Central Street", "Center", 40});

        std::cout << "\n1. Receive reading / Observer\n";

        int id = service.receive({0, building, "Electricity", "2026-11-25", 150});

        std::cout << "\n2. State and Command\n";

        CommandInvoker invoker; ProcessCommand process(service, id); VerifyCommand verify(service, id);

        try {
            invoker.run(process); } catch (const std::logic_error& e) { std::cout << "Rejected transition: " << e.what() << '\n'; 
            }

        invoker.run(verify); std::cout << readings.findById(id).status << '\n';

        invoker.run(process); std::cout << readings.findById(id).status << '\n';

        std::cout << "\n3. Strategy (current=150, average=120, tolerance=20)\n";

        DeviationCalculator calc;

        DeviationInput x{readings.findById(id).value, 120, 20};

        double absolute = service.evaluate(id, 120, 20, calc);

        std::cout << "Absolute: " << absolute << '\n';

        calc.setStrategy(std::make_unique<RelativeDeviation>()); std::cout << "Relative: " << calc.calculate(x) << "%\n";

        calc.setStrategy(std::make_unique<NormalizedDeviation>()); std::cout << "Normalized: " << calc.calculate(x) << '\n';

        std::cout << "\n4. Unsubscribe statistics and reject another reading\n";

        publisher.unsubscribe(stats);

        int second = service.receive({0, building, "Electricity", "2026-11-26", 140});

        RejectCommand reject(service, second); invoker.run(reject);

        std::cout << readings.findById(second).status << "; statistics count=" << stats->count() << '\n';

        std::cout << "\n5. Persisted state history\n";

        for (int reading : {id, second}) for (auto& h : readings.history(reading))
            std::cout << h.readingId << ": " << h.oldStatus << " -> " << h.newStatus << " | " << h.changedAt << '\n';

        return 0;

    } 
    catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; 
    }
}
