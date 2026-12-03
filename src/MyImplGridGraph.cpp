#include "MyImplGridGraph.h"
#include "MinHeap.h"
#include <vector>
#include <deque>
#include <cmath>
#include <limits>

struct CMyImplGridGraph::SImplementation{
    // N, NE, E, SE, S, SW, W, NW
    constexpr static int DirectionX[8] = { 0,  1, 1, 1, 0, -1, -1, -1};
    constexpr static int DirectionY[8] = {-1, -1, 0, 1, 1,  1,  0, -1};

    TGridCoordinate DWidth;
    TGridCoordinate DHeight;
    SGridConnectionPattern DPattern;
    std::vector<TVertexTag> DTags;
    std::vector<TGridVertexConnectionMask> DOverrideMasks;  // per vertex mask
    std::vector<bool> DHasOverride;                         // use mask instead of pattern

    SImplementation(TGridCoordinate width, TGridCoordinate height, const SGridConnectionPattern &pattern){
        DWidth = width;
        DHeight = height;
        DPattern = pattern;
        std::size_t Count = (width == 0 || height == 0) ? 0 : width * height;
        DTags.resize(Count,0);
        DOverrideMasks.resize(Count,GridVertexConnectionNone);
        DHasOverride.resize(Count,false);
    }

    bool VertexIDIsValid(TVertexID id) const{
        return id < DTags.size();
    }

    // id = y * width + x
    TVertexID LocationToID(TGridCoordinate x, TGridCoordinate y) const{
        if(x < DWidth && y < DHeight){
            return y * DWidth + x;
        }
        return VertexIDInvalid;
    }

    // Neighbor in that direction (mask already checked the boundary)
    TVertexID Step(TVertexID id, std::size_t direction) const{
        long long Offset = DirectionX[direction] + DirectionY[direction] * static_cast<long long>(DWidth);
        return static_cast<TVertexID>(static_cast<long long>(id) + Offset);
    }

    // Directions that stay inside the grid
    TGridVertexConnectionMask BoundaryMask(TGridCoordinate x, TGridCoordinate y) const{
        TGridVertexConnectionMask Mask = GridVertexConnectionAll;
        if(x == 0){
            Mask &= ~(GridDirectionBit(EGridDirection::SW) | GridDirectionBit(EGridDirection::W) | GridDirectionBit(EGridDirection::NW));
        }
        if(y == 0){
            Mask &= ~(GridDirectionBit(EGridDirection::NW) | GridDirectionBit(EGridDirection::N) | GridDirectionBit(EGridDirection::NE));
        }
        if(x + 1 >= DWidth){
            Mask &= ~(GridDirectionBit(EGridDirection::NE) | GridDirectionBit(EGridDirection::E) | GridDirectionBit(EGridDirection::SE));
        }
        if(y + 1 >= DHeight){
            Mask &= ~(GridDirectionBit(EGridDirection::SE) | GridDirectionBit(EGridDirection::S) | GridDirectionBit(EGridDirection::SW));
        }
        return Mask;
    }

    // Pattern mask by row/column parity
    TGridVertexConnectionMask PatternMask(TGridCoordinate x, TGridCoordinate y) const{
        bool EvenColumn = x % 2 == 0;
        bool EvenRow = y % 2 == 0;
        if(EvenRow){
            return EvenColumn ? DPattern.DEvenRowEvenColumn : DPattern.DEvenRowOddColumn;
        }
        return EvenColumn ? DPattern.DOddRowEvenColumn : DPattern.DOddRowOddColumn;
    }

    TGridVertexConnectionMask EffectiveMask(TVertexID id, TGridCoordinate x, TGridCoordinate y) const{
        auto Mask = DHasOverride[id] ? DOverrideMasks[id] : PatternMask(x,y);
        return Mask & BoundaryMask(x,y);
    }

    TGridVertexConnectionMask GetVertexConnectionMask(TVertexID id) const noexcept{
        if(!VertexIDIsValid(id)){
            return GridVertexConnectionNone;
        }
        return EffectiveMask(id, id % DWidth, id / DWidth);
    }

