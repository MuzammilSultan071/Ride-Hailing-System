#pragma once
#include "bplus.hpp"
#include <atomic>
#include <chrono>
#include <climits>
#include <map>
#include <set>
#include <string>
#include <tuple>

namespace ride {
using Money = long long; // paise
using Cell = std::pair<int, int>;
struct Point {
    int x, y;
};
struct Driver {
    int id;
    std::string name;
    int type;
    Point pos;
    int active = 0;
    Money earned = 0;
    bool retired = false;
};
struct Passenger {
    int id;
    std::string name, phone;
    int active = 0, count = 0;
};
struct Trip {
    int id, driver, passenger, type;
    int hundredths = 0;
    Money fare = 0;
    bool done() const { return hundredths > 0; }
};
struct Snapshot {
    std::vector<Driver> drivers;
    std::vector<Passenger> passengers;
    std::vector<Trip> trips;
    int last = 0;
    void validate() const;
};
enum class Mode { Global, Readers, Fine };
inline thread_local long long waitNs = 0;
template <class Lock> void acquire(Lock &lock) {
    using Clock = std::chrono::steady_clock;
    auto start = Clock::now();
    lock.lock();
    waitNs += std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - start).count();
}

class Engine {
    struct Rider : Passenger {
        std::mutex mutex;
    };
    struct Bucket {
        std::mutex mutex;
        std::map<int, Driver *> members;
    };
    BPlus<Driver> drivers;
    BPlus<Rider> riders;
    BPlus<Trip> trips;
    std::set<std::string> phones;
    std::map<Cell, Bucket> grid;
    std::atomic<long long> last{0};
    Mode mode;
    std::shared_mutex gate;
    std::mutex global;
    static Cell cell(Point p) {
        auto floor5 = [](int v) { return v / 5 - (v % 5 < 0); };
        return {floor5(p.x), floor5(p.y)};
    }
    // All concurrent operations choose the same policy for this engine.
    struct Guard {
        std::unique_lock<std::mutex> one;
        std::unique_lock<std::shared_mutex> write;
        std::shared_lock<std::shared_mutex> read;
        Guard(Engine &e, bool query = false, bool freeze = false)
            : one(e.global, std::defer_lock), write(e.gate, std::defer_lock),
              read(e.gate, std::defer_lock) {
            if (e.mode == Mode::Global)
                acquire(one);
            else if (freeze || (!query && e.mode == Mode::Readers))
                acquire(write);
            else
                acquire(read);
        }
    };
    static bool validName(const std::string &s) {
        return s.size() <= 49 && s.find_first_not_of(" ") != std::string::npos &&
               s.find_first_not_of(" abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ") ==
                   std::string::npos;
    }
    static bool validPhone(const std::string &s) {
        return s.size() == 10 && s.find_first_not_of("0123456789") == std::string::npos;
    }
    void install(Driver d) {
        auto ptr = std::make_shared<Driver>(d);
        if (!validName(d.name) || d.type < 0 || d.type > 1 || !drivers.insert(d.id, ptr))
            throw std::invalid_argument("invalid or duplicate driver");
        if (!d.retired)
            grid[cell(d.pos)].members.emplace(d.id, ptr.get());
    }
    void install(Passenger p) {
        auto ptr = std::make_shared<Rider>();
        static_cast<Passenger &>(*ptr) = p;
        if (!validName(p.name) || !validPhone(p.phone) || phones.contains(p.phone) ||
            !riders.insert(p.id, ptr))
            throw std::invalid_argument("invalid or duplicate passenger/mobile");
        phones.insert(p.phone);
    }

