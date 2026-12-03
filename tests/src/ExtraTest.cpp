#include <gtest/gtest.h>
#include <string>
#include <vector>
#include <limits>
#include "TrieMap.h"
#include "MinHeap.h"
#include "CircuitPoints.h"
#include "AdjacencyListGraph.h"
#include "MyImplGridGraph.h"
#include "CircuitBoard.h"

// Extra tests written by us for code that is specific to our implementation.

// ------------------------------------------------------------
// CTrieMap (ternary search trie)
// ------------------------------------------------------------

TEST(TrieMapTest, EmptyMap){
    CTrieMap<std::string,std::size_t> Map;
    std::size_t Value = 7;
    EXPECT_FALSE(Map.Find("A",Value));
    EXPECT_EQ(Value,7);
}

TEST(TrieMapTest, AddAndFind){
    CTrieMap<std::string,std::size_t> Map;
    EXPECT_TRUE(Map.Add("VCC",0));
    EXPECT_TRUE(Map.Add("GND",1));
    EXPECT_TRUE(Map.Add("G",2));        // prefix of another key
    EXPECT_TRUE(Map.Add("GNDA",3));     // longer key with prefix
    EXPECT_TRUE(Map.Add("A",4));
    EXPECT_TRUE(Map.Add("Z",5));
    std::size_t Value;
    EXPECT_TRUE(Map.Find("VCC",Value));
    EXPECT_EQ(Value,0);
    EXPECT_TRUE(Map.Find("GND",Value));
    EXPECT_EQ(Value,1);
    EXPECT_TRUE(Map.Find("G",Value));
    EXPECT_EQ(Value,2);
    EXPECT_TRUE(Map.Find("GNDA",Value));
    EXPECT_EQ(Value,3);
    EXPECT_TRUE(Map.Find("A",Value));
    EXPECT_EQ(Value,4);
    EXPECT_TRUE(Map.Find("Z",Value));
    EXPECT_EQ(Value,5);
    EXPECT_FALSE(Map.Find("GN",Value));     // only a prefix
    EXPECT_FALSE(Map.Find("GNDAB",Value));  // too long
    EXPECT_FALSE(Map.Find("B",Value));
}

TEST(TrieMapTest, DuplicateAndEmptyKeys){
    CTrieMap<std::string,std::size_t> Map;
    EXPECT_TRUE(Map.Add("NetA",1));
    EXPECT_FALSE(Map.Add("NetA",2));
    EXPECT_FALSE(Map.Add("",3));
    std::size_t Value;
    EXPECT_TRUE(Map.Find("NetA",Value));
    EXPECT_EQ(Value,1);
    EXPECT_FALSE(Map.Find("",Value));
}

TEST(TrieMapTest, CopyAndMove){
    CTrieMap<std::string,std::size_t> Map;
    std::size_t Value;
    EXPECT_TRUE(Map.Add("NetA",1));
    CTrieMap<std::string,std::size_t> Copy(Map);
    EXPECT_TRUE(Copy.Add("NetB",2));
    EXPECT_FALSE(Map.Find("NetB",Value));
    EXPECT_TRUE(Copy.Find("NetA",Value));
    CTrieMap<std::string,std::size_t> Assigned;
    Assigned = Copy;
    EXPECT_TRUE(Assigned.Find("NetB",Value));
    Assigned = Assigned;
    EXPECT_TRUE(Assigned.Find("NetB",Value));
    CTrieMap<std::string,std::size_t> Moved(std::move(Assigned));
    EXPECT_TRUE(Moved.Find("NetB",Value));
}

// ------------------------------------------------------------
// CMinHeap
// ------------------------------------------------------------

TEST(MinHeapTest, PopsInSortedOrder){
    CMinHeap<double,std::size_t> Heap;
    EXPECT_TRUE(Heap.Empty());
    Heap.Pop(); // popping empty heap does nothing
    std::vector<double> Keys{5.0, 1.0, 4.0, 2.0, 3.0, 0.5, 9.0, 2.0};
    for(std::size_t Index = 0; Index < Keys.size(); Index++){
        Heap.Push(Keys[Index],Index);
    }
    double Last = -1.0;
    while(!Heap.Empty()){
        EXPECT_LE(Last,Heap.Top().first);
        Last = Heap.Top().first;
        Heap.Pop();
    }
}

