#include "pool.hpp"
#include "storage.hpp"
#include <barrier>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <numeric>
#include <random>
using namespace ride;
#define CHECK(x)                                                                                   \
    do {                                                                                           \
        if (!(x))                                                                                  \
            throw std::runtime_error(#x);                                                          \
    } while (false)
template <class F> void rejects(F f) {
    try {
        f();
    } catch (const std::invalid_argument &) {
        return;
    }
    throw std::runtime_error("accepted invalid input");
}
std::string phone(int id) { return std::to_string(1000000000 + id); }
void tree() {
    BPlus<int, 3> index;
    std::vector<int> v(10000);
    std::iota(v.begin(), v.end(), 1);
    std::shuffle(v.begin(), v.end(), std::mt19937(71));
    for (int k : v)
        CHECK(index.insert(k, std::make_shared<int>(k)));
    CHECK(!index.insert(37, std::make_shared<int>(2)));
    index.validate();
    int i = 31;
    index.scan(31, 9078, [&](auto x) { CHECK(*x == i++); });
    CHECK(i == 9079 && !index.get(10001));
    BPlus<int, 7> parallel;
    Pool pool(8);
    std::vector<std::future<void>> tasks;
    for (int j = 0; j < 8; ++j)
        tasks.push_back(pool.submit([&, j] {
            for (size_t k = j; k < v.size(); k += 8) {
                CHECK(parallel.insert(v[k], std::make_shared<int>(v[k])));
                CHECK(*parallel.get(v[k]) == v[k]);
                auto found = parallel.get(v[v.size() - 1 - k]);
                CHECK(!found || *found == v[v.size() - 1 - k]);
            }
        }));
    for (auto &t : tasks)
        t.get();
    parallel.validate();
    for (auto k : v)
        CHECK(*parallel.get(k) == k);
}
void basics() {
    Engine e;
    e.driver(2, "Cab Two", 0, {3, -4});
    e.driver(1, "Cab One", 0, {-3, 4});
    e.driver(3, "Bike", 1, {0, 0});
    e.passenger(1, "Test Rider", phone(1));
    rejects([&] { e.passenger(2, "Test", phone(1)); });
    rejects([&] { e.driver(1, "Test", 0, {1, 1}); });
    CHECK(!e.book(2, {0, 0}) && !e.book(1, {-6, -6}));
    CHECK(e.book(1, {0, 0}, 0) == 1 && !e.retire(1));
    CHECK(!e.book(1, {0, 0}) && e.finish(1, 0) == -1);
    CHECK(e.finish(1, distanceUnits("2.35")) == 2350 && e.earnings(1) == 2350);
    CHECK(e.finish(1, 100) == -1 && e.retire(1));
    CHECK(e.move(3, {INT_MIN, INT_MAX}));
    CHECK(!e.book(1, {INT_MAX, INT_MIN}));
    CHECK(e.book(1, {INT_MIN, INT_MAX}, 1) == 2);
    auto file = (std::filesystem::temp_directory_path() /
                 ("ride-test-" +
                  std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())))
                    .string();
    save(e.snapshot(), file);
    Engine restored(load(file));
    restored.audit();
    CHECK(restored.range(1, 1).at(0).name == "Test Rider");
    CHECK(restored.finish(2, 130) == 650 && restored.book(1, {0, 0}) == 3);
    std::ofstream(file) << "RIDE1 3 1 1 1\n";
    rejects([&] { load(file); });
    std::filesystem::remove(file);
    Engine old(legacy("examples/legacy.txt"));
    CHECK(old.finish(2, 200) == 1000 && old.earnings(1) == 1250);
    old.audit();
    rejects([] { distanceUnits("2.999"); });
}
template <class F> int race(Pool &pool, F f) {
    std::barrier start(16);
    std::vector<std::future<int>> tasks;
    for (int i = 1; i <= 16; ++i)
        tasks.push_back(pool.submit([&, i]() -> int {
            start.arrive_and_wait();
            return f(i);
        }));
    int won = 0;
    for (auto &t : tasks)
        won += t.get();
    return won;
}
void contention(Mode mode) {
    Engine e(mode);
    Pool pool(16);
    for (int i = 1; i <= 16; ++i)
        e.passenger(i, "Rider", phone(i));
    e.driver(1, "One", 0, {0, 0});
    for (int round = 1; round <= 50; ++round) {
        CHECK(race(pool, [&](int id) { return e.book(id, {0, 0}) > 0; }) == 1);
        e.audit();
        CHECK(race(pool, [&](int) { return e.finish(round, 100) == 1000; }) == 1);
    }
    CHECK(e.earnings(1) == 50000);
    for (int i = 2; i <= 16; ++i)
        e.driver(i, "Other", 0, {0, 0});
    CHECK(race(pool, [&](int) { return e.book(1, {0, 0}) > 0; }) == 1);
    CHECK(e.finish(51, 100) == 1000);
    CHECK(race(pool, [&](int i) { return e.book(i, {0, 0}) > 0; }) == 16);
    e.audit();
}
void mixed() {
    Engine e;
    Pool pool(8, 4);
    for (int i = 1; i <= 64; ++i) {
        e.driver(i, "Driver", 0, {i * 20, 0});
        e.passenger(i, "Rider", phone(i));
    }
    std::vector<std::future<void>> tasks;
    for (int i = 0; i < 12000; ++i)
        tasks.push_back(pool.submit([&, i] {
            int k = i % 64 + 1;
            if (i % 179 == 0)
                e.snapshot().validate();
            if (i % 17 == 0)
                CHECK(e.move(k, {k * 20 - (i % 2), 0}));
            auto id = e.book(k, {k * 20, 0});
            if (id)
                CHECK(e.finish(id, 125) == 1250);
            CHECK(e.earnings(k) >= 0);
        }));
    for (auto &t : tasks)
        t.get();
    e.audit();
    auto finalState = e.snapshot();
    for (auto &t : finalState.trips)
        CHECK(t.done());
    auto bad = pool.submit([] { throw std::invalid_argument("sample"); });
    rejects([&] { bad.get(); });
}
// Compare the grid with an independent exhaustive search on the same inputs.
void spatial() {
    Engine e;
    std::mt19937 rng(71);
    std::uniform_int_distribution<int> coord(-50, 50);
    std::vector<Point> positions(501);
    e.passenger(1, "Sample", phone(1));
    for (int i = 1; i <= 500; ++i) {
        positions[i] = {coord(rng), coord(rng)};
        e.driver(i, "Sample", i % 2, positions[i]);
    }
    for (int n = 0; n < 1500; ++n) {
        int moved = n % 500 + 1;
        positions[moved] = {coord(rng), coord(rng)};
        CHECK(e.move(moved, positions[moved]));
        int best = 0, dist = 26, pref = n % 3 - 1;
        Point q{coord(rng), coord(rng)};
        for (int i = 1; i <= 500; ++i) {
            if (pref != -1 && i % 2 != pref)
                continue;
            int dx = q.x - positions[i].x, dy = q.y - positions[i].y;
            if (dx * dx + dy * dy < dist) {
                best = i;
                dist = dx * dx + dy * dy;
            }
        }
        int id = e.book(1, q, pref);
        CHECK(bool(id) == bool(best));
        if (id) {
            CHECK(e.snapshot().trips.back().driver == best);
            CHECK(e.finish(id, 100) > 0);
        }
    }
    e.audit();
}
int main() {
    spatial();
    std::cout << "PASS 1500 grid vs exhaustive searches with moving drivers\n";
    tree();
    std::cout << "PASS shuffled and concurrent B+ splits, point and range queries\n";
    basics();
    std::cout << "PASS lifecycle, spatial boundaries, legacy import and recovery\n";
    for (auto m : {Mode::Global, Mode::Readers, Mode::Fine})
        contention(m);
    std::cout << "PASS 150 single-driver races, 150 completion races, passenger contention\n";
    mixed();
    std::cout << "PASS 12000 mixed tasks with snapshots, moves and final audit\n";
}
