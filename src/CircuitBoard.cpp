#include "CircuitBoard.h"
#include "CircuitPoints.h"
#include "AdjacencyListGraph.h"
#include "MyImplGridGraph.h"
#include <vector>
#include <memory>
#include <algorithm>
#include <limits>

struct CCircuitBoard::SImplementation{
    constexpr static std::size_t DefaultPerimeter = 10;
    constexpr static std::size_t NoOwner = std::numeric_limits<std::size_t>::max();

    CCircuitNetlist DNetlist;
    std::vector<CCircuitLayer> DLayers;
    std::size_t DPerimeter = DefaultPerimeter;

    struct SRoutingArea{
        TCircuitCoordinate DOriginX = 0;
        TCircuitCoordinate DOriginY = 0;
        TGridCoordinate DWidth = 0;
        TGridCoordinate DHeight = 0;
    };

    static bool IsRoutedCircuit(const TCircuitName &name){
        return name != CircuitNameVCC && name != CircuitNameGound && name != CircuitNameNoConnection;
    }

    bool PinExtents(SCircuitLocation &minimum, SCircuitLocation &maximum) const{
        bool Found = false;
        for(std::size_t Circuit = 0; Circuit < DNetlist.CircuitCount(); Circuit++){
            for(std::size_t Pin = 0; Pin < DNetlist.PinCount(Circuit); Pin++){
                SCircuitLocation Location;
                if(!DNetlist.PinLocation(Circuit,Pin,Location)){
                    continue;
                }
                if(!Found){
                    minimum = maximum = Location;
                    Found = true;
                }
                minimum.DX = std::min(minimum.DX,Location.DX);
                minimum.DY = std::min(minimum.DY,Location.DY);
                maximum.DX = std::max(maximum.DX,Location.DX);
                maximum.DY = std::max(maximum.DY,Location.DY);
            }
        }
        return Found;
    }

    SCircuitLocation Dimensions() const{
        SCircuitLocation Minimum{0,0}, Maximum{0,0};
        if(!PinExtents(Minimum,Maximum)){
            return {0,0};
        }
        return {Maximum.DX + DPerimeter, Maximum.DY + DPerimeter};
    }

    SRoutingArea RoutingArea() const{
        SRoutingArea Area;
        SCircuitLocation Minimum{0,0}, Maximum{0,0};
        if(!PinExtents(Minimum,Maximum)){
            return Area;
        }
        Area.DOriginX = Minimum.DX >= DPerimeter ? Minimum.DX - DPerimeter : 0;
        Area.DOriginY = Minimum.DY >= DPerimeter ? Minimum.DY - DPerimeter : 0;
        Area.DWidth = Maximum.DX + DPerimeter - Area.DOriginX + 1;
        Area.DHeight = Maximum.DY + DPerimeter - Area.DOriginY + 1;
        return Area;
    }

    static CGraph::TVertexID LocationToVertex(const CMyImplGridGraph &grid, const SRoutingArea &area, const SCircuitLocation &location){
        if(location.DX < area.DOriginX || location.DY < area.DOriginY){
            return CGraph::VertexIDInvalid;
        }
        return grid.GetVertex(location.DX - area.DOriginX, location.DY - area.DOriginY);
    }

    static SCircuitLocation VertexToLocation(const CMyImplGridGraph &grid, const SRoutingArea &area, CGraph::TVertexID vertex){
        SGridLocation GridLocation{0,0};
        grid.GetVertexLocation(vertex,GridLocation);
        return {GridLocation.DX + area.DOriginX, GridLocation.DY + area.DOriginY};
    }

    // All pins, including VCC, GND, and NC, block other circuits.
    std::vector<std::size_t> PinOwners(const CMyImplGridGraph &grid, const SRoutingArea &area) const{
        std::vector<std::size_t> Owners(grid.VertexCount(),NoOwner);
        for(std::size_t Circuit = 0; Circuit < DNetlist.CircuitCount(); Circuit++){
            for(std::size_t Pin = 0; Pin < DNetlist.PinCount(Circuit); Pin++){
                SCircuitLocation Location;
                if(DNetlist.PinLocation(Circuit,Pin,Location)){
                    auto Vertex = LocationToVertex(grid,area,Location);
                    if(Vertex != CGraph::VertexIDInvalid){
                        Owners[Vertex] = Circuit;
                    }
                }
            }
        }
        return Owners;
    }