    // Direction from src to dest, 8 if not next to each other
    std::size_t DirectionBetween(TVertexID src, TVertexID dest) const{
        long long DX = static_cast<long long>(dest % DWidth) - static_cast<long long>(src % DWidth);
        long long DY = static_cast<long long>(dest / DWidth) - static_cast<long long>(src / DWidth);
        for(std::size_t Direction = 0; Direction < 8; Direction++){
            if(DirectionX[Direction] == DX && DirectionY[Direction] == DY){
                return Direction;
            }
        }
        return 8;
    }

    // straight = 1, diagonal = sqrt(2)
    static double DirectionWeight(std::size_t direction){
        return (direction % 2) ? std::sqrt(2.0) : 1.0;
    }

    std::size_t VertexCount() const noexcept{
        return DTags.size();
    }

    bool GetVertexTag(TVertexID id, TVertexTag &tag) const noexcept{
        if(VertexIDIsValid(id)){
            tag = DTags[id];
            return true;
        }
        return false;
    }

    bool SetVertexTag(TVertexID id, TVertexTag tag) noexcept{
        if(VertexIDIsValid(id)){
            DTags[id] = tag;
            return true;
        }
        return false;
    }

    bool GetVertexNeighbors(TVertexID id, std::vector<TVertexID> &neighbors) const noexcept{
        if(!VertexIDIsValid(id)){
            return false;
        }
        neighbors.clear();
        auto Mask = GetVertexConnectionMask(id);
        for(std::size_t Direction = 0; Direction < 8; Direction++){
            if(Mask & GridDirectionBit(static_cast<EGridDirection>(Direction))){
                neighbors.push_back(Step(id,Direction));
            }
        }
        return true;
    }

    bool EdgeExists(TVertexID src, TVertexID dest) const noexcept{
        if(!VertexIDIsValid(src) || !VertexIDIsValid(dest)){
            return false;
        }
        auto Direction = DirectionBetween(src,dest);
        if(Direction == 8){
            return false;
        }
        return GetVertexConnectionMask(src) & GridDirectionBit(static_cast<EGridDirection>(Direction));
    }

    bool GetEdgeWeight(TVertexID src, TVertexID dest, double &weight) const noexcept{
        if(!EdgeExists(src,dest)){
            return false;
        }
        weight = DirectionWeight(DirectionBetween(src,dest));
        return true;
    }

    void BreadthFirstSearchUnweighted(TVertexID start, const TTraversalFunction &callback) const noexcept{
        if(!VertexIDIsValid(start)){
            return;
        }
        std::deque<TVertexID> Horizon;
        std::vector<bool> Visited(DTags.size(),false);
        std::vector<std::size_t> Depth(DTags.size(),0);
        std::vector<TVertexID> Parent(DTags.size(),VertexIDInvalid);
        std::vector<TVertexID> Neighbors;
        Horizon.push_back(start);
        Visited[start] = true;
        while(!Horizon.empty()){
            auto Current = Horizon.front();
            Horizon.pop_front();
            auto Control = callback(Current,Parent[Current],Depth[Current],std::numeric_limits<double>::quiet_NaN());
            if(Control == EGraphTraversal::Stop){
                break;
            }
            if(Control == EGraphTraversal::Continue){
                GetVertexNeighbors(Current,Neighbors);
                for(auto Next : Neighbors){
                    if(!Visited[Next]){
                        Visited[Next] = true;
                        Parent[Next] = Current;
                        Depth[Next] = Depth[Current] + 1;
                        Horizon.push_back(Next);
                    }
                }
            }
        }
    }

