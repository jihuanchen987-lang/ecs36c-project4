#include "AdjacencyListGraph.h"
#include "MinHeap.h"
#include <vector>
#include <deque>
#include <cmath>
#include <limits>
#include <algorithm>

struct CAdjacencyListGraph::SImplementation{
    struct SEdge{
        TVertexID DDestination;
        double DWeight;
    };

    struct SVertex{
        std::vector<SEdge> DEdges;
        TVertexTag DTag;
    };

    std::vector<SVertex> DVertices;
    std::vector<bool> DDeleted;
    std::size_t DDeleteCount;

    SImplementation(const std::vector<CGraph::TVertexTag> &tags,const std::vector<std::tuple<CGraph::TVertexID, CGraph::TVertexID, double, bool>>& edges){
        DDeleteCount = 0;
        for(auto &Tag : tags){
            AddVertex(Tag);
        }
        for(auto &Edge : edges){
            AddEdge(std::get<0>(Edge),std::get<1>(Edge),std::get<2>(Edge),std::get<3>(Edge));
        }
    }

    bool VertexIDIsValid(TVertexID id) const{
        return id < DVertices.size() && !DDeleted[id];
    }

    // Returns the total number of vertices in the graph.
    std::size_t VertexCount() const noexcept{
        return DVertices.size() - DDeleteCount;
    }

    // Gets the tag associated with a vertex.
    // Returns true if the vertex exists and its tag was retrieved.
    bool GetVertexTag(TVertexID id, TVertexTag &tag) const noexcept{
        if(VertexIDIsValid(id)){
            tag = DVertices[id].DTag;
            return true;
        }
        return false;
    }


    // Gets all neighboring vertices connected to the specified vertex.
    // Returns true if the vertex exists and its neighbors were retrieved.
    bool GetVertexNeighbors(TVertexID id, std::vector<TVertexID> &neighbors) const noexcept{
        if(VertexIDIsValid(id)){
            neighbors.clear();
            for(auto &Edge : DVertices[id].DEdges){
                if(VertexIDIsValid(Edge.DDestination)){
                    neighbors.push_back(Edge.DDestination);
                }
            }
            return true;
        }
        return false;
    }


    // Checks whether an edge exists between two vertices.
    bool EdgeExists(TVertexID src, TVertexID dest) const noexcept{
        if(VertexIDIsValid(src) && VertexIDIsValid(dest)){
            for(auto &Edge : DVertices[src].DEdges){
                if(Edge.DDestination == dest){
                    return true;
                }
            }
        }
        return false;
    }


    // Gets the weight of an edge between two vertices.
    // Returns true if the edge exists and its weight was retrieved.
    bool GetEdgeWeight(TVertexID src, TVertexID dest, double &weight) const noexcept{
        if(VertexIDIsValid(src) && VertexIDIsValid(dest)){
            for(auto &Edge : DVertices[src].DEdges){
                if(Edge.DDestination == dest){
                    weight = Edge.DWeight;
                    return true;
                }
            }
        }
        return false;
    }


    // Performs an unweighted breadth-first search starting at the specified vertex.
    // Calls the callback for each visited vertex.
    void BreadthFirstSearchUnweighted(TVertexID start, const TTraversalFunction &callback) const noexcept{
        std::deque<TVertexID> Horizon;
        std::vector<bool> Visited(DVertices.size(),false);
        std::vector<std::size_t> Depth(DVertices.size(),0);
        std::vector<TVertexID> Parent(DVertices.size(),VertexIDInvalid);
        if(VertexIDIsValid(start)){
            Horizon.push_back(start);
            Visited[start] = true;
            while(!Horizon.empty()){
                auto Current = Horizon.front();
                Horizon.pop_front();
                auto CurrentDepth = Depth[Current];
                auto CurrentParent = Parent[Current];
                auto Control = callback(Current,CurrentParent,CurrentDepth,std::numeric_limits<double>::quiet_NaN());
                if(Control == EGraphTraversal::Continue){
                    // add neighbors
                    for(auto &Edge : DVertices[Current].DEdges){
                        if(VertexIDIsValid(Edge.DDestination) && !Visited[Edge.DDestination]){
                            Visited[Edge.DDestination] = true;
                            Horizon.push_back(Edge.DDestination);
                            Parent[Edge.DDestination] = Current;
                            Depth[Edge.DDestination] = CurrentDepth + 1;
                        }
                    }
                }
                else if(Control == EGraphTraversal::Stop){
                    break;
                }
            }
        }
    }