    static std::size_t DoubledIndex(const SRoutingArea &area, TCircuitCoordinate x2, TCircuitCoordinate y2){
        return (y2 - area.DOriginY * 2) * (area.DWidth * 2) + (x2 - area.DOriginX * 2);
    }

    // One Dijkstra search connects the source pin to the remaining pins.
    static bool RouteNet(const CMyImplGridGraph &grid, const SRoutingArea &area, const std::vector<std::size_t> &pinowners,
                         const std::vector<bool> &blocked, std::size_t circuit, const TCircuitName &name, const std::vector<SCircuitLocation> &pins, CCircuitNet &net){
        net = CCircuitNet();
        net.Name(name);
        for(const auto &Pin : pins){
            net.AddPinLocation(Pin);
        }
        if(pins.size() < 2){
            return true;
        }
        auto VertexCount = grid.VertexCount();
        std::vector<bool> IsPin(VertexCount,false);
        std::vector<CGraph::TVertexID> PinVertices;
        for(const auto &Pin : pins){
            auto Vertex = LocationToVertex(grid,area,Pin);
            if(Vertex == CGraph::VertexIDInvalid){
                return false;
            }
            IsPin[Vertex] = true;
            PinVertices.push_back(Vertex);
        }
        auto Source = PinVertices.front();
        std::vector<CGraph::TVertexID> Parent(VertexCount,CGraph::VertexIDInvalid);
        std::vector<bool> Found(VertexCount,false);
        std::size_t TargetCount = PinVertices.size() - 1;
        std::size_t FoundCount = 0;
        grid.BreadthFirstSearchWeighted(Source,[&](CGraph::TVertexID id, CGraph::TVertexID parent, std::size_t, double){
            Parent[id] = parent;
            if(pinowners[id] != NoOwner && pinowners[id] != circuit){
                return CGraph::EGraphTraversal::SkipNeighbors;
            }
            if(!blocked.empty()){
                auto Location = VertexToLocation(grid,area,id);
                if(blocked[DoubledIndex(area,Location.DX * 2,Location.DY * 2)]){
                    return CGraph::EGraphTraversal::SkipNeighbors;
                }
                if(parent != CGraph::VertexIDInvalid){
                    auto From = VertexToLocation(grid,area,parent);
                    if(blocked[DoubledIndex(area,From.DX + Location.DX,From.DY + Location.DY)]){
                        return CGraph::EGraphTraversal::SkipNeighbors;
                    }
                }
            }
            if(IsPin[id] && id != Source && !Found[id]){
                Found[id] = true;
                FoundCount++;
                if(FoundCount == TargetCount){
                    return CGraph::EGraphTraversal::Stop;
                }
            }
            return CGraph::EGraphTraversal::Continue;
        });
        if(FoundCount < TargetCount){
            return false;
        }

        // Collect the shared path tree before splitting it at pins and branches.
        std::vector<bool> InTree(VertexCount,false);
        std::vector<std::size_t> Degree(VertexCount,0);
        std::vector<CGraph::TVertexID> TreeVertices;
        InTree[Source] = true;
        TreeVertices.push_back(Source);
        for(auto Vertex : PinVertices){
            auto Current = Vertex;
            while(!InTree[Current]){
                InTree[Current] = true;
                TreeVertices.push_back(Current);
                Degree[Current]++;
                Degree[Parent[Current]]++;
                Current = Parent[Current];
            }
        }
        auto IsTerminal = [&](CGraph::TVertexID vertex){
            return IsPin[vertex] || Degree[vertex] != 2;
        };

        for(auto Vertex : TreeVertices){
            if(Vertex == Source || !IsTerminal(Vertex)){
                continue;
            }
            CCircuitTrace Trace;
            Trace.Name(name);
            auto Current = Vertex;
            do{
                auto Next = Parent[Current];
                Trace.AddEdge({VertexToLocation(grid,area,Current),VertexToLocation(grid,area,Next)});
                Current = Next;
            }while(!IsTerminal(Current));
            net.AddTrace(Trace.Simplify());
        }
        return true;
    }

