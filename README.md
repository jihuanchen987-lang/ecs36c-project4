# ECS 36C Project 4

Student 1: Qianyu Guo (927297132)

Student 2: Huanchen Ji (927576963)

## Project Status

The implementation and baseline validation are complete; teammate disclosure details remain pending. The Project 4 starter files have been combined with 19 files
shared by our teammate. The implementation includes an adjacency-list graph
with coloring, circuit traces and nets, a ternary-search-trie map, a custom
binary min heap, circuit layers, and circuit board routing/layer minimization.
The teammate has supplied the complete `src/MyImplGridGraph.cpp`, replacing
the earlier partial teaching draft. The complete project now compiles and
links in the independent Windows validation build and in the user-run
Linux development-container build.

The board implementation uses Dijkstra searches to route nets and a conflict
graph to assign nonconflicting nets to layers. VCC, GND, and NC are excluded
from routed layers. These statements describe the source code; the three baseline inputs have also been routed and checked as described below.

## Validation

Independent Windows C++20 validation passed all **312 tests** across 15
GoogleTest suites, including the grid, board, and extra tests. The compiler
was LLVM-MinGW Clang 23.1.7 using `-O0 -std=c++20`, with
GoogleTest/GoogleMock 1.15.2. All three applications compiled and linked.

The three supplied valid example boards were reported valid. The supplied
broken and shorted examples were reported as having errors. Fresh routes for
simple, countdown, and clock were verified without broken or shorted nets,
with respectively 3, 8, and 13 layers. HTML output was generated for each.
Linux routing measurements and the CPU-scaled instructor comparison are
recorded in `ANALYSIS.md`; raw timing and sysbench logs are retained.

The Linux/container `make` run passed all **312 tests** across nine test
executables. Its LCOV report records 96.8% line coverage (1595/1647) and
96.8% function coverage (243/251), for the files included in that report.
All three fresh Linux boards passed verification with no broken or shorted
nets. Logs are retained in `make_validation.txt` and `verify_results.txt`.

The Makefile runs routenetlist, verifyboard, and renderboard on the simple
example under Valgrind. Each reported 0 errors. Routenetlist reported zero
definitely, indirectly, or possibly lost bytes, with 1423 bytes still
reachable at exit. Verifyboard and renderboard freed all heap allocations.
This describes the tested commands, not every possible input or execution
path. Valgrind timings were excluded from the baseline performance table.

CPU calibration and all three Linux baseline timings are recorded in
`ANALYSIS.md`, with a single measured run per input. Counts and layers match
the instructor; all three timed phases are below the CPU-scaled reference
times in these runs. CPU normalization is approximate.

## Build and Run

Use the provided Linux development container, which supplies g++, GoogleTest/GoogleMock, lcov,
Valgrind, and sysbench. From the project root:

```sh
make
```

The default target runs unit tests, generates coverage in `tests/htmlconv`,
builds the three applications, and runs the simple example under Valgrind.
The current Makefile should be run serially; parallel-build behavior has
not been checked.

```sh
./bin/routenetlist -i data/simple.net -o bin/simple.circ
./bin/verifyboard -i bin/simple.circ
./bin/renderboard -i bin/simple.circ -o bin/simple.html
```

## Known Issues and Remaining Work

- The teammate's exact Project 4 AI prompts/responses and complete source
  references are still pending and must be supplied before submission.
- No pre-existing Project 4 Git history was provided. This project has a
  newly initialized local repository; it does not recreate earlier work.
- Full correctness is not established by the supplied tests alone. Memory
  checks cover the three applications on simple.net, and performance
  observations use one run per input.
- The instructor-supplied netlist reader prints `IN src/CircuitUtils.cpp @
  52 0` for an empty row in simple.net. The measured net count remains 14;
  routing and board verification succeed.

## Code References

The instructor's Project 4 starter archive supplies interfaces, the original
netlist implementation, utilities, command-line applications, tests, example
boards, data, and container configuration. Changes shared by our teammate
are listed in `DISCORD_MANIFEST.json` (hashes describe the downloaded files).

The following references are carried forward from our submitted Project 3
README because that work is reused here. They have not been independently
revisited during this packaging/validation session:

- ECS36C Discussion 11/06: adjacency-list header and graph factory.
- ECS36C Discussion 11/13: adjacency-list implementation and Makefile.
- ECS36C Discussions 9/25–10/23: Makefile and PImpl structure.
- Lecture Notes 4 and 5: symbol tables, graphs, BFS/DFS, and Dijkstra.
- Dijkstra reference: https://www.geeksforgeeks.org/dsa/dijkstras-shortest-path-algorithm-greedy-algo-7/
- Previous priority-queue reference: https://en.cppreference.com/w/cpp/container/priority_queue
  (the Project 4 graph instead uses the teammate's custom min heap).
- Makefile reference: https://makefiletutorial.com/

The teammate's comments additionally mention Lecture Notes 6 for the ternary
search trie. The teammate must confirm the complete list of materials and
external code used for their Project 4 additions.

## Generative AI Use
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

This is the known record as of packaging. The teammate's additional Project 4
records are explicitly pending; this section is not a claim that every team
member's AI use has been fully documented. The course's separate Generative
AI Restrictions were not supplied in this session, so this disclosure still
needs to be checked against that document.

### Reused Project 3 work

The submitted Project 3 README states that Claude assisted with debugging,
Git/GitHub instructions, and study of lectures/discussion code. Its recorded
prompts include "check our code to see why it isn’t working properly", a
request for upload commands and commit messages, and a request to explain
lecture/discussion concepts and how they apply to the project. Preserve that
original record for the reused graph, trace, and net code.

### Teammate's Project 4 additions — pending details

The teammate's Discord message identifies AI correction of ExtraTest.cpp.
Their exact prompts, responses, changes, other AI use, and complete references
have not yet been provided. The teammate must add those actual records;
the assistant did not reconstruct or invent them.

### ChatGPT/Codex assistance in this session

Representative actual user prompts:

- “没有tgz打包版，你帮我打包吧”
- “在这个界面里，你能整理出来吗”
- “你带我逐步实现”
- “我组员发过来了”

The assistant inspected the supplied specification, starter files, and group
Project 3 archive; downloaded and organized the teammate's source attachments;
identified the initially missing grid implementation; and created the
downloaded-file hash manifest. No teammate C++ source was edited.

At the user's request for guided implementation, the assistant generated a
partial grid source with storage, coordinate mapping, and tag methods and
explained the row-major formulas. It passed object compilation only. Once
the teammate supplied the full source, the partial generated source was
backed up outside the project and replaced. None of that generated C++ draft
is included in the submitted source.

The assistant prepared separate Windows test/build scripts outside this
project, ran tests and application checks, drafted/updated README.md and
ANALYSIS.md, calculated CPU scaling, and interpreted the actual logs. The
student ran Linux/container make, sysbench, routing, and verification commands;
the assistant checked the saved outputs. The performance table uses actual
Linux runs, not estimates or Valgrind timings. The assistant also helped
initialize the local Git repository and prepare the source archive.

The documentation summarizes the assistant's responses and how they were
used. Retain the full conversation for exact prompts/responses and add any
further AI assistance. No complete historical transcript is fabricated here.
