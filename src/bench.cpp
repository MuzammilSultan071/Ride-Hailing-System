#include "pool.hpp"
#include "storage.hpp"
#include <iostream>
#include <numeric>
#include <sys/resource.h>
using namespace ride;
using Clock = std::chrono::steady_clock;
struct Sample {
    double us, wait;
};
int main(int argc, char **argv) {
    if (argc != 5)
        return 2;
    std::string policy = argv[1], mix = argv[3];
    int workers = std::stoi(argv[2]);
    auto mode = policy == "global" ? Mode::Global : policy == "rw" ? Mode::Readers : Mode::Fine;
    int period = mix == "reads" ? 5 : 1;
    constexpr int size = 20000;
    Engine engine(mode);
    for (int k = 1; k <= size / period; ++k) {
        engine.driver(k, "Cab", 0, {20 * k, 0});
        engine.passenger(k, "Rider", std::to_string(1000000000 + k));
    }
    Pool pool(workers, 64);
    std::vector<std::future<Sample>> jobs;
    jobs.reserve(size);
    auto start = Clock::now();
    for (int i = 0; i < size; i++) {
        int k = i / period + 1;
        jobs.push_back(pool.submit([&, i, k, sent = Clock::now()] {
            waitNs = 0;
            if (i % period == 0) {
                int id = engine.book(k, {20 * k, 0});
                if (!id || engine.finish(id, 100) != 1000)
                    throw std::logic_error("trip failure");
            } else if (engine.earnings(k) < 0)
                throw std::logic_error("lookup failure");
            return Sample{std::chrono::duration<double, std::micro>(Clock::now() - sent).count(),
                          waitNs / 1000.0};
        }));
    }
    jobs.back().wait();
    // FIFO dequeue does not guarantee FIFO completion.
    for (auto &j : jobs)
        j.wait();
    double seconds = std::chrono::duration<double>(Clock::now() - start).count();
    rusage ru{};
    getrusage(RUSAGE_SELF, &ru);
    double avg = 0, wait = 0;
    std::vector<double> times;
    for (auto &j : jobs) {
        auto s = j.get();
        avg += s.us;
        wait += s.wait;
        times.push_back(s.us);
    }
    std::sort(times.begin(), times.end());
    engine.audit();
    auto state = engine.snapshot();
    if (state.trips.size() != size_t(size / period))
        return 3;
    std::set<int> seen;
    int duplicates = 0;
    for (auto &t : state.trips) {
        if (!t.done() || t.driver != t.passenger)
            return 4;
        duplicates += !seen.insert(t.driver).second;
    }
    std::cout << policy << ',' << workers << ',' << mix << ',' << argv[4] << ',' << size << ','
              << size / seconds << ',' << avg / size << ',' << times[size * 95 / 100 - 1] << ','
              << wait / size << ',' << ru.ru_maxrss << ',' << duplicates << ",0\n";
    return duplicates ? 5 : 0;
}