TEST(MinHeapTest, TiesUseValue){
    CMinHeap<double,std::size_t> Heap;
    Heap.Push(1.0,3);
    Heap.Push(1.0,1);
    Heap.Push(1.0,2);
    EXPECT_EQ(Heap.Top().second,1);
    Heap.Pop();
    EXPECT_EQ(Heap.Top().second,2);
}

// ------------------------------------------------------------
// ColorVertices options
// ------------------------------------------------------------

TEST(ColorVerticesTest, KeepCurrentKeepsPrecoloredVertices){
    auto Invalid = std::numeric_limits<CGraph::TVertexTag>::max();
    // Path 0-1-2 with vertex 0 fixed to color 1
    CAdjacencyListGraph Graph({1,Invalid,Invalid},{{0,1,1.0,true},{1,2,1.0,true}});
    EXPECT_TRUE(Graph.ColorVertices(2,true));
    CGraph::TVertexTag Tag0, Tag1, Tag2;
    EXPECT_TRUE(Graph.GetVertexTag(0,Tag0));
    EXPECT_TRUE(Graph.GetVertexTag(1,Tag1));
    EXPECT_TRUE(Graph.GetVertexTag(2,Tag2));
    EXPECT_EQ(Tag0,1);
    EXPECT_EQ(Tag1,0);
    EXPECT_EQ(Tag2,1);
}

TEST(ColorVerticesTest, KeepCurrentConflictFails){
    CAdjacencyListGraph Graph({0,0},{{0,1,1.0,true}});
    EXPECT_FALSE(Graph.ColorVertices(2,true));
    // tags were not changed
    CGraph::TVertexTag Tag;
    EXPECT_TRUE(Graph.GetVertexTag(1,Tag));
    EXPECT_EQ(Tag,0);
}

TEST(ColorVerticesTest, KeepBestFindsMinimum){
    // Even cycle of 6 vertices only needs 2 colors
    std::vector<std::tuple<CGraph::TVertexID,CGraph::TVertexID,double,bool>> Edges;
    for(std::size_t Index = 0; Index < 6; Index++){
        Edges.push_back({Index,(Index + 1) % 6,1.0,true});
    }
    CAdjacencyListGraph Graph(std::vector<CGraph::TVertexTag>(6,0),Edges);
    EXPECT_TRUE(Graph.ColorVertices(6,false,true));
    for(std::size_t Index = 0; Index < 6; Index++){
        CGraph::TVertexTag Tag;
        EXPECT_TRUE(Graph.GetVertexTag(Index,Tag));
        EXPECT_LT(Tag,2);
    }
}

TEST(ColorVerticesTest, OddCycleNeedsThree){
    std::vector<std::tuple<CGraph::TVertexID,CGraph::TVertexID,double,bool>> Edges;
    for(std::size_t Index = 0; Index < 5; Index++){
        Edges.push_back({Index,(Index + 1) % 5,1.0,true});
    }
    CAdjacencyListGraph Graph(std::vector<CGraph::TVertexTag>(5,0),Edges);
    EXPECT_FALSE(Graph.ColorVertices(2));
    EXPECT_TRUE(Graph.ColorVertices(3,false,true));
}

TEST(ColorVerticesTest, RemovedVerticesAndEmptyGraph){
    CAdjacencyListGraph Empty({},{});
    EXPECT_TRUE(Empty.ColorVertices(0));
    CAdjacencyListGraph Graph({0,0,0},{{0,1,1.0,true},{1,2,1.0,true},{2,0,1.0,true}});
    EXPECT_TRUE(Graph.RemoveVertex(2));
    EXPECT_TRUE(Graph.ColorVertices(2));
}

// ------------------------------------------------------------
// Grid graph extra behavior
// ------------------------------------------------------------

TEST(GridGraphExtraTest, WeightedSearchSkipAndStop){
    CMyImplGridGraph Grid(3,1);
    std::vector<CGraph::TVertexID> Visited;
    EXPECT_TRUE(Grid.BreadthFirstSearchWeighted(0,[&](CGraph::TVertexID id, CGraph::TVertexID, std::size_t, double){
        Visited.push_back(id);
        return CGraph::EGraphTraversal::SkipNeighbors;
    }));
    EXPECT_EQ(Visited.size(),1);
    EXPECT_FALSE(Grid.BreadthFirstSearchWeighted(0,[&](CGraph::TVertexID, CGraph::TVertexID, std::size_t, double){
        return CGraph::EGraphTraversal::Stop;
    }));
    EXPECT_FALSE(Grid.BreadthFirstSearchWeighted(100,[&](CGraph::TVertexID, CGraph::TVertexID, std::size_t, double){
        return CGraph::EGraphTraversal::Continue;
    }));
}