    // Returns false if stopped
    bool DepthFirstSearchInternal(TVertexID id, TVertexID parent, std::size_t depth, std::vector<bool> &visited, const TTraversalFunction &callback) const noexcept{
        visited[id] = true;
        auto Control = callback(id,parent,depth,std::numeric_limits<double>::quiet_NaN());
        if(Control == EGraphTraversal::Stop){
            return false;
        }
        if(Control == EGraphTraversal::Continue){
            std::vector<TVertexID> Neighbors;
            GetVertexNeighbors(id,Neighbors);
            for(auto Next : Neighbors){
                if(!visited[Next]){
                    if(!DepthFirstSearchInternal(Next,id,depth + 1,visited,callback)){
                        return false;
                    }
                }
            }
        }
        return true;
    }

    void DepthFirstSearch(TVertexID start, const TTraversalFunction &callback) const noexcept{
        std::vector<bool> Visited(DTags.size(),false);
        if(VertexIDIsValid(start)){
            DepthFirstSearchInternal(start,VertexIDInvalid,0,Visited,callback);
        }
    }

    // Dijkstra, neighbor id = id + offset of the direction
    bool BreadthFirstSearchWeighted(TVertexID start, const TTraversalFunction &callback) const noexcept{
        if(!VertexIDIsValid(start)){
            return false;
        }
        const double DiagonalWeight = std::sqrt(2.0);
        long long Offset[8];
        for(std::size_t Direction = 0; Direction < 8; Direction++){
            Offset[Direction] = DirectionX[Direction] + DirectionY[Direction] * static_cast<long long>(DWidth);
        }
        CMinHeap<double,TVertexID> Horizon;
        std::vector<bool> Visited(DTags.size(),false);
        std::vector<double> Distance(DTags.size(),std::numeric_limits<double>::infinity());
        std::vector<std::size_t> Depth(DTags.size(),0);
        std::vector<TVertexID> Parent(DTags.size(),VertexIDInvalid);
        Distance[start] = 0.0;
        Horizon.Push(0.0,start);
        while(!Horizon.Empty()){
            auto Current = Horizon.Top().second;
            Horizon.Pop();
            if(Visited[Current]){
                continue;
            }
            Visited[Current] = true;
            auto Control = callback(Current,Parent[Current],Depth[Current],Distance[Current]);
            if(Control == EGraphTraversal::Stop){
                return false;
            }
            if(Control == EGraphTraversal::SkipNeighbors){
                continue;
            }
            auto Mask = EffectiveMask(Current, Current % DWidth, Current / DWidth);
            for(std::size_t Direction = 0; Direction < 8; Direction++){
                if(!(Mask & (1 << Direction))){
                    continue;
                }
                TVertexID Next = static_cast<TVertexID>(static_cast<long long>(Current) + Offset[Direction]);
                if(Visited[Next]){
                    continue;
                }
                // odd directions are diagonals
                auto NewDistance = Distance[Current] + ((Direction & 1) ? DiagonalWeight : 1.0);
                if(NewDistance < Distance[Next]){
                    Distance[Next] = NewDistance;
                    Parent[Next] = Current;
                    Depth[Next] = Depth[Current] + 1;
                    Horizon.Push(NewDistance,Next);
                }
            }
        }
        return true;
    }

    bool ForEach(const TTraversalFunction &callback) const noexcept{
        for(TVertexID Index = 0; Index < DTags.size(); Index++){
            auto Control = callback(Index,VertexIDInvalid,0,std::numeric_limits<double>::quiet_NaN());
            if(Control == EGraphTraversal::Stop){
                return false;
            }
        }
        return true;
    }

    bool GetVertexLocation(TVertexID id, SGridLocation &location) const noexcept{
        if(VertexIDIsValid(id)){
            location.DX = id % DWidth;
            location.DY = id / DWidth;
            return true;
        }
        return false;
    }

    bool SetVertexConnectionMask(TVertexID id, TGridVertexConnectionMask mask) noexcept{
        if(VertexIDIsValid(id)){
            DOverrideMasks[id] = mask;
            DHasOverride[id] = true;
            return true;
        }
        return false;
    }