    bool DepthFirstSearchInternal(TVertexID id, TVertexID parent, std::size_t depth, std::vector<bool> &visited, const TTraversalFunction &callback) const noexcept{
        visited[id] = true;
        auto Control = callback(id,parent,depth,std::numeric_limits<double>::quiet_NaN());
        if(Control == EGraphTraversal::Continue){
            for(auto &Edge : DVertices[id].DEdges){
                if(VertexIDIsValid(Edge.DDestination) && !visited[Edge.DDestination]){
                    if(!DepthFirstSearchInternal(Edge.DDestination,id,depth+1,visited,callback)){
                        return false;
                    }
                }
            }
        }
        else if(Control == EGraphTraversal::Stop){
            return false;
        }
        return true;
    }

    // Performs a depth-first search starting at the specified vertex.
    // Calls the callback for each visited vertex.
    void DepthFirstSearch(TVertexID start, const TTraversalFunction &callback) const noexcept{
        std::vector<bool> Visited(DVertices.size(),false);
        if(VertexIDIsValid(start)){
            DepthFirstSearchInternal(start,VertexIDInvalid,0,Visited,callback);
        }
    }

    // Performs a weighted breadth-first search starting at the specified vertex.
    // Returns true if the search completes successfully.
    bool BreadthFirstSearchWeighted(TVertexID start, const TTraversalFunction &callback) const noexcept{
        if(!VertexIDIsValid(start)){
        return false;
        }
        for(TVertexID Index = 0; Index < DVertices.size(); Index++){
            if(VertexIDIsValid(Index)){
                for(auto &Edge : DVertices[Index].DEdges){
                    if(VertexIDIsValid(Edge.DDestination) && (std::isnan(Edge.DWeight) || Edge.DWeight < 0.0)){
                        return false;
                    }
                }
            }
        }
        // Dijkstra's algorithm (Lecture Notes 5) using our own min heap
        // (std::priority_queue is not allowed)
        CMinHeap<double,TVertexID> Horizon;
        std::vector<bool> Visited(DVertices.size(),false);
        std::vector<double> Distance(DVertices.size(),std::numeric_limits<double>::infinity());
        std::vector<std::size_t> Depth(DVertices.size(),0);
        std::vector<TVertexID> Parent(DVertices.size(),VertexIDInvalid);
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
            if(Control == EGraphTraversal::Continue){
                for(auto &Edge : DVertices[Current].DEdges){
                    if(VertexIDIsValid(Edge.DDestination) && !Visited[Edge.DDestination]){
                        auto NewDistance = Distance[Current] +Edge.DWeight;
                        if(NewDistance < Distance[Edge.DDestination]){
                            Distance[Edge.DDestination] = NewDistance;
                            Parent[Edge.DDestination] = Current;
                            Depth[Edge.DDestination] = Depth[Current] + 1;
                            Horizon.Push(NewDistance,Edge.DDestination);
                        }
                    }
                }
            }
            else if(Control == EGraphTraversal::Stop){
                return false;
            }
        }
        return true;
    }


    // Visits every vertex in the graph, calling the callback for each one.
    // Returns true if the traversal completes successfully.
    bool ForEach(const TTraversalFunction &callback) const noexcept{
        for(TVertexID Index = 0; Index < DVertices.size(); Index++){
            if(VertexIDIsValid(Index)){
                auto Control = callback(Index, VertexIDInvalid,0,std::numeric_limits<double>::quiet_NaN());
                if(Control ==  EGraphTraversal::Stop){
                    return false;
                }
            }
        }
        return true;
    }



    // Adds a new vertex with the specified tag.
    // Returns the ID assigned to the new vertex.
    TVertexID AddVertex(TVertexTag tag) noexcept{
        TVertexID NewID = DVertices.size();
        DVertices.push_back({{},tag});
        DDeleted.push_back(false);
        return NewID;
    }


    // Removes the specified vertex from the graph.
    // Returns true if the vertex was successfully removed.
    bool RemoveVertex(TVertexID id) noexcept{
        if(VertexIDIsValid(id)){
            DDeleted[id] = true;
            DDeleteCount++;
            return true;
        }
        return false;
    }


    // Changes the tag associated with the specified vertex.
    // Returns true if the vertex exists and its tag was updated.
    bool SetVertexTag(TVertexID id, TVertexTag tag) noexcept{
        if(VertexIDIsValid(id)){
            DVertices[id].DTag = tag;
            return true;
        }
        return false;
    }


    // Adds an edge between two vertices with the specified weight.
    // If bidir is true, the edge is added in both directions.
    // If no weight is provided, EdgeWeightInvalid is used.
    // Returns true if the edge was successfully added.
    bool AddEdge(TVertexID src, TVertexID dest, double weight = EdgeWeightInvalid, bool bidir = true) noexcept{
        if(VertexIDIsValid(src) && VertexIDIsValid(dest)){
            DVertices[src].DEdges.push_back({dest,weight});
            if(bidir){
                DVertices[dest].DEdges.push_back({src,weight});
            }
            return true;
        }
        return false;
    }


    // Removes the edge between two vertices.
    // Returns true if the edge was successfully removed.
    bool RemoveEdge(TVertexID src, TVertexID dest) noexcept{
        if(VertexIDIsValid(src) && VertexIDIsValid(dest)){
            for(std::size_t Index = 0; Index < DVertices[src].DEdges.size(); Index++){
                if(DVertices[src].DEdges[Index].DDestination == dest){
                    DVertices[src].DEdges.erase(DVertices[src].DEdges.begin() + Index);
                    return true;
                } 
            }
        }
        return false;
    }


    // Changes the weight of an existing edge.
    // Returns true if the edge exists and its weight was updated.
    bool SetEdgeWeight(TVertexID src, TVertexID dest, double weight) noexcept{
        if(VertexIDIsValid(src) && VertexIDIsValid(dest)){
            for(auto &Edge : DVertices[src].DEdges){
                if(Edge.DDestination == dest){
                    Edge.DWeight = weight;
                    return true;
                }
            }
        }
        return false;
    }


    // ------------------------------------------------------------------
    // Graph coloring (greedy order + backtracking)
    // ------------------------------------------------------------------
    // Value used for a vertex that has no color yet
    constexpr static std::size_t NoColor = std::numeric_limits<std::size_t>::max();

    // Backtracking search: colors the vertices in order one at a time. For each
    // vertex try every color that no neighbor uses; if the rest of the vertices
    // can not be colored, undo the color and try the next one.
    static bool ColorSearch(const std::vector<std::vector<std::size_t>> &adjacent, const std::vector<std::size_t> &order,
                            std::size_t position, std::size_t colorlimit, std::vector<std::size_t> &colors){
        if(position == order.size()){
            return true; // every vertex has a color
        }
        auto Vertex = order[position];
        for(std::size_t Color = 0; Color < colorlimit; Color++){
            bool UsedByNeighbor = false;
            for(auto Neighbor : adjacent[Vertex]){
                if(colors[Neighbor] == Color){
                    UsedByNeighbor = true;
                    break;
                }
            }
            if(UsedByNeighbor){
                continue;
            }
            colors[Vertex] = Color;
            if(ColorSearch(adjacent,order,position + 1,colorlimit,colors)){
                return true;
            }
            colors[Vertex] = NoColor; // backtrack
        }
        return false;
    }

    // Attempts to color the graph with at most maxcolors (tags become the colors 0..maxcolors-1).
    // keepcurrent - vertices that already have a tag less than maxcolors keep that color
    //               (used to start from a clique that was already colored)
    // keepbest    - after a coloring is found keep trying one less color and keep the best one
    // Returns true if a coloring was found, otherwise the tags are not changed.
    bool ColorVertices(std::size_t maxcolors, bool keepcurrent, bool keepbest) noexcept{
        std::vector<TVertexID> Vertices;
        std::vector<std::size_t> LocalIndex(DVertices.size(),NoColor);
        for(TVertexID Index = 0; Index < DVertices.size(); Index++){
            if(VertexIDIsValid(Index)){
                LocalIndex[Index] = Vertices.size();
                Vertices.push_back(Index);
            }
        }
        if(Vertices.empty()){
            return true; // nothing to color
        }
        if(maxcolors == 0){
            return false;
        }
        // Undirected neighbor lists (an edge in either direction means different colors)
        std::vector<std::vector<std::size_t>> Adjacent(Vertices.size());
        for(std::size_t Local = 0; Local < Vertices.size(); Local++){
            for(auto &Edge : DVertices[Vertices[Local]].DEdges){
                if(VertexIDIsValid(Edge.DDestination) && Edge.DDestination != Vertices[Local]){
                    auto Other = LocalIndex[Edge.DDestination];
                    Adjacent[Local].push_back(Other);
                    Adjacent[Other].push_back(Local);
                }
            }
        }
        for(auto &Neighbors : Adjacent){
            std::sort(Neighbors.begin(),Neighbors.end());
            Neighbors.erase(std::unique(Neighbors.begin(),Neighbors.end()),Neighbors.end());
        }
        // Colors that are kept from the current tags
        std::vector<std::size_t> FixedColors(Vertices.size(),NoColor);
        std::size_t FixedUsed = 0;
        if(keepcurrent){
            for(std::size_t Local = 0; Local < Vertices.size(); Local++){
                auto Tag = DVertices[Vertices[Local]].DTag;
                if(Tag < maxcolors){
                    FixedColors[Local] = Tag;
                    FixedUsed = std::max(FixedUsed,Tag + 1);
                }
            }
            // Two kept neighbors with the same color can never work
            for(std::size_t Local = 0; Local < Vertices.size(); Local++){
                if(FixedColors[Local] == NoColor){
                    continue;
                }
                for(auto Neighbor : Adjacent[Local]){
                    if(FixedColors[Neighbor] == FixedColors[Local]){
                        return false;
                    }
                }
            }
        }
        // Greedy coloring order: vertices with the most neighbors first
        std::vector<std::size_t> Order;
        for(std::size_t Local = 0; Local < Vertices.size(); Local++){
            if(FixedColors[Local] == NoColor){
                Order.push_back(Local);
            }
        }
        std::sort(Order.begin(),Order.end(),[&](std::size_t a, std::size_t b){
            if(Adjacent[a].size() != Adjacent[b].size()){
                return Adjacent[a].size() > Adjacent[b].size();
            }
            return a < b;
        });
        // Never need more colors than vertices
        std::size_t ColorLimit = std::max(std::min(maxcolors,Vertices.size()),FixedUsed);
        std::vector<std::size_t> Colors = FixedColors;
        if(!ColorSearch(Adjacent,Order,0,ColorLimit,Colors)){
            return false;
        }
        std::vector<std::size_t> BestColors = Colors;
        std::size_t BestCount = *std::max_element(BestColors.begin(),BestColors.end()) + 1;
        if(keepbest){
            // Refine: try again with one less color until it fails.
            // The kept colors are always used, so we can not go below them.
            std::size_t LowerBound = std::max<std::size_t>(FixedUsed,1);
            while(BestCount > LowerBound){
                Colors = FixedColors;
                if(!ColorSearch(Adjacent,Order,0,BestCount - 1,Colors)){
                    break;
                }
                BestColors = Colors;
                BestCount = *std::max_element(BestColors.begin(),BestColors.end()) + 1;
            }
        }
        for(std::size_t Local = 0; Local < Vertices.size(); Local++){
            DVertices[Vertices[Local]].DTag = BestColors[Local];
        }
        return true;
    }

};