TEST(GridGraphExtraTest, DepthFirstSkipAndInvalid){
    CMyImplGridGraph Grid(3,3);
    std::size_t Visits = 0;
    Grid.DepthFirstSearch(4,[&](CGraph::TVertexID, CGraph::TVertexID, std::size_t, double){
        Visits++;
        return CGraph::EGraphTraversal::SkipNeighbors;
    });
    EXPECT_EQ(Visits,1);
    Grid.DepthFirstSearch(100,[&](CGraph::TVertexID, CGraph::TVertexID, std::size_t, double){
        Visits++;
        return CGraph::EGraphTraversal::Continue;
    });
    Grid.BreadthFirstSearchUnweighted(100,[&](CGraph::TVertexID, CGraph::TVertexID, std::size_t, double){
        Visits++;
        return CGraph::EGraphTraversal::Continue;
    });
    EXPECT_EQ(Visits,1);
}

TEST(GridGraphExtraTest, TagsAndInvalidQueries){
    CMyImplGridGraph Grid(2,2);
    EXPECT_TRUE(Grid.SetVertexTag(3,42));
    EXPECT_FALSE(Grid.SetVertexTag(4,42));
    CGraph::TVertexTag Tag;
    EXPECT_TRUE(Grid.GetVertexTag(3,Tag));
    EXPECT_EQ(Tag,42);
    std::vector<CGraph::TVertexID> Neighbors;
    EXPECT_FALSE(Grid.GetVertexNeighbors(4,Neighbors));
    double Weight;
    EXPECT_FALSE(Grid.GetEdgeWeight(0,3 + 10,Weight));
    EXPECT_FALSE(Grid.EdgeExists(0,0));
    EXPECT_EQ(Grid.GetVertexConnectionMask(10),GridVertexConnectionNone);
}

// ------------------------------------------------------------
// Shorted net helper (points map)
// ------------------------------------------------------------

namespace{
    CCircuitNet LineNet(const TCircuitName &name, SCircuitLocation from, SCircuitLocation to){
        CCircuitNet Net;
        Net.Name(name);
        Net.AddPinLocation(from);
        Net.AddPinLocation(to);
        CCircuitTrace Trace;
        Trace.Name(name);
        Trace.AddEdge({from,to});
        Net.AddTrace(Trace);
        return Net;
    }
}

TEST(CircuitPointsTest, NetPointsIncludeMiddles){
    std::vector<SCircuitLocation> Points;
    CircuitNetPoints(LineNet("A",{0,0},{2,0}),Points);
    // pins (0,0),(4,0) doubled plus the 5 doubled points (0,0),(1,0)..(4,0) of the edge
    EXPECT_EQ(Points.size(),7);
}

TEST(CircuitPointsTest, ShortedMatrix){
    std::vector<CCircuitNet> Nets;
    Nets.push_back(LineNet("A",{0,0},{2,2}));     // diagonal
    Nets.push_back(LineNet("B",{2,0},{0,2}));     // crosses A at (1,1)
    Nets.push_back(LineNet("C",{0,5},{4,5}));     // far away
    Nets.push_back(LineNet("D",{4,0},{4,10}));    // crosses C at a grid point
    auto Shorted = CircuitShortedMatrix(Nets);
    EXPECT_TRUE(Shorted[0][1]);
    EXPECT_TRUE(Shorted[1][0]);
    EXPECT_FALSE(Shorted[0][2]);
    EXPECT_TRUE(Shorted[2][3]);
    EXPECT_FALSE(Shorted[1][3]);
    // diagonal steps crossing between grid points share the middle point
    std::vector<CCircuitNet> Steps;
    Steps.push_back(LineNet("A",{0,0},{1,1}));
    Steps.push_back(LineNet("B",{1,0},{0,1}));
    EXPECT_TRUE(CircuitShortedMatrix(Steps)[0][1]);
    // parallel lines next to each other are not shorted
    std::vector<CCircuitNet> Parallel;
    Parallel.push_back(LineNet("A",{0,0},{4,0}));
    Parallel.push_back(LineNet("B",{0,1},{4,1}));
    EXPECT_FALSE(CircuitShortedMatrix(Parallel)[0][1]);
}

