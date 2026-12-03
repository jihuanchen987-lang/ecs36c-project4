#ifndef CIRCUIT_POINTS_H
#define CIRCUIT_POINTS_H

#include <vector>
#include <algorithm>
#include "CircuitNet.h"

// Helpers used by the circuit layer and circuit board to find shorted nets.
// Every trace edge is elaborated into single steps and each point is marked as
// part of its net. Grouping the points by location gives the list of nets at
// each location; more than one net at a point means those nets are shorted.
//
// The coordinates are doubled so the middle of every single step is also a
// whole number point. This way two diagonal steps that cross each other
// (for example (0,0)-(1,1) and (1,0)-(0,1)) share the middle point (1,1).

// Gets every (doubled) point used by the net: its pins, and every point and
// the middle of every single step of its trace edges (the edges are elaborated
// one step at a time, edges are straight or 45 degrees).
inline void CircuitNetPoints(const CCircuitNet &net, std::vector<SCircuitLocation> &points){
    points.clear();
    for(std::size_t PinIndex = 0; PinIndex < net.PinCount(); PinIndex++){
        SCircuitLocation Pin;
        if(net.PinLocation(PinIndex,Pin)){
            points.push_back({Pin.DX * 2, Pin.DY * 2});
        }
    }
    for(std::size_t TraceIndex = 0; TraceIndex < net.TraceCount(); TraceIndex++){
        CCircuitTrace Trace;
        if(!net.Trace(TraceIndex,Trace)){
            continue;
        }
        for(std::size_t EdgeIndex = 0; EdgeIndex < Trace.EdgeCount(); EdgeIndex++){
            SCircuitTraceEdge Edge;
            if(!Trace.Edge(EdgeIndex,Edge)){
                continue;
            }
            // doubled coordinates, so one step is 2 and half a step is 1
            TCircuitCoordinate X = Edge.DSource.DX * 2, Y = Edge.DSource.DY * 2;
            TCircuitCoordinate EndX = Edge.DDestination.DX * 2, EndY = Edge.DDestination.DY * 2;
            points.push_back({X,Y});
            while(X != EndX || Y != EndY){
                if(X < EndX){
                    X++;
                }
                else if(X > EndX){
                    X--;
                }
                if(Y < EndY){
                    Y++;
                }
                else if(Y > EndY){
                    Y--;
                }
                points.push_back({X,Y});
            }
        }
    }
}

// One point used by a net
struct SCircuitNetPoint{
    SCircuitLocation DLocation;
    std::size_t DNet;

    auto operator<=>(const SCircuitNetPoint &) const = default;
};

// Returns an adjacency matrix: shorted[i][j] is true if nets i and j share a point.
// All (location, net) pairs are sorted, so the same location ends up next to each
// other; each run of equal locations is the list of nets at that location.
inline std::vector<std::vector<bool>> CircuitShortedMatrix(const std::vector<CCircuitNet> &nets){
    std::vector<SCircuitNetPoint> AllPoints;
    std::vector<SCircuitLocation> Points;
    for(std::size_t NetIndex = 0; NetIndex < nets.size(); NetIndex++){
        CircuitNetPoints(nets[NetIndex],Points);
        for(const auto &Point : Points){
            AllPoints.push_back({Point,NetIndex});
        }
    }
    std::sort(AllPoints.begin(),AllPoints.end());
    AllPoints.erase(std::unique(AllPoints.begin(),AllPoints.end()),AllPoints.end());
    std::vector<std::vector<bool>> Shorted(nets.size(),std::vector<bool>(nets.size(),false));
    std::size_t Start = 0;
    while(Start < AllPoints.size()){
        // find the end of the run of points at the same location
        std::size_t End = Start + 1;
        while(End < AllPoints.size() && AllPoints[End].DLocation == AllPoints[Start].DLocation){
            End++;
        }
        // every pair of nets in the run is shorted
        for(std::size_t First = Start; First < End; First++){
            for(std::size_t Second = First + 1; Second < End; Second++){
                Shorted[AllPoints[First].DNet][AllPoints[Second].DNet] = true;
                Shorted[AllPoints[Second].DNet][AllPoints[First].DNet] = true;
            }
        }
        Start = End;
    }
    return Shorted;
}

#endif