CAdjacencyListGraph::CAdjacencyListGraph(const std::vector<CGraph::TVertexTag>& tags,const std::vector<std::tuple<CGraph::TVertexID, CGraph::TVertexID, double, bool>>& edges){
    DImplementation = std::make_unique<SImplementation>(tags,edges);
}


// Virtual destructor for proper cleanup of derived graph classes.
CAdjacencyListGraph::~CAdjacencyListGraph(){

}


// Returns the total number of vertices in the graph.
std::size_t CAdjacencyListGraph::VertexCount() const noexcept{
    return DImplementation->VertexCount();
}


// Gets the tag associated with a vertex.
// Returns true if the vertex exists and its tag was retrieved.
bool CAdjacencyListGraph::GetVertexTag(TVertexID id, TVertexTag &tag) const noexcept{
    return DImplementation->GetVertexTag(id,tag);
}


// Gets all neighboring vertices connected to the specified vertex.
// Returns true if the vertex exists and its neighbors were retrieved.
bool CAdjacencyListGraph::GetVertexNeighbors(TVertexID id, std::vector<TVertexID> &neighbors) const noexcept{
    return DImplementation->GetVertexNeighbors(id,neighbors);
}


// Checks whether an edge exists between two vertices.
bool CAdjacencyListGraph::EdgeExists(TVertexID src, TVertexID dest) const noexcept{
    return DImplementation->EdgeExists(src,dest);
}