// ------------------------------------------------------------
// Layer extra behavior
// ------------------------------------------------------------

TEST(CircuitLayerExtraTest, EmptyNamesRejected){
    CCircuitLayer Layer;
    EXPECT_FALSE(Layer.AddPin("",{1,1}));
    CCircuitNet Net;
    EXPECT_FALSE(Layer.AddCircuitNet(Net));
    EXPECT_EQ(Layer.NetCount(),0);
}

TEST(CircuitLayerExtraTest, PinOnTraceIsShort){
    CCircuitLayer Layer;
    CCircuitNet NetA;
    NetA.Name("NetA");
    NetA.AddPinLocation({0,0});
    NetA.AddPinLocation({10,0});
    CCircuitTrace Trace;
    Trace.Name("NetA");
    Trace.AddEdge({{0,0},{10,0}});
    NetA.AddTrace(Trace);
    EXPECT_TRUE(Layer.AddCircuitNet(NetA));
    EXPECT_TRUE(Layer.AddPin("NetB",{5,0}));
    std::vector<std::pair<TCircuitName,TCircuitName>> Shorted;
    EXPECT_TRUE(Layer.GetShortedNets(Shorted));
    // a single pin net is not broken
    std::vector<TCircuitName> Broken;
    EXPECT_FALSE(Layer.GetBrokenNets(Broken));
    // copy and move assignment
    CCircuitLayer Copy;
    Copy = Layer;
    EXPECT_EQ(Copy.NetCount(),2);
    CCircuitLayer Moved;
    Moved = std::move(Copy);
    EXPECT_EQ(Moved.NetCount(),2);
}

// ------------------------------------------------------------
// Board extra behavior
// ------------------------------------------------------------

namespace{
    // Four nets that all cross in the middle plus one far away net
    CCircuitNetlist CrossingNetlist(){
        CCircuitNetlist Netlist;
        Netlist.AddPin("A",{10,10});
        Netlist.AddPin("A",{30,30});
        Netlist.AddPin("B",{30,10});
        Netlist.AddPin("B",{10,30});
        Netlist.AddPin("C",{20,8});
        Netlist.AddPin("C",{20,32});
        Netlist.AddPin("D",{8,20});
        Netlist.AddPin("D",{32,20});
        Netlist.AddPin("E",{50,10});
        Netlist.AddPin("E",{50,30});
        Netlist.AddPin("F",{40,10});
        Netlist.AddPin("F",{40,20});
        Netlist.AddPin("F",{44,30});
        Netlist.AddPin("GND",{20,20});
        Netlist.AddPin("VCC",{45,15});
        Netlist.AddPin("NC",{46,16});
        return Netlist;
    }

    void ExpectValidBoard(const CCircuitBoard &board){
        for(std::size_t Index = 0; Index < board.LayerCount(); Index++){
            CCircuitLayer Layer;
            EXPECT_TRUE(board.Layer(Index,Layer));
            std::vector<std::pair<TCircuitName,TCircuitName>> Shorted;
            std::vector<TCircuitName> Broken;
            EXPECT_FALSE(Layer.GetShortedNets(Shorted));
            EXPECT_FALSE(Layer.GetBrokenNets(Broken));
        }
    }
}

TEST(CircuitBoardExtraTest, PowerNetsAreNotRouted){
    auto Board = CCircuitBoard::CreateBoardFromNetlist(CrossingNetlist());
    EXPECT_EQ(Board.LayerCount(),6);   // GND, VCC, NC do not get layers
    EXPECT_TRUE(Board.CreateLayerNets());
    EXPECT_EQ(Board.LayerCount(),6);
    ExpectValidBoard(Board);
}

TEST(CircuitBoardExtraTest, MinimizeAndReroute){
    auto Board = CCircuitBoard::CreateBoardFromNetlist(CrossingNetlist());
    EXPECT_TRUE(Board.CreateLayerNets());
    EXPECT_TRUE(Board.MinimizeLayers());
    auto Minimized = Board.LayerCount();
    EXPECT_LT(Minimized,6);
    ExpectValidBoard(Board);
    EXPECT_TRUE(Board.RerouteAndOptimizeLayers());
    EXPECT_LE(Board.LayerCount(),Minimized);
    ExpectValidBoard(Board);
    // every routed net is still somewhere on the board
    std::size_t NetCount = 0;
    for(std::size_t Index = 0; Index < Board.LayerCount(); Index++){
        CCircuitLayer Layer;
        EXPECT_TRUE(Board.Layer(Index,Layer));
        NetCount += Layer.NetCount();
    }
    EXPECT_EQ(NetCount,6);
}

