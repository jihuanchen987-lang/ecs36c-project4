CXX 				= g++
LCOV				= lcov
GENHTML				= genhtml
VALGRIND			= valgrind --leak-check=full --errors-for-leak-kinds=definite,indirect --error-exitcode=1

BIN_DIR				= ./bin
INC_DIR				= ./include
OBJ_DIR				= ./obj
SRC_DIR				= ./src
TESTS_DIR			= ./tests
TESTS_BIN_DIR		= $(TESTS_DIR)/bin
TESTS_OBJ_DIR		= $(TESTS_DIR)/obj
TESTS_HTMLCOV_DIR	= $(TESTS_DIR)/htmlconv
TESTS_SRC_DIR		= $(TESTS_DIR)/src

COVERAGE_INFO_FILE  = $(TESTS_HTMLCOV_DIR)/lcov.info

INCLUDES			= -I $(INC_DIR)
CFLAGS				= $(INCLUDES)
CPPFLAGS			= $(CFLAGS) -O0 -std=c++20
LDFLAGS				=

TEST_CFLAGS			= -I $(TESTS_SRC_DIR)
TEST_CPPFLAGS		= $(TEST_CFLAGS) $(CPPFLAGS) -fno-inline -ftest-coverage -g --coverage
TEST_LDFLAGS		= -lgmock -lgtest -lgtest_main -lpthread


# ---------------------------------------------------------------------------
# Test executables
# ---------------------------------------------------------------------------
TEST_GRAPH_OBJ_FILES			= $(TESTS_OBJ_DIR)/AdjacencyListGraph.o 		\
						  	  	  $(TESTS_OBJ_DIR)/GraphTest.o
TEST_GRAPH_TARGET				= $(TESTS_BIN_DIR)/testgraph

TEST_MUTABLE_GRAPH_OBJ_FILES	= $(TESTS_OBJ_DIR)/AdjacencyListGraph.o 		\
						  	  	  $(TESTS_OBJ_DIR)/MutableGraphTest.o
TEST_MUTABLE_GRAPH_TARGET		= $(TESTS_BIN_DIR)/testmutablegraph

TEST_GRID_GRAPH_OBJ_FILES		= $(TESTS_OBJ_DIR)/MyImplGridGraph.o 			\
						  	  	  $(TESTS_OBJ_DIR)/GridGraphTest.o
TEST_GRID_GRAPH_TARGET			= $(TESTS_BIN_DIR)/testgridgraph

TEST_TRACE_OBJ_FILES			= $(TESTS_OBJ_DIR)/CircuitTrace.o 				\
								  $(TESTS_OBJ_DIR)/CircuitTraceTest.o
TEST_TRACE_TARGET				= $(TESTS_BIN_DIR)/testtrace

TEST_NET_OBJ_FILES				= $(TESTS_OBJ_DIR)/CircuitTrace.o 				\
								  $(TESTS_OBJ_DIR)/CircuitNet.o 				\
								  $(TESTS_OBJ_DIR)/CircuitNetTest.o
TEST_NET_TARGET					= $(TESTS_BIN_DIR)/testnet

TEST_NETLIST_OBJ_FILES			= $(TESTS_OBJ_DIR)/CircuitNetlist.o 			\
								  $(TESTS_OBJ_DIR)/CircuitNetlistTest.o
TEST_NETLIST_TARGET				= $(TESTS_BIN_DIR)/testnetlist

TEST_LAYER_OBJ_FILES			= $(TESTS_OBJ_DIR)/CircuitTrace.o 				\
								  $(TESTS_OBJ_DIR)/CircuitNet.o 				\
								  $(TESTS_OBJ_DIR)/CircuitLayer.o 				\
								  $(TESTS_OBJ_DIR)/CircuitLayerTest.o
TEST_LAYER_TARGET				= $(TESTS_BIN_DIR)/testlayer

TEST_BOARD_OBJ_FILES			= $(TESTS_OBJ_DIR)/CircuitTrace.o 				\
								  $(TESTS_OBJ_DIR)/CircuitNet.o 				\
								  $(TESTS_OBJ_DIR)/CircuitLayer.o 				\
								  $(TESTS_OBJ_DIR)/CircuitNetlist.o 			\
								  $(TESTS_OBJ_DIR)/AdjacencyListGraph.o 		\
								  $(TESTS_OBJ_DIR)/MyImplGridGraph.o 			\
								  $(TESTS_OBJ_DIR)/CircuitBoard.o 				\
								  $(TESTS_OBJ_DIR)/CircuitBoardTest.o