    std::vector<SCircuitLocation> CircuitPins(std::size_t circuit) const{
        std::vector<SCircuitLocation> Pins;
        for(std::size_t Pin = 0; Pin < DNetlist.PinCount(circuit); Pin++){
            SCircuitLocation Location;
            if(DNetlist.PinLocation(circuit,Pin,Location)){
                Pins.push_back(Location);
            }
        }
        return Pins;
    }

    void CreateInitialLayers(){
        DLayers.clear();
        for(std::size_t Circuit = 0; Circuit < DNetlist.CircuitCount(); Circuit++){
            TCircuitName Name;
            if(!DNetlist.CircuitName(Circuit,Name) || !IsRoutedCircuit(Name)){
                continue;
            }
            CCircuitLayer Layer;
            for(const auto &Pin : CircuitPins(Circuit)){
                Layer.AddPin(Name,Pin);
            }
            DLayers.push_back(Layer);
        }
    }

    bool CreateLayerNets(){
        DLayers.clear();
        auto Area = RoutingArea();
        CMyImplGridGraph Grid(Area.DWidth,Area.DHeight);
        auto Owners = PinOwners(Grid,Area);
        bool AllRouted = true;
        for(std::size_t Circuit = 0; Circuit < DNetlist.CircuitCount(); Circuit++){
            TCircuitName Name;
            if(!DNetlist.CircuitName(Circuit,Name) || !IsRoutedCircuit(Name)){
                continue;
            }
            CCircuitNet Net;
            if(!RouteNet(Grid,Area,Owners,{},Circuit,Name,CircuitPins(Circuit),Net)){
                AllRouted = false;
            }
            CCircuitLayer Layer;
            Layer.AddCircuitNet(Net);
            DLayers.push_back(Layer);
        }
        if(DLayers.empty()){
            return false;
        }
        return AllRouted;
    }

    std::vector<CCircuitNet> AllNets() const{
        std::vector<CCircuitNet> Nets;
        for(const auto &Layer : DLayers){
            for(std::size_t Index = 0; Index < Layer.NetCount(); Index++){
                CCircuitNet Net;
                if(Layer.CircuitNet(Index,Net)){
                    Nets.push_back(Net);
                }
            }
        }
        return Nets;
    }

    // A greedy clique supplies fixed distinct colors, not necessarily a maximum clique.
    static std::vector<CGraph::TVertexID> FindLargeClique(const CAdjacencyListGraph &graph){
        std::size_t Count = graph.VertexCount();
        std::vector<std::vector<CGraph::TVertexID>> Neighbors(Count);
        for(CGraph::TVertexID Vertex = 0; Vertex < Count; Vertex++){
            graph.GetVertexNeighbors(Vertex,Neighbors[Vertex]);
        }
        auto ByDegree = [&](CGraph::TVertexID a, CGraph::TVertexID b){
            if(Neighbors[a].size() != Neighbors[b].size()){
                return Neighbors[a].size() > Neighbors[b].size();
            }
            return a < b;
        };
        std::vector<CGraph::TVertexID> Best;
        for(CGraph::TVertexID Start = 0; Start < Count; Start++){
            if(Neighbors[Start].size() + 1 <= Best.size()){
                continue;
            }
            std::vector<CGraph::TVertexID> Clique{Start};
            auto Candidates = Neighbors[Start];
            std::sort(Candidates.begin(),Candidates.end(),ByDegree);
            for(auto Candidate : Candidates){
                bool ConnectedToAll = true;
                for(auto Member : Clique){
                    if(!graph.EdgeExists(Candidate,Member)){
                        ConnectedToAll = false;
                        break;
                    }
                }
                if(ConnectedToAll){
                    Clique.push_back(Candidate);
                }
            }
            if(Clique.size() > Best.size()){
                Best = Clique;
            }
        }
        return Best;
    }