  public:
    explicit Engine(Mode m = Mode::Fine) : mode(m) {}
    explicit Engine(const Snapshot &s, Mode m = Mode::Fine) : mode(m) {
        s.validate();
        last = s.last;
        for (auto d : s.drivers)
            install(d);
        for (auto p : s.passengers)
            install(p);
        for (auto t : s.trips)
            if (!trips.insert(t.id, std::make_shared<Trip>(t)))
                throw std::invalid_argument("duplicate trip");
    }
    void driver(int id, std::string name, int type, Point p) {
        Guard g(*this, false, true);
        install(Driver{id, name, type, p});
    }
    void passenger(int id, std::string name, std::string phone) {
        Guard g(*this, false, true);
        install(Passenger{id, name, phone});
    }
    bool move(int id, Point p) {
        Guard g(*this, false, true);
        auto d = drivers.get(id);
        if (!d || d->retired)
            return false;
        auto old = cell(d->pos), dest = cell(p);
        if (old != dest) {
            grid[dest].members.emplace(id, d.get());
            auto &members = grid.at(old).members;
            members.erase(id);
            if (members.empty())
                grid.erase(old);
        }
        d->pos = p;
        return true;
    }
    bool retire(int id) {
        Guard g(*this, false, true);
        auto d = drivers.get(id);
        if (!d || d->active || d->retired)
            return false;
        auto c = cell(d->pos);
        auto &members = grid.at(c).members;
        members.erase(id);
        if (members.empty())
            grid.erase(c);
        d->retired = true;
        return true;
    }
    // Return a positive trip ID, or zero for a rejected request.
    int book(int pid, Point pickup, int pref = -1) {
        Guard g(*this);
        auto p = riders.get(pid);
        if (!p || pref < -1 || pref > 1)
            return 0;
        std::unique_lock person(p->mutex, std::defer_lock);
        if (mode == Mode::Fine)
            acquire(person);
        if (p->active)
            return 0;
        auto [x, y] = cell(pickup);
        std::vector<std::unique_lock<std::mutex>> locks;
        Driver *best = nullptr;
        long long distance = 26;
        // Ascending cell order prevents cycles. Earlier cells remain locked.
        for (int a = x - 1; a <= x + 1; ++a)
            for (int b = y - 1; b <= y + 1; ++b) {
                auto it = grid.find({a, b});
                if (it == grid.end())
                    continue;
                auto &bucket = it->second;
                if (mode == Mode::Fine) {
                    locks.emplace_back(bucket.mutex, std::defer_lock);
                    acquire(locks.back());
                }
                for (auto [id, d] : bucket.members) {
                    if (d->active || (pref != -1 && d->type != pref))
                        continue;
                    long long dx = 1LL * d->pos.x - pickup.x, dy = 1LL * d->pos.y - pickup.y;
                    auto sq = dx * dx + dy * dy;
                    if (sq <= 25 && (sq < distance || (sq == distance && id < best->id))) {
                        best = d;
                        distance = sq;
                    }
                }
            }
        if (!best)
            return 0;
        auto number = ++last;
        if (number > INT_MAX) {
            --last;
            throw std::overflow_error("trip IDs exhausted");
        }
        int id = static_cast<int>(number);
        auto t = std::make_shared<Trip>(Trip{id, best->id, pid, best->type});
        if (!trips.insert(id, t))
            throw std::logic_error("trip ID collision");
        best->active = p->active = id;
        return id;
    }
    Money finish(int id, int hundredths) {
        Guard g(*this);
        auto t = trips.get(id);
        if (!t || hundredths <= 0)
            return -1;
        // Identity fields never change. Acquire the passenger before reading state.
        auto p = riders.get(t->passenger);
        auto d = drivers.get(t->driver);
        std::unique_lock person(p->mutex, std::defer_lock);
        if (mode == Mode::Fine)
            acquire(person);
        if (t->done())
            return -1;
        std::unique_lock area(grid.at(cell(d->pos)).mutex, std::defer_lock);
        if (mode == Mode::Fine)
            acquire(area);
        if (p->active != id || d->active != id)
            throw std::logic_error("broken reservation");
        Money fare = hundredths * (t->type == 0 ? 10LL : 5LL);
        if (d->earned > LLONG_MAX - fare)
            throw std::overflow_error("earnings overflow");
        t->hundredths = hundredths;
        t->fare = fare;
        d->earned += fare;
        ++p->count;
        d->active = p->active = 0;
        return fare;
    }
    Money earnings(int id) {
        Guard g(*this, true);
        auto d = drivers.get(id);
        if (!d || d->retired)
            return -1;
        std::unique_lock area(grid.at(cell(d->pos)).mutex, std::defer_lock);
        if (mode == Mode::Fine)
            acquire(area);
        return d->earned;
    }
    std::vector<Passenger> range(int lo, int hi) {
        Guard g(*this, false, true);
        std::vector<Passenger> out;
        riders.scan(lo, hi, [&](auto p) { out.push_back(*p); });
        return out;
    }
    Snapshot snapshot() {
        Guard g(*this, false, true);
        Snapshot s;
        s.last = static_cast<int>(last.load());
        drivers.scan(1, INT_MAX, [&](auto p) { s.drivers.push_back(*p); });
        riders.scan(1, INT_MAX, [&](auto p) { s.passengers.push_back(*p); });
        trips.scan(1, INT_MAX, [&](auto p) { s.trips.push_back(*p); });
        return s;
    }
    void audit() {
        {
            Guard g(*this, false, true);
            drivers.validate();
            riders.validate();
            trips.validate();
            size_t expected = 0, actual = 0;
            drivers.scan(1, INT_MAX, [&](auto d) {
                if (!d->retired) {
                    ++expected;
                    if (grid.at(cell(d->pos)).members.at(d->id) != d.get())
                        throw std::logic_error("grid mismatch");
                }
            });
            for (auto &[c, b] : grid)
                actual += b.members.size();
            if (actual != expected)
                throw std::logic_error("stale driver");
        }
        snapshot().validate();
    }
};
} // namespace ride
