#include "pool.hpp"
#include "storage.hpp"
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <sstream>
using namespace ride;
using namespace std;
static void help() {
    cout << R"(RideCore | cab 0, bike 1, either -1 | distance up to 2 decimal places
driver ID "Full Name" TYPE X Y     passenger ID "Full Name" MOBILE
book PASSENGER X Y PREF            finish TRIP DISTANCE
move DRIVER X Y                    delete DRIVER
range LOW HIGH                     earnings DRIVER
top | available | history | pair | audit | save | quit
race X Y PREF PASSENGER...   (one concurrent batch, up to 16 passengers)
)";
}
template <class... Args> void parse(istringstream &row, Args &&...args) {
    if (!(row >> ... >> args) || !(row >> ws).eof())
        throw invalid_argument("check arguments with help");
}
static bool run(Engine &e, string line) {
    istringstream in(line);
    string op, name, s;
    in >> op;
    int id, type;
    Point p;
    if (op.empty() || op[0] == '#')
        return false;
    if (op == "help")
        help();
    else if (op == "driver") {
        parse(in, id, quoted(name), type, p.x, p.y);
        e.driver(id, name, type, p);
    } else if (op == "passenger") {
        parse(in, id, quoted(name), s);
        e.passenger(id, name, s);
    } else if (op == "book") {
        parse(in, id, p.x, p.y, type);
        int result = e.book(id, p, type);
        if (!result)
            throw invalid_argument(
                "check passenger, active ride, preference or nearby availability");
        cout << "Booked trip " << result << '\n';
    } else if (op == "finish") {
        parse(in, id, s);
        auto amount = e.finish(id, distanceUnits(s));
        if (amount < 0)
            throw invalid_argument("no such active trip");
        cout << "Fare INR " << decimal(amount) << '\n';
    } else if (op == "race") {
        if (!(in >> p.x >> p.y >> type) || type < -1 || type > 1)
            throw invalid_argument("invalid pickup or preference");
        vector<int> ids;
        while (in >> ws && !in.eof()) {
            if (!(in >> id) || ids.size() == 16)
                throw invalid_argument("use 1 to 16 passenger IDs");
            ids.push_back(id);
        }
        if (ids.empty())
            throw invalid_argument("missing passengers");
        Pool pool(ids.size());
        vector<future<int>> jobs;
        for (int pid : ids)
            jobs.push_back(pool.submit([&, pid] { return e.book(pid, p, type); }));
        for (size_t i = 0; i < ids.size(); ++i) {
            int trip = jobs[i].get();
            cout << "Passenger " << ids[i] << " -> "
                 << (trip ? "trip " + to_string(trip) : "rejected") << '\n';
        }
    } else if (op == "move") {
        parse(in, id, p.x, p.y);
        if (!e.move(id, p))
            throw invalid_argument("driver unavailable");
    } else if (op == "delete") {
        parse(in, id);
        if (!e.retire(id))
            throw invalid_argument("missing or busy driver");
    } else if (op == "save")
        return true;
    else {
        if (op == "audit") {
            e.audit();
            cout << "Indexes, grid and bookings OK\n";
        } else if (op == "range") {
            int hi;
            parse(in, id, hi);
            if (id > hi)
                throw invalid_argument("reversed range");
            for (auto &r : e.range(id, hi))
                cout << r.id << " " << r.name << " " << r.phone << " completed " << r.count << '\n';
        } else if (op == "earnings") {
            parse(in, id);
            auto value = e.earnings(id);
            if (value < 0)
                throw invalid_argument("missing driver");
            cout << "INR " << decimal(value) << '\n';
        } else {
            auto state = e.snapshot();
            auto &ds = state.drivers;
            if (op == "history") {
                for (auto &t : state.trips)
                    cout << "Trip " << t.id << " driver " << t.driver << " passenger "
                         << t.passenger << (t.type ? " bike " : " cab ")
                         << (t.done() ? decimal(t.hundredths) + " units INR " + decimal(t.fare)
                                      : "active")
                         << '\n';
            } else if (op == "available") {
                for (auto &d : ds)
                    if (!d.active && !d.retired)
                        cout << d.id << " " << d.name << (d.type ? " bike " : " cab ") << d.pos.x
                             << " " << d.pos.y << '\n';
            } else if (op == "top") {
                erase_if(ds, [](auto &d) { return d.retired; });
                auto stop = ds.begin() + min<size_t>(3, ds.size());
                partial_sort(ds.begin(), stop, ds.end(), [](auto &a, auto &b) {
                    return a.earned == b.earned ? a.id < b.id : a.earned > b.earned;
                });
                for (auto it = ds.begin(); it != stop; ++it)
                    cout << it->id << " " << it->name << " INR " << decimal(it->earned) << '\n';
            } else if (op == "pair") {
                map<pair<int, int>, int> counts;
                for (auto &t : state.trips)
                    if (t.done())
                        ++counts[{t.driver, t.passenger}];
                if (counts.empty())
                    cout << "No completed trips\n";
                else {
                    auto [ids, count] =
                        *max_element(counts.begin(), counts.end(),
                                     [](auto &a, auto &b) { return a.second < b.second; });
                    for (auto &d : ds)
                        if (d.id == ids.first)
                            cout << "Driver " << d.id << " " << d.name;
                    for (auto &r : state.passengers)
                        if (r.id == ids.second)
                            cout << " and passenger " << r.id << " " << r.name << " rides " << count
                                 << '\n';
                }
            } else
                throw invalid_argument("unknown command, use help");
        }
        return false;
    }
    return op != "help";
}
int main(int argc, char **argv) try {
    if (argc > 3) {
        cerr << "ride [snapshot [legacy-file]]\n";
        return 2;
    }
    string path = argc > 1 ? argv[1] : "rides.db";
    bool memory = path == "-";
    bool exists = !memory && filesystem::exists(path);
    if (argc == 3 && exists)
        throw invalid_argument("import needs a new destination");
    Engine engine(argc == 3 ? legacy(argv[2]) : exists ? load(path) : Snapshot{});
    if (argc == 3 && !memory)
        save(engine.snapshot(), path);
    help();
    string line;
    while (cout << "> " && getline(cin, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line == "quit")
            break;
        bool dirty;
        try {
            dirty = run(engine, line);
        } catch (const invalid_argument &ex) {
            cerr << "Rejected: " << ex.what() << '\n';
            continue;
        }
        if (dirty) {
            if (!memory)
                save(engine.snapshot(), path);
            cout << (memory ? "OK (memory only)" : "Saved") << '\n';
        }
    }
} catch (const exception &ex) {
    cerr << "Stopped: " << ex.what() << '\n';
    return 1;
}