// Gets the weight of an edge between two vertices.
// Returns true if the edge exists and its weight was retrieved.
bool CAdjacencyListGraph::GetEdgeWeight(TVertexID src, TVertexID dest, double &weight) const noexcept{
    return DImplementation->GetEdgeWeight(src,dest,weight);
}


// Performs an unweighted breadth-first search starting at the specified vertex.
// Calls the callback for each visited vertex.
void CAdjacencyListGraph::BreadthFirstSearchUnweighted(TVertexID start, const TTraversalFunction &callback) const noexcept{
    DImplementation->BreadthFirstSearchUnweighted(start,callback);
}


// Performs a depth-first search starting at the specified vertex.
// Calls the callback for each visited vertex.
void CAdjacencyListGraph::DepthFirstSearch(TVertexID start, const TTraversalFunction &callback) const noexcept{
    DImplementation->DepthFirstSearch(start,callback);
}


// Performs a weighted breadth-first search starting at the specified vertex.
// Returns true if the search completes successfully.
bool CAdjacencyListGraph::BreadthFirstSearchWeighted(TVertexID start, const TTraversalFunction &callback) const noexcept{
    return DImplementation->BreadthFirstSearchWeighted(start,callback);
}


// Visits every vertex in the graph, calling the callback for each one.
// Returns true if the traversal completes successfully.
bool CAdjacencyListGraph::ForEach(const TTraversalFunction &callback) const noexcept{
    return DImplementation->ForEach(callback);
}



