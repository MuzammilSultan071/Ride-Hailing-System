#include "storage.hpp"
#include <charconv>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace ride {
static void require(bool ok) {
    if (!ok)
        throw std::invalid_argument("invalid or inconsistent data");
}
void Snapshot::validate() const {
    struct Totals {
        int active = 0, count = 0;
        Money earned = 0;
    };
    std::map<int, Totals> ds, ps;
    std::map<int, int> types;
    std::set<int> retired, ids;
    require(last >= 0);
    for (auto &d : drivers) {
        require(d.id > 0 && ds.try_emplace(d.id).second && d.type >= 0 && d.type <= 1);
        types[d.id] = d.type;
        if (d.retired)
            retired.insert(d.id);
    }
    for (auto &p : passengers)
        require(p.id > 0 && ps.try_emplace(p.id).second);
    for (auto &t : trips) {
        require(t.id > 0 && t.id <= last && ids.insert(t.id).second && ds.contains(t.driver) &&
                ps.contains(t.passenger) && types.at(t.driver) == t.type && t.hundredths >= 0);
        auto &d = ds.at(t.driver);
        auto &p = ps.at(t.passenger);
        require(t.fare == t.hundredths * (t.type == 0 ? 10LL : 5LL));
        if (t.done()) {
            require(d.earned <= LLONG_MAX - t.fare);
            d.earned += t.fare;
            ++p.count;
        } else {
            require(!d.active && !p.active && !retired.contains(t.driver));
            d.active = p.active = t.id;
        }
    }
    for (auto &d : drivers)
        require(d.active == ds.at(d.id).active && d.earned == ds.at(d.id).earned);
    for (auto &p : passengers)
        require(p.active == ps.at(p.id).active && p.count == ps.at(p.id).count);
}
std::string decimal(Money n) {
    return std::to_string(n / 100) + "." + (n % 100 < 10 ? "0" : "") + std::to_string(n % 100);
}
static long long number(const std::string &s) {
    long long n = 0;
    auto [end, err] = std::from_chars(s.data(), s.data() + s.size(), n);
    require(err == std::errc{} && end == s.data() + s.size());
    return n;
}
static Money cents(std::string s) {
    auto dot = s.find('.');
    if (dot != std::string::npos) {
        require(dot > 0 && s.size() - dot <= 3);
        s.append(3 - (s.size() - dot), '0');
        s.erase(dot, 1);
    } else
        s += "00";
    require(s.find_first_not_of("0123456789") == std::string::npos);
    return number(s);
}
int distanceUnits(const std::string &s) {
    auto n = cents(s);
    require(n > 0 && n <= INT_MAX);
    return static_cast<int>(n);
}
void save(const Snapshot &s, const std::string &path) {
    s.validate();
    auto tmp = path + ".tmp";
    std::ofstream f;
    f.exceptions(std::ios::failbit | std::ios::badbit);
    f.open(tmp);
    f << "RIDE1 " << s.last << ' ' << s.drivers.size() << ' ' << s.passengers.size() << ' '
      << s.trips.size() << '\n';
    for (auto &d : s.drivers)
        f << "D " << d.id << ' ' << std::quoted(d.name) << ' ' << d.type << ' ' << d.pos.x << ' '
          << d.pos.y << ' ' << d.active << ' ' << d.earned << ' ' << d.retired << '\n';
    for (auto &p : s.passengers)
        f << "P " << p.id << ' ' << std::quoted(p.name) << ' ' << p.phone << ' ' << p.active << ' '
          << p.count << '\n';
    for (auto &t : s.trips)
        f << "B " << t.id << ' ' << t.driver << ' ' << t.passenger << ' ' << t.type << ' '
          << t.hundredths << ' ' << t.fare << '\n';
    f << "END\n";
    f.close();
    std::filesystem::rename(tmp, path);
}
Snapshot load(const std::string &path) {
    std::ifstream f(path);
    Snapshot s;
    std::string tag;
    size_t nd, np, nt;
    require((f >> tag >> s.last >> nd >> np >> nt) && tag == "RIDE1");
    for (size_t i = 0; i < nd; ++i) {
        Driver d;
        require((f >> tag >> d.id >> std::quoted(d.name) >> d.type >> d.pos.x >> d.pos.y >>
                 d.active >> d.earned >> d.retired) &&
                tag == "D");
        s.drivers.push_back(d);
    }
    for (size_t i = 0; i < np; ++i) {
        Passenger p;
        require((f >> tag >> p.id >> std::quoted(p.name) >> p.phone >> p.active >> p.count) &&
                tag == "P");
        s.passengers.push_back(p);
    }
    for (size_t i = 0; i < nt; ++i) {
        Trip t;
        require((f >> tag >> t.id >> t.driver >> t.passenger >> t.type >> t.hundredths >> t.fare) &&
                tag == "B");
        s.trips.push_back(t);
    }
    require((f >> tag) && tag == "END" && !(f >> tag) && f.eof());
    s.validate();
    return s;
}
// Old files have unquoted names. Count known columns from the right.
Snapshot legacy(const std::string &path) {
    std::ifstream f(path);
    Snapshot s;
    std::string line, tag;
    require((f >> tag >> s.last) && tag == "COUNT");
    std::getline(f, line);
    require(line.find_first_not_of(" \t\r") == std::string::npos);
    std::map<int, int> activeD, activeP;
    auto integer = [](const std::string &token) {
        auto n = number(token);
        require(n >= INT_MIN && n <= INT_MAX);
        return int(n);
    };
    while (std::getline(f, line)) {
        std::istringstream row(line);
        if (!(row >> tag))
            continue;
        std::vector<std::string> v;
        for (std::string word; row >> word;)
            v.push_back(word);
        auto n = v.size();
        auto name = [&](size_t stop) {
            std::string out = v[1];
            for (size_t i = 2; i < stop; i++)
                out += " " + v[i];
            return out;
        };
        if (tag == "D" && n >= 7) {
            s.drivers.push_back({integer(v[0]),
                                 name(n - 5),
                                 integer(v[n - 5]),
                                 {integer(v[n - 4]), integer(v[n - 3])},
                                 integer(v[n - 2]),
                                 cents(v[n - 1])});
        } else if (tag == "P" && n >= 4) {
            s.passengers.push_back({integer(v[0]), name(n - 2), v[n - 2], 0, integer(v[n - 1])});
        } else if (tag == "B" && n == 6) {
            auto dist = cents(v[4]);
            require(dist <= INT_MAX);
            Trip t{integer(v[0]), integer(v[1]), integer(v[2]),
                   integer(v[3]), int(dist),     cents(v[5])};
            if (!t.done()) {
                activeD[t.driver] = t.id;
                activeP[t.passenger] = t.id;
            }
            s.trips.push_back(t);
        } else
            require(false);
    }
    require(f.eof() && s.last >= 0 && size_t(s.last) == s.trips.size());
    for (auto &d : s.drivers) {
        require(d.active == int(activeD.contains(d.id)));
        d.active = activeD[d.id];
    }
    for (auto &p : s.passengers)
        p.active = activeP[p.id];
    s.validate();
    return s;
}
} // namespace ride
