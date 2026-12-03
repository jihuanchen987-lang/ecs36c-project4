#ifndef MY_IMPL_GRID_GRAPH_H
#define MY_IMPL_GRID_GRAPH_H

#include "GridGraph.h"
#include <memory>

// Grid graph where every (x,y) location is a vertex and the edges come from the
// connection masks (pattern by row/column parity, or a per-vertex override).
class CMyImplGridGraph : public virtual CMutableGridGraph{
    private:
        struct SImplementation;
        std::unique_ptr<SImplementation> DImplementation;
    public:
        CMyImplGridGraph(TGridCoordinate width, TGridCoordinate height, const SGridConnectionPattern &pattern = {});

        ~CMyImplGridGraph();

        std::size_t VertexCount() const noexcept override;

        bool GetVertexTag(TVertexID id, TVertexTag &tag) const noexcept override;

        bool GetVertexNeighbors(TVertexID id, std::vector<TVertexID> &neighbors) const noexcept override;

        bool EdgeExists(TVertexID src, TVertexID dest) const noexcept override;

        bool GetEdgeWeight(TVertexID src, TVertexID dest, double &weight) const noexcept override;

        void BreadthFirstSearchUnweighted(TVertexID start, const TTraversalFunction &callback) const noexcept override;

        void DepthFirstSearch(TVertexID start, const TTraversalFunction &callback) const noexcept override;

        bool BreadthFirstSearchWeighted(TVertexID start, const TTraversalFunction &callback) const noexcept override;

        bool ForEach(const TTraversalFunction &callback) const noexcept override;

        bool SetVertexTag(TVertexID id, TVertexTag tag) noexcept override;

        SGridConnectionPattern GetGridConnectionPattern() const noexcept override;

        TVertexID GetVertex(const SGridLocation &location) const noexcept override;

        TVertexID GetVertex(TGridCoordinate x, TGridCoordinate y) const noexcept override;

        TGridVertexConnectionMask GetVertexConnectionMask(TVertexID id) const noexcept override;

        bool GetVertexLocation(TVertexID id, SGridLocation &location) const noexcept override;

        TGridCoordinate Width() const noexcept override;

        TGridCoordinate Height() const noexcept override;

        bool SetGridConnectionPattern(const SGridConnectionPattern &pattern) noexcept override;

        bool SetVertexConnectionMask(TVertexID id, TGridVertexConnectionMask mask) noexcept override;

        bool ClearVertexConnectionMask(TVertexID id) noexcept override;
};

#endif