// Adds a new vertex with the specified tag.
// Returns the ID assigned to the new vertex.
CGraph::TVertexID CAdjacencyListGraph::AddVertex(TVertexTag tag) noexcept{
    return DImplementation->AddVertex(tag);
}


// Removes the specified vertex from the graph.
// Returns true if the vertex was successfully removed.
bool CAdjacencyListGraph::RemoveVertex(TVertexID id) noexcept{
    return DImplementation->RemoveVertex(id);
}


// Changes the tag associated with the specified vertex.
// Returns true if the vertex exists and its tag was updated.
bool CAdjacencyListGraph::SetVertexTag(TVertexID id, TVertexTag tag) noexcept{
    return DImplementation->SetVertexTag(id,tag);
}


// Adds an edge between two vertices with the specified weight.
// If bidir is true, the edge is added in both directions.
// If no weight is provided, EdgeWeightInvalid is used.
// Returns true if the edge was successfully added.
bool CAdjacencyListGraph::AddEdge(TVertexID src, TVertexID dest, double weight, bool bidir) noexcept{
    return DImplementation->AddEdge(src,dest,weight,bidir);
}


// Removes the edge between two vertices.
// Returns true if the edge was successfully removed.
bool CAdjacencyListGraph::RemoveEdge(TVertexID src, TVertexID dest) noexcept{
    return DImplementation->RemoveEdge(src,dest);
}


// Changes the weight of an existing edge.
// Returns true if the edge exists and its weight was updated.
bool CAdjacencyListGraph::SetEdgeWeight(TVertexID src, TVertexID dest, double weight) noexcept{
    return DImplementation->SetEdgeWeight(src,dest,weight);
}


// Attempts to color the graph with at most maxcolors.
// Returns true if every vertex was given a color (stored in the tag).
bool CAdjacencyListGraph::ColorVertices(std::size_t maxcolors, bool keepcurrent, bool keepbest) noexcept{
    return DImplementation->ColorVertices(maxcolors,keepcurrent,keepbest);
}