    // Color the conflict graph so intersecting nets stay on separate layers.
    bool MinimizeLayers(){
        if(DLayers.empty()){
            return false;
        }
        auto Nets = AllNets();
        if(Nets.empty()){
            return false;
        }
        auto Shorted = CircuitShortedMatrix(Nets);
        std::vector<CGraph::TVertexTag> Tags(Nets.size(),std::numeric_limits<CGraph::TVertexTag>::max());
        CAdjacencyListGraph Conflicts(Tags,{});
        for(std::size_t First = 0; First < Nets.size(); First++){
            for(std::size_t Second = First + 1; Second < Nets.size(); Second++){
                if(Shorted[First][Second]){
                    Conflicts.AddEdge(First,Second,1.0,true);
                }
            }
        }
        auto Clique = FindLargeClique(Conflicts);
        for(std::size_t Index = 0; Index < Clique.size(); Index++){
            Conflicts.SetVertexTag(Clique[Index],Index);
        }
        if(!Conflicts.ColorVertices(Nets.size(),true,true)){
            return false;
        }
        std::size_t LayerCount = 0;
        std::vector<CGraph::TVertexTag> Colors(Nets.size(),0);
        for(std::size_t Index = 0; Index < Nets.size(); Index++){
            Conflicts.GetVertexTag(Index,Colors[Index]);
            LayerCount = std::max(LayerCount,Colors[Index] + 1);
        }
        std::vector<CCircuitLayer> NewLayers(LayerCount);
        for(std::size_t Index = 0; Index < Nets.size(); Index++){
            NewLayers[Colors[Index]].AddCircuitNet(Nets[Index]);
        }
        DLayers = std::move(NewLayers);
        return true;
    }

    static void MarkNetPoints(const SRoutingArea &area, const CCircuitNet &net, std::vector<bool> &used){
        std::vector<SCircuitLocation> Points;
        CircuitNetPoints(net,Points);
        for(const auto &Point : Points){
            if(Point.DX >= area.DOriginX * 2 && Point.DY >= area.DOriginY * 2){
                auto Index = DoubledIndex(area,Point.DX,Point.DY);
                if(Index < used.size()){
                    used[Index] = true;
                }
            }
        }
    }

    // Try to empty a layer by rerouting its nets around occupied points.
    bool RerouteAndOptimizeLayers(){
        if(DLayers.empty()){
            return false;
        }
        auto Area = RoutingArea();
        CMyImplGridGraph Grid(Area.DWidth,Area.DHeight);
        auto Owners = PinOwners(Grid,Area);
        bool Removed = true;
        while(Removed && DLayers.size() > 1){
            Removed = false;

            std::vector<std::size_t> Order(DLayers.size());
            for(std::size_t Index = 0; Index < Order.size(); Index++){
                Order[Index] = Index;
            }
            std::sort(Order.begin(),Order.end(),[&](std::size_t a, std::size_t b){
                if(DLayers[a].NetCount() != DLayers[b].NetCount()){
                    return DLayers[a].NetCount() < DLayers[b].NetCount();
                }
                return a < b;
            });
            for(auto RemoveIndex : Order){
                std::vector<CCircuitLayer> Trial;
                for(std::size_t Index = 0; Index < DLayers.size(); Index++){
                    if(Index != RemoveIndex){
                        Trial.push_back(DLayers[Index]);
                    }
                }

                std::vector<std::vector<bool>> Used(Trial.size());
                bool AllMoved = true;
                for(std::size_t NetIndex = 0; NetIndex < DLayers[RemoveIndex].NetCount() && AllMoved; NetIndex++){
                    CCircuitNet Net;
                    DLayers[RemoveIndex].CircuitNet(NetIndex,Net);
                    CCircuitNetlist::TCircuitID Circuit;
                    if(!DNetlist.CircuitNameToIndex(Net.Name(),Circuit)){
                        AllMoved = false;
                        break;
                    }
                    bool Moved = false;
                    for(std::size_t LayerIndex = 0; LayerIndex < Trial.size() && !Moved; LayerIndex++){
                        if(Used[LayerIndex].empty()){
                            Used[LayerIndex].resize(Area.DWidth * 2 * Area.DHeight * 2,false);
                            for(std::size_t Index = 0; Index < Trial[LayerIndex].NetCount(); Index++){
                                CCircuitNet Existing;
                                Trial[LayerIndex].CircuitNet(Index,Existing);
                                MarkNetPoints(Area,Existing,Used[LayerIndex]);
                            }
                        }
                        CCircuitNet Rerouted;
                        if(!RouteNet(Grid,Area,Owners,Used[LayerIndex],Circuit,Net.Name(),CircuitPins(Circuit),Rerouted)){
                            continue;
                        }

                        CCircuitLayer Check = Trial[LayerIndex];
                        Check.AddCircuitNet(Rerouted);
                        std::vector<std::pair<TCircuitName,TCircuitName>> ShortedNets;
                        if(Check.GetShortedNets(ShortedNets)){
                            continue;
                        }
                        Trial[LayerIndex] = Check;
                        MarkNetPoints(Area,Rerouted,Used[LayerIndex]);
                        Moved = true;
                    }
                    AllMoved = Moved;
                }
                if(AllMoved){
                    DLayers = std::move(Trial);
                    Removed = true;
                    break;
                }
            }
        }
        return true;
    }
};

