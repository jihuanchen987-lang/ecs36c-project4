# Circuit Board Routing Analysis

## Data

Measurements were collected in the supplied Linux development container, using
the Makefile's `-O0 -std=c++20` build. Each input was measured once, without
`--reroute` and without Valgrind. Raw results are retained in
`simple_timing.txt`, `countdown_timing.txt`, and `clock_timing.txt`.

| System | CPU EPS |
|--------|---------|
| Instructor | 5671.61 |
| Student | 454.41 |

| Scaling | Multiplier |
|---------|------------|
| I-to-S | 12.48126142 |

Instructor-to-student time scaling is 5671.61 / 454.41. All instructor **time**
cells below are multiplied by this factor and rounded to the nearest ns.
Counts are unchanged. CPU EPS is from a single-thread sysbench run with
`--cpu-max-prime=20000`; its raw output is in `sysbench_student.txt`.

| File | I Nets | I Layers | I Net Time (ns) | I Route Time (ns) | I Layers Time (ns) | S Nets | S Layers | S Net Time (ns) | S Route Time (ns) | S Layers Time (ns) |
|------|--------|----------|-----------------|-------------------|--------------------|--------|----------|-----------------|-------------------|--------------------|
| simple.net | 14 | 3 | 1,997,526 | 131,958,136 | 13,986,814 | 14 | 3 | 911,419 | 54,452,457 | 898,420 |
| countdown.net | 37 | 8 | 8,470,620 | 1,940,567,803 | 61,631,433 | 37 | 8 | 629,044 | 386,752,197 | 4,528,297 |
| clock.net | 87 | 13 | 11,386,031 | 13,390,958,678 | 473,084,541 | 87 | 13 | 1,946,427 | 2,723,551,482 | 75,175,354 |

The student net, route, and layers time columns correspond to the application's
`Board From Netlist`, `Route Layers`, and `Minimize Layers` fields.
The original instructor time triples, before scaling, were:

- simple: (160042, 10572500, 1120625) ns.
- countdown: (678667, 155478500, 4937917) ns.
- clock: (912250, 1072885042, 37903584) ns.

## Analysis

### Is there deviation in the number of nets or layers from routing? If so, can you explain the deviation?

There is no observed deviation: simple has 14 nets and 3 layers, countdown
has 37 nets and 8 layers, and clock has 87 nets and 13 layers, matching the
instructor's counts. The reported net count is the total netlist circuit
count. VCC and GND use dedicated planes, and NC is unconnected; these names
remain in the netlist but are excluded from routed layers. Matching layer
counts alone does not prove identical routes or connectivity, and all three saved Linux boards were separately verified with no broken
or shorted nets (`verify_results.txt`).

### How is your netlist performing compared to the instructors? What appears to be the dominant time constraint?

The measured board-from-netlist times are 45.63%, 7.43%, 17.09% of the scaled instructor times for simple, countdown, and clock, respectively. All are below the scaled references. The timer measures board construction after file loading, rather than
the CSV parsing itself. Source inspection shows pin scans, creation of
initial nets/layers, and copying of the netlist and pin data. These are the
expected construction costs. The measurements do not separately profile
allocation, copying, and trie lookups, so their individual contributions
cannot be established from these totals.

### How is your routing performing compared to the instructors? What appears to be the dominant time constraint?

The measured routing times are 41.26%, 19.93%, 20.34% of the scaled instructor times, respectively. Routing is the dominant timed phase for every input, accounting for 96.78%, 98.68%, 97.25% of total time, respectively. The implementation runs a Dijkstra search for each routed circuit,
using the custom binary min heap, and reconstructs the resulting paths.
Grid exploration, neighbor relaxation, and heap operations are the expected
principal costs. With V vertices and E grid edges, one conventional heap
Dijkstra search is O((V + E) log V), before reconstruction. This explains
why larger grids and more routed circuits increase work; identifying the
dominant operation within routing would require profiling.

### How is your layer minimization performing compared to the instructors? What appears to be the dominant time constraint?

The measured minimization times are 6.42%, 7.35%, 15.89% of the scaled instructor times, respectively. The final layer counts match the instructor. The implementation builds
a graph of conflicting nets, selects a large clique as a seed, and performs
backtracking coloring while reducing the color limit. Conflict detection
and coloring search are the main algorithmic costs. Backtracking has
exponential worst-case behavior and can dominate on difficult conflict
graphs; these measurements do not isolate it from conflict construction.
The greedy clique is a valid lower bound, but is not guaranteed maximum.

## Limits of the comparison

All three measured phases are faster than the CPU-scaled references in this
single-run comparison. Sysbench normalization is an approximate adjustment
for different machines and does not capture memory, compiler, scheduling,
or every effect of virtualization. Single runs also have timing variability;
these results do not establish class-wide ranking or an extra-credit award.
Windows validation timings are kept separately and were not mixed into this
Linux comparison. The reroute optimization is excluded from the baseline.