TEST_BOARD_TARGET				= $(TESTS_BIN_DIR)/testboard

# Our own extra tests for the helper structures (trie map, min heap, coloring, reroute)
TEST_EXTRA_OBJ_FILES			= $(TESTS_OBJ_DIR)/CircuitTrace.o 				\
								  $(TESTS_OBJ_DIR)/CircuitNet.o 				\
								  $(TESTS_OBJ_DIR)/CircuitLayer.o 				\
								  $(TESTS_OBJ_DIR)/CircuitNetlist.o 			\
								  $(TESTS_OBJ_DIR)/AdjacencyListGraph.o 		\
								  $(TESTS_OBJ_DIR)/MyImplGridGraph.o 			\
								  $(TESTS_OBJ_DIR)/CircuitBoard.o 				\
								  $(TESTS_OBJ_DIR)/ExtraTest.o
TEST_EXTRA_TARGET				= $(TESTS_BIN_DIR)/testextra

# ---------------------------------------------------------------------------
# Applications
# ---------------------------------------------------------------------------
APP_COMMON_OBJ_FILES			= $(OBJ_DIR)/CircuitTrace.o 					\
								  $(OBJ_DIR)/CircuitNet.o 						\
								  $(OBJ_DIR)/CircuitLayer.o 					\
								  $(OBJ_DIR)/CircuitNetlist.o 					\
								  $(OBJ_DIR)/AdjacencyListGraph.o 				\
								  $(OBJ_DIR)/MyImplGridGraph.o 					\
								  $(OBJ_DIR)/CircuitBoard.o 					\
								  $(OBJ_DIR)/CircuitUtils.o

VERIFY_BOARD_TARGET				= $(BIN_DIR)/verifyboard
ROUTE_NETLIST_TARGET			= $(BIN_DIR)/routenetlist
RENDER_BOARD_TARGET				= $(BIN_DIR)/renderboard


all: make_directories 			\
	run_testgraph				\
	run_testmutablegraph		\
	run_testgridgraph			\
	run_testtrace 				\
	run_testnet 				\
	run_testnetlist 			\
	run_testlayer 				\
	run_testboard 				\
	run_testextra 				\
	generate_coverage 			\
	$(VERIFY_BOARD_TARGET)		\
	$(ROUTE_NETLIST_TARGET)		\
	$(RENDER_BOARD_TARGET)		\
	run_apps

# Runs the three applications on simple.net with valgrind to check for memory leaks
run_apps: $(VERIFY_BOARD_TARGET) $(ROUTE_NETLIST_TARGET) $(RENDER_BOARD_TARGET)
	$(VALGRIND) $(ROUTE_NETLIST_TARGET) -i ./data/simple.net -o $(BIN_DIR)/simple.circ
	$(VALGRIND) $(VERIFY_BOARD_TARGET) -i $(BIN_DIR)/simple.circ
	$(VALGRIND) $(RENDER_BOARD_TARGET) -i $(BIN_DIR)/simple.circ -o $(BIN_DIR)/simple.html


run_testgraph: $(TEST_GRAPH_TARGET)
	$(TEST_GRAPH_TARGET)

run_testmutablegraph: $(TEST_MUTABLE_GRAPH_TARGET)
	$(TEST_MUTABLE_GRAPH_TARGET)

run_testgridgraph: $(TEST_GRID_GRAPH_TARGET)
	$(TEST_GRID_GRAPH_TARGET)

run_testtrace: $(TEST_TRACE_TARGET)
	$(TEST_TRACE_TARGET)

run_testnet: $(TEST_NET_TARGET)
	$(TEST_NET_TARGET)

run_testnetlist: $(TEST_NETLIST_TARGET)
	$(TEST_NETLIST_TARGET)

run_testlayer: $(TEST_LAYER_TARGET)
	$(TEST_LAYER_TARGET)

run_testboard: $(TEST_BOARD_TARGET)
	$(TEST_BOARD_TARGET)