CCircuitBoard::CCircuitBoard(){
    DImplemenetation = std::make_unique<SImplementation>();
}

CCircuitBoard::CCircuitBoard(const CCircuitBoard &board){
    DImplemenetation = std::make_unique<SImplementation>(*board.DImplemenetation);
}

CCircuitBoard::CCircuitBoard(CCircuitBoard &&board){
    DImplemenetation = std::move(board.DImplemenetation);
}

CCircuitBoard::~CCircuitBoard(){

}

CCircuitBoard &CCircuitBoard::operator=(const CCircuitBoard &board){
    if(this != &board){
        DImplemenetation = std::make_unique<SImplementation>(*board.DImplemenetation);
    }
    return *this;
}

CCircuitBoard &CCircuitBoard::operator=(CCircuitBoard &&board) noexcept{
    if(this != &board){
        DImplemenetation = std::move(board.DImplemenetation);
    }
    return *this;
}

SCircuitLocation CCircuitBoard::Dimensions() const{
    return DImplemenetation->Dimensions();
}

TLayerCoordinate CCircuitBoard::LayerCount() const{
    return DImplemenetation->DLayers.size();
}

std::size_t CCircuitBoard::Perimeter() const{
    return DImplemenetation->DPerimeter;
}

std::size_t CCircuitBoard::Perimeter(std::size_t perimeter){
    DImplemenetation->DPerimeter = perimeter;
    return DImplemenetation->DPerimeter;
}

bool CCircuitBoard::Layer(TLayerCoordinate index, CCircuitLayer &layer) const{
    if(index < DImplemenetation->DLayers.size()){
        layer = DImplemenetation->DLayers[index];
        return true;
    }
    return false;
}

CCircuitBoard CCircuitBoard::CreateBoardFromNetlist(const CCircuitNetlist &netlist){
    CCircuitBoard Board;
    Board.DImplemenetation->DNetlist = netlist;
    Board.DImplemenetation->CreateInitialLayers();
    return Board;
}

CCircuitBoard CCircuitBoard::CreateBoardFromNetlistAndLayers(const CCircuitNetlist &netlist, const std::vector<CCircuitLayer> &layers){
    CCircuitBoard Board;
    Board.DImplemenetation->DNetlist = netlist;
    Board.DImplemenetation->DLayers = layers;
    return Board;
}

const CCircuitNetlist &CCircuitBoard::Netlist() const{
    return DImplemenetation->DNetlist;
}

bool CCircuitBoard::CreateLayerNets(){
    return DImplemenetation->CreateLayerNets();
}

bool CCircuitBoard::MinimizeLayers(){
    return DImplemenetation->MinimizeLayers();
}

bool CCircuitBoard::RerouteAndOptimizeLayers(){
    return DImplemenetation->RerouteAndOptimizeLayers();
}
