# RideCore

A C++20 ride-hailing simulator for studying how ordered indexes, location search and concurrent reservations work together. Based on [the original C project](https://github.com/MuzammilSultan071/Ride-Hailing-System/blob/main/ride_booking_1.c).

**Start here** · [Build and study plan](docs/PLAN.md) · [Benchmark analysis](docs/BENCHMARKS.md) · [Measurements](docs/results.csv)

## See two passengers compete for one cab

Use Linux or Ubuntu under WSL2 with GCC 13+ and GNU Make. On Ubuntu 24.04, install the build tools with `sudo apt install build-essential`. From the extracted RideCore directory run

```bash
make -j2
make test
./build/ride - < examples/demo.txt
```

Cab 7 is at (3,4), exactly five units from pickup. Passengers 11 and 12 request it in one batch. One gets trip 1. The winner depends on scheduling. The other gets rejected. Finishing at 2.50 units credits ₹25.00 once. The audit checks the B+ trees, location grid, active reservations and account totals. The dash selects memory-only mode.

## Try the console

Run `./build/ride` for an automatically saved session. Paste these lines one at a time in a fresh session.

```text
driver 7 "Cab Seven" 0 3 4
driver 9 "Bike Nine" 1 -1 0
passenger 11 "Rider One" 1000000011
passenger 12 "Rider Two" 1000000012
book 11 0 0 -1
history
finish 1 3.25
earnings 9
move 9 100 100
race 0 0 0 11 12
available
history
finish 2 2.50
range 10 20
top
pair
delete 7
audit
quit
```

The first request prefers either type and chooses the nearer bike. The second batch only accepts a cab. Run `help` for syntax. IDs are positive integers. Names accept letters and spaces up to 49 characters. Mobile numbers must be unique ten-digit strings. Vehicle codes are 0 for cab and 1 for bike. Only requests allow -1. The fare per unit is ₹10 or ₹5 respectively.

## Saved data

The default file is `rides.db`. Supply another path as the first argument. Each successful mutation or batch triggers one whole-state snapshot. Use only one process per file. The plain text contains names and phone numbers. Use synthetic data and keep snapshots out of Git.

To import an old C file, make a copy first. The destination must be new.

```bash
./build/ride converted.db examples/legacy.txt
# For your own file use a different new destination
./build/ride mine.db /path/to/data.txt
```

The old format stores names without quotes. The importer reads numeric columns from the right and collapses repeated spaces. It rejects missing drivers from deleted history, multiple active rides for a passenger, incomplete histories and mismatched totals, including old float rounding discrepancies. Review those records manually. It never writes back to the source. The supplied example has one completed trip and one active trip. Try `finish 2 2`, then `audit`.

## Reproduce the checks

```bash
make test
make tsan
make sanitize
make -s bench > my-results.csv
python3 tests/summarize.py my-results.csv
```

Use a fresh build after changing compiler options with `make clean`. Tests run from the project root. Benchmarks require Linux. The Python helper uses the standard library. The sanitizer targets compile separate executables. On a traced runner where LeakSanitizer fails to initialize, use `ASAN_OPTIONS=detect_leaks=0 make sanitize` and rerun the default target on an unrestricted host for leak coverage.

## Project boundaries

This is a single-process educational engine. The console is sequential except for `race`. Benchmarks and stress tests submit concurrent work directly to the engine. The tree is in memory. Saving rewrites the full snapshot via a temporary file and rename. There is no write-ahead log, fsync guarantee, physical B+ deletion, GPS routing, HTTP server or cross-process locking. The time to save is excluded from the benchmark.