run_testextra: $(TEST_EXTRA_TARGET)
	$(TEST_EXTRA_TARGET)

generate_coverage:
	$(LCOV) --capture --directory "`pwd`" --output-file $(COVERAGE_INFO_FILE) --ignore-errors inconsistent,source 2> lcov.err && \
	grep -v "mismatched end line" lcov.err >&2 ; rm -f lcov.err
	$(LCOV) --remove $(COVERAGE_INFO_FILE) '/usr/*' '*/tests/src/*'  --output-file $(COVERAGE_INFO_FILE)
	$(GENHTML) $(COVERAGE_INFO_FILE) --output-directory $(TESTS_HTMLCOV_DIR)


$(TEST_GRAPH_TARGET): $(TEST_GRAPH_OBJ_FILES)
	$(CXX) $(TEST_CPPFLAGS) $^ $(TEST_LDFLAGS) -o $@

$(TEST_MUTABLE_GRAPH_TARGET): $(TEST_MUTABLE_GRAPH_OBJ_FILES)
	$(CXX) $(TEST_CPPFLAGS) $^ $(TEST_LDFLAGS) -o $@

$(TEST_GRID_GRAPH_TARGET): $(TEST_GRID_GRAPH_OBJ_FILES)
	$(CXX) $(TEST_CPPFLAGS) $^ $(TEST_LDFLAGS) -o $@

$(TEST_TRACE_TARGET): $(TEST_TRACE_OBJ_FILES)
	$(CXX) $(TEST_CPPFLAGS) $^ $(TEST_LDFLAGS) -o $@

$(TEST_NET_TARGET): $(TEST_NET_OBJ_FILES)
	$(CXX) $(TEST_CPPFLAGS) $^ $(TEST_LDFLAGS) -o $@

$(TEST_NETLIST_TARGET): $(TEST_NETLIST_OBJ_FILES)
	$(CXX) $(TEST_CPPFLAGS) $^ $(TEST_LDFLAGS) -o $@

$(TEST_LAYER_TARGET): $(TEST_LAYER_OBJ_FILES)
	$(CXX) $(TEST_CPPFLAGS) $^ $(TEST_LDFLAGS) -o $@

$(TEST_BOARD_TARGET): $(TEST_BOARD_OBJ_FILES)
	$(CXX) $(TEST_CPPFLAGS) $^ $(TEST_LDFLAGS) -o $@

$(TEST_EXTRA_TARGET): $(TEST_EXTRA_OBJ_FILES)
	$(CXX) $(TEST_CPPFLAGS) $^ $(TEST_LDFLAGS) -o $@

$(VERIFY_BOARD_TARGET): $(APP_COMMON_OBJ_FILES) $(OBJ_DIR)/verifyboard.o
	$(CXX) $(CPPFLAGS) $^ $(LDFLAGS) -o $@

$(ROUTE_NETLIST_TARGET): $(APP_COMMON_OBJ_FILES) $(OBJ_DIR)/routenetlist.o
	$(CXX) $(CPPFLAGS) $^ $(LDFLAGS) -o $@

$(RENDER_BOARD_TARGET): $(APP_COMMON_OBJ_FILES) $(OBJ_DIR)/renderboard.o
	$(CXX) $(CPPFLAGS) $^ $(LDFLAGS) -o $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	$(CXX) $(CPPFLAGS) -c $< -o $@

$(TESTS_OBJ_DIR)/%.o: $(TESTS_SRC_DIR)/%.cpp
	$(CXX) $(TEST_CPPFLAGS) -c $< -o $@

$(TESTS_OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	$(CXX) $(TEST_CPPFLAGS) -c $< -o $@

make_directories:
	mkdir -p $(BIN_DIR)
	mkdir -p $(OBJ_DIR)
	mkdir -p $(TESTS_BIN_DIR)
	mkdir -p $(TESTS_OBJ_DIR)
	mkdir -p $(TESTS_HTMLCOV_DIR)

clean:
	rm -rf $(BIN_DIR)
	rm -rf $(OBJ_DIR)
	rm -rf $(TESTS_BIN_DIR)
	rm -rf $(TESTS_OBJ_DIR)
	rm -rf $(TESTS_HTMLCOV_DIR)
	rm -rf $(TESTS_DIR)/htmlcov
