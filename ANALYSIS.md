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

There is no deviation in the reported counts. Simple has 14 nets and 3
layers, countdown has 37 nets and 8 layers, and clock has 87 nets and 13
layers, matching the instructor's results. The total netlist count includes
VCC, GND, and NC, but these circuits do not receive routed layers. All three
generated boards passed verification with no broken or shorted nets.

### How is your netlist performing compared to the instructors? What appears to be the dominant time constraint?

Board construction takes 45.63%, 7.43%, and 17.09% of the scaled instructor
times for simple, countdown, and clock, respectively. The main construction
work is scanning and copying pin data and creating each circuit's initial
layer. In particular, adding a pin checks existing pin locations for
duplicates, so larger pin collections require more comparisons. This timer
starts after the netlist file has been loaded; CSV parsing is outside this
measurement.

### How is your routing performing compared to the instructors? What appears to be the dominant time constraint?

Routing takes 41.26%, 19.93%, and 20.34% of the scaled instructor times for
the three inputs. It is the dominant phase overall, using 96.78%, 98.68%,
and 97.25% of total time. The main computational cost is running one
Dijkstra search per routed net. Each search visits grid vertices, relaxes
neighboring edges, and updates the custom min heap before reconstructing
paths to the other pins. A heap-based search costs O((V + E) log V), where
V and E are the grid's vertex and edge counts. More nets and larger grids
therefore increase routing work.

### How is your layer minimization performing compared to the instructors? What appears to be the dominant time constraint?

Layer minimization takes 6.42%, 7.35%, and 15.89% of the scaled instructor
times, while producing the same 3, 8, and 13 layers. Its main computational
costs are constructing the net-conflict graph and backtracking through
color assignments. Conflict construction collects and sorts trace points
to find nets sharing a location. The coloring stage seeds a large clique,
then tries successively smaller color limits. When a color choice blocks
later vertices, it backtracks and tries another assignment. This search
has exponential worst-case cost, so difficult conflict graphs can make
coloring expensive.

The CPU scaling factor is 12.48126142 because the instructor's sysbench
result was 5671.61 EPS and ours was 454.41 EPS. The lower student CPU result
increases the instructor reference times when scaling them to our system.
These comparisons use the measured container EPS; the EPS value alone does
not identify the cause of the hardware-performance difference.
