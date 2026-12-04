# ECS 36C Project 4

Student 1: Qianyu Guo (927297132)

Student 2: Huanchen Ji (927576963)

## Project Status

The project implements graph traversal and coloring, grid graphs, circuit
traces and nets, circuit layers, and circuit board routing. Nets are routed
with Dijkstra using a custom binary min heap. A conflict graph and
backtracking coloring assign nets to layers. VCC, GND, and NC are excluded
from routed layers. The map uses a ternary search trie.

The project builds in the supplied Linux development container with
`-O0 -std=c++20`. Routing simple.net, countdown.net, and clock.net produces
3, 8, and 13 layers, matching the instructor's counts. Performance results
and the CPU-scaled comparison are recorded in `ANALYSIS.md`.

## Validation

- All 312 unit tests passed across the nine test executables.
- LCOV reports 96.8% line coverage (1595/1647) and 96.8% function coverage
  (243/251) for the files included in the report.
- All three generated boards passed verification with no broken or shorted nets.
- The three applications were checked with Valgrind on the simple example;
  each reported 0 errors. Routenetlist reported 0 definitely, indirectly,
  or possibly lost bytes and 1423 bytes still reachable at exit.
  Verifyboard and renderboard freed all heap allocations.
- The supplied broken and shorted examples were correctly reported as invalid.

## Build and Run

Open the supplied development container and run from the project root:

```sh
make
```

The default target runs the tests, generates coverage in `tests/htmlconv`,
builds the three applications, and checks the simple example with Valgrind.

```sh
./bin/routenetlist -i data/simple.net -o bin/simple.circ
./bin/verifyboard -i bin/simple.circ
./bin/renderboard -i bin/simple.circ -o bin/simple.html
```

## Known Issues

The supplied netlist reader prints `IN src/CircuitUtils.cpp @ 52 0` for an
empty row in simple.net. It still loads 14 circuits, and the resulting board
passes verification. Memory checks used the simple example; performance
measurements used one run per input.

## Code References

The instructor's Project 4 starter archive provides the interfaces, initial
netlist implementation, utilities, applications, tests, example boards,
data, and development-container configuration.

References carried forward with the reused Project 3 components:

- ECS36C Discussion 11/06: adjacency-list header and graph factory.
- ECS36C Discussion 11/13: adjacency-list implementation and Makefile.
- ECS36C Discussions 9/25-10/23: Makefile and PImpl structure.
- Lecture Notes 4 and 5: symbol tables, graphs, BFS/DFS, and Dijkstra.
- Lecture Notes 6: ternary search trie, as cited in TrieMap.h.
- [Dijkstra reference](https://www.geeksforgeeks.org/dsa/dijkstras-shortest-path-algorithm-greedy-algo-7/).
- [Previous priority-queue reference](https://en.cppreference.com/w/cpp/container/priority_queue).
  Project 4 uses our custom min heap instead of std::priority_queue.
- [Makefile tutorial](https://makefiletutorial.com/).

## Generative AI Use

### Claude

Prompt 1
I'm not sure where the error is，it won't run. Could you help me check if there's a logical error or if it's a syntax issue? (Attached)

Response 1
Claude reviewed our code, confirmed that the overall logic is fine, and directly fixed the minor syntax errors in our implementation so it can run properly.

Changes 1
We reviewed all the syntax changes Claude made to make sure we fully understand them, applied the fixes to our files, and re-ran the tests in our Docker container to verify everything compiles and passes.

Prompt 2
Based on the resources and methods we used (listed below), please help summarize and format the Code References section according to the project specification's formatting requirements. (Provided the list of sources/references used and the required format template.)

Response 2
Claude organized the resources we provided and formatted them into a clean Code References section matching the exact specification template.

Changes 2
We double-checked all entries, links, and formatting in the generated Code References section against the project guidelines to ensure accuracy and completeness before adding it to our documentation.

The reused Project 3 work also used Claude for debugging, Git/GitHub guidance,
and explanations of lecture and discussion material. ExtraTest.cpp received
AI-assisted corrections; the original prompt and response for those
corrections still need to be added to this record.

### ChatGPT/Codex

Prompts included:

- "没有tgz打包版，你帮我打包吧"
- "你带我逐步实现"
- "根据这个我怎么改一下我的analysis然后提交"
- "按这个再给我改一遍，然后再给我提交上传"

We used ChatGPT/Codex to organize the project files, prepare build and test
commands, interpret validation logs, draft and revise README.md and
ANALYSIS.md, calculate CPU scaling, configure C++20 editing, and assist with
Git commits and packaging. It also shortened code comments and cleaned
whitespace; the compiler's normalized preprocessor output was checked to
confirm that these edits did not change the code being compiled.

A partial grid implementation was generated during a guided explanation.
We replaced it with our complete grid implementation before the full tests;
that generated draft is not included in the submitted C++ files. The full
chat contains the detailed prompts, responses, and subsequent revisions.