    // Go back to the pattern
    bool ClearVertexConnectionMask(TVertexID id) noexcept{
        if(VertexIDIsValid(id)){
            DOverrideMasks[id] = GridVertexConnectionNone;
            DHasOverride[id] = false;
            return true;
        }
        return false;
    }
};

CMyImplGridGraph::CMyImplGridGraph(TGridCoordinate width, TGridCoordinate height, const SGridConnectionPattern &pattern){
    DImplementation = std::make_unique<SImplementation>(width,height,pattern);
}

CMyImplGridGraph::~CMyImplGridGraph(){

}

std::size_t CMyImplGridGraph::VertexCount() const noexcept{
    return DImplementation->VertexCount();
}

bool CMyImplGridGraph::GetVertexTag(TVertexID id, TVertexTag &tag) const noexcept{
    return DImplementation->GetVertexTag(id,tag);
}

bool CMyImplGridGraph::GetVertexNeighbors(TVertexID id, std::vector<TVertexID> &neighbors) const noexcept{
    return DImplementation->GetVertexNeighbors(id,neighbors);
}

bool CMyImplGridGraph::EdgeExists(TVertexID src, TVertexID dest) const noexcept{
    return DImplementation->EdgeExists(src,dest);
}

bool CMyImplGridGraph::GetEdgeWeight(TVertexID src, TVertexID dest, double &weight) const noexcept{
    return DImplementation->GetEdgeWeight(src,dest,weight);
}

void CMyImplGridGraph::BreadthFirstSearchUnweighted(TVertexID start, const TTraversalFunction &callback) const noexcept{
    DImplementation->BreadthFirstSearchUnweighted(start,callback);
}

void CMyImplGridGraph::DepthFirstSearch(TVertexID start, const TTraversalFunction &callback) const noexcept{
    DImplementation->DepthFirstSearch(start,callback);
}

bool CMyImplGridGraph::BreadthFirstSearchWeighted(TVertexID start, const TTraversalFunction &callback) const noexcept{
    return DImplementation->BreadthFirstSearchWeighted(start,callback);
}

bool CMyImplGridGraph::ForEach(const TTraversalFunction &callback) const noexcept{
    return DImplementation->ForEach(callback);
}

bool CMyImplGridGraph::SetVertexTag(TVertexID id, TVertexTag tag) noexcept{
    return DImplementation->SetVertexTag(id,tag);
}

SGridConnectionPattern CMyImplGridGraph::GetGridConnectionPattern() const noexcept{
    return DImplementation->DPattern;
}

CGraph::TVertexID CMyImplGridGraph::GetVertex(const SGridLocation &location) const noexcept{
    return DImplementation->LocationToID(location.DX,location.DY);
}

CGraph::TVertexID CMyImplGridGraph::GetVertex(TGridCoordinate x, TGridCoordinate y) const noexcept{
    return DImplementation->LocationToID(x,y);
}

TGridVertexConnectionMask CMyImplGridGraph::GetVertexConnectionMask(TVertexID id) const noexcept{
    return DImplementation->GetVertexConnectionMask(id);
}

bool CMyImplGridGraph::GetVertexLocation(TVertexID id, SGridLocation &location) const noexcept{
    return DImplementation->GetVertexLocation(id,location);
}

TGridCoordinate CMyImplGridGraph::Width() const noexcept{
    return DImplementation->DWidth;
}

TGridCoordinate CMyImplGridGraph::Height() const noexcept{
    return DImplementation->DHeight;
}

bool CMyImplGridGraph::SetGridConnectionPattern(const SGridConnectionPattern &pattern) noexcept{
    DImplementation->DPattern = pattern;
    return true;
}

bool CMyImplGridGraph::SetVertexConnectionMask(TVertexID id, TGridVertexConnectionMask mask) noexcept{
    return DImplementation->SetVertexConnectionMask(id,mask);
}

bool CMyImplGridGraph::ClearVertexConnectionMask(TVertexID id) noexcept{
    return DImplementation->ClearVertexConnectionMask(id);
}