TEST(CircuitBoardExtraTest, EmptyBoardOperations){
    CCircuitBoard Board;
    EXPECT_FALSE(Board.RerouteAndOptimizeLayers());
    EXPECT_EQ(Board.Dimensions(),(SCircuitLocation{0,0}));
    // board with only power nets has nothing to route
    CCircuitNetlist Netlist;
    Netlist.AddPin("GND",{1,1});
    Board = CCircuitBoard::CreateBoardFromNetlist(Netlist);
    EXPECT_FALSE(Board.CreateLayerNets());
    // layers with no nets can not be minimized
    Board = CCircuitBoard::CreateBoardFromNetlistAndLayers(Netlist,{CCircuitLayer()});
    EXPECT_FALSE(Board.MinimizeLayers());
}

TEST(CircuitBoardExtraTest, MoveAndSelfAssign){
    auto Board = CCircuitBoard::CreateBoardFromNetlist(CrossingNetlist());
    CCircuitBoard Moved(std::move(Board));
    EXPECT_EQ(Moved.LayerCount(),6);
    Moved = Moved;
    EXPECT_EQ(Moved.LayerCount(),6);
}

TEST(CircuitBoardExtraTest, UnroutableNetFails){
    // Pin of A is boxed in by pins of other circuits with perimeter 0
    CCircuitNetlist Netlist;
    Netlist.AddPin("A",{1,1});
    Netlist.AddPin("A",{5,5});
    for(TCircuitCoordinate X = 0; X <= 2; X++){
        for(TCircuitCoordinate Y = 0; Y <= 2; Y++){
            if(X != 1 || Y != 1){
                Netlist.AddPin("GND",{X,Y});
            }
        }
    }
    auto Board = CCircuitBoard::CreateBoardFromNetlist(Netlist);
    Board.Perimeter(0);
    EXPECT_FALSE(Board.CreateLayerNets());
    std::vector<TCircuitName> Broken;
    CCircuitLayer Layer;
    EXPECT_TRUE(Board.Layer(0,Layer));
    EXPECT_TRUE(Layer.GetBrokenNets(Broken));
}

TEST(CircuitBoardExtraTest, SinglePinNetNeedsNoTrace){
    CCircuitNetlist Netlist;
    Netlist.AddPin("A",{5,5});
    Netlist.AddPin("B",{1,1});
    Netlist.AddPin("B",{9,9});
    auto Board = CCircuitBoard::CreateBoardFromNetlist(Netlist);
    EXPECT_TRUE(Board.CreateLayerNets());
    CCircuitLayer Layer;
    EXPECT_TRUE(Board.Layer(0,Layer));
    CCircuitNet Net;
    EXPECT_TRUE(Layer.CircuitNet("A",Net));
    EXPECT_EQ(Net.TraceCount(),0);
    EXPECT_TRUE(Board.MinimizeLayers());
    // B goes around the pin of A
    ExpectValidBoard(Board);
}

TEST(CircuitBoardExtraTest, RerouteKeepsUnknownNet){
    // A layer with a net that is not in the netlist can not be moved,
    // but the other layer can be moved onto it
    CCircuitNetlist Netlist;
    Netlist.AddPin("A",{0,0});
    Netlist.AddPin("A",{4,0});
    Netlist.AddPin("B",{0,6});
    Netlist.AddPin("B",{4,6});
    CCircuitLayer First, Second;
    EXPECT_TRUE(First.AddPin("Unknown",{2,3}));
    EXPECT_TRUE(Second.AddPin("A",{0,0}));
    EXPECT_TRUE(Second.AddPin("A",{4,0}));
    EXPECT_TRUE(Second.AddPin("B",{0,6}));
    EXPECT_TRUE(Second.AddPin("B",{4,6}));
    auto Board = CCircuitBoard::CreateBoardFromNetlistAndLayers(Netlist,{First,Second});
    EXPECT_TRUE(Board.RerouteAndOptimizeLayers());
    EXPECT_EQ(Board.LayerCount(),1);
    CCircuitLayer Layer;
    EXPECT_TRUE(Board.Layer(0,Layer));
    EXPECT_EQ(Layer.NetCount(),3);
    ExpectValidBoard(Board);
}
