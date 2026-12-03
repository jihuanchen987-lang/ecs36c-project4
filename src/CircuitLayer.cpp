#include "CircuitLayer.h"
#include "CircuitPoints.h"
#include "TrieMap.h"
#include <vector>
#include <utility>

struct CCircuitLayer::SImplementation{
    std::vector<CCircuitNet> DNets;                          // nets in the order they were added
    CTrieMap<TCircuitName, std::size_t> DNameToIndex;        // symbol table: net name -> index in DNets

    // Returns true if any net in the layer already has a pin at the location
    bool LocationHasPin(const SCircuitLocation &location) const{
        for(const auto &Net : DNets){
            for(std::size_t PinIndex = 0; PinIndex < Net.PinCount(); PinIndex++){
                SCircuitLocation Pin;
                if(Net.PinLocation(PinIndex,Pin) && Pin == location){
                    return true;
                }
            }
        }
        return false;
    }

    // Total pins of every net
    std::size_t PinCount() const{
        std::size_t Count = 0;
        for(const auto &Net : DNets){
            Count += Net.PinCount();
        }
        return Count;
    }

    // The pins are numbered net by net, in the order the nets were added
    bool PinLocation(std::size_t index, SCircuitLocation &location) const{
        for(const auto &Net : DNets){
            if(index < Net.PinCount()){
                return Net.PinLocation(index,location);
            }
            index -= Net.PinCount();
        }
        return false;
    }

    bool PinLocations(const TCircuitName &name, std::vector<SCircuitLocation> &locations) const{
        std::size_t NetIndex;
        if(!DNameToIndex.Find(name,NetIndex)){
            return false;
        }
        locations.clear();
        const auto &Net = DNets[NetIndex];
        for(std::size_t PinIndex = 0; PinIndex < Net.PinCount(); PinIndex++){
            SCircuitLocation Pin;
            if(Net.PinLocation(PinIndex,Pin)){
                locations.push_back(Pin);
            }
        }
        return true;
    }

    // Adds a pin to the named net (the net is created if needed).
    // Fails if any net already has a pin at that location.
    bool AddPin(const TCircuitName &name, const SCircuitLocation &location){
        if(name.empty() || LocationHasPin(location)){
            return false;
        }
        std::size_t NetIndex;
        if(!DNameToIndex.Find(name,NetIndex)){
            CCircuitNet NewNet;
            NewNet.Name(name);
            NetIndex = DNets.size();
            DNameToIndex.Add(name,NetIndex);
            DNets.push_back(NewNet);
        }
        return DNets[NetIndex].AddPinLocation(location);
    }

    bool CircuitNet(std::size_t index, CCircuitNet &net) const{
        if(index < DNets.size()){
            net = DNets[index];
            return true;
        }
        return false;
    }

    bool CircuitNet(const TCircuitName &name, CCircuitNet &net) const{
        std::size_t NetIndex;
        if(DNameToIndex.Find(name,NetIndex)){
            net = DNets[NetIndex];
            return true;
        }
        return false;
    }

    // Adds a net. If the name already exists it is merged only when allowmerge is true.
    bool AddCircuitNet(const CCircuitNet &net, bool allowmerge){
        if(net.Name().empty()){
            return false;
        }
        std::size_t NetIndex;
        if(DNameToIndex.Find(net.Name(),NetIndex)){
            if(!allowmerge){
                return false;
            }
            auto &Existing = DNets[NetIndex];
            for(std::size_t PinIndex = 0; PinIndex < net.PinCount(); PinIndex++){
                SCircuitLocation Pin;
                if(net.PinLocation(PinIndex,Pin)){
                    Existing.AddPinLocation(Pin);   // duplicates are rejected by the net
                }
            }
            for(std::size_t TraceIndex = 0; TraceIndex < net.TraceCount(); TraceIndex++){
                CCircuitTrace Trace;
                if(net.Trace(TraceIndex,Trace)){
                    Existing.AddTrace(Trace);       // duplicates are rejected by the net
                }
            }
            return true;
        }
        DNameToIndex.Add(net.Name(),DNets.size());
        DNets.push_back(net);
        return true;
    }

    // Two nets are shorted if they use the same point (pin or elaborated trace step)
    bool GetShortedNets(std::vector<std::pair<TCircuitName,TCircuitName>> &nets) const{
        nets.clear();
        auto Shorted = CircuitShortedMatrix(DNets);
        for(std::size_t First = 0; First < DNets.size(); First++){
            for(std::size_t Second = First + 1; Second < DNets.size(); Second++){
                if(Shorted[First][Second]){
                    nets.push_back({DNets[First].Name(),DNets[Second].Name()});
                }
            }
        }
        return !nets.empty();
    }

    // A net is broken if its pins are not all connected by its traces.
    // A net with one (or no) pin and no traces does not need routing so it is not broken.
    bool GetBrokenNets(std::vector<TCircuitName> &nets) const{
        nets.clear();
        for(const auto &Net : DNets){
            if(Net.PinCount() <= 1 && Net.TraceCount() == 0){
                continue;
            }
            if(Net.IsBroken()){
                nets.push_back(Net.Name());
            }
        }
        return !nets.empty();
    }
};

CCircuitLayer::CCircuitLayer()
    : DImplementation(std::make_unique<SImplementation>()) {}

CCircuitLayer::CCircuitLayer(const CCircuitLayer &net)
    : DImplementation(std::make_unique<SImplementation>(*net.DImplementation)) {}

CCircuitLayer::CCircuitLayer(CCircuitLayer &&net) noexcept
    : DImplementation(std::move(net.DImplementation)) {}

CCircuitLayer::~CCircuitLayer() = default;

CCircuitLayer &CCircuitLayer::operator=(const CCircuitLayer &net){
    if(this != &net){
        DImplementation = std::make_unique<SImplementation>(*net.DImplementation);
    }
    return *this;
}

CCircuitLayer &CCircuitLayer::operator=(CCircuitLayer &&net) noexcept{
    if(this != &net){
        DImplementation = std::move(net.DImplementation);
    }
    return *this;
}

std::size_t CCircuitLayer::PinCount() const{
    return DImplementation->PinCount();
}

bool CCircuitLayer::PinLocation(std::size_t index, SCircuitLocation &location) const{
    return DImplementation->PinLocation(index,location);
}

bool CCircuitLayer::PinLocations(const TCircuitName &name, std::vector<SCircuitLocation> &locations) const{
    return DImplementation->PinLocations(name,locations);
}

bool CCircuitLayer::AddPin(const TCircuitName &name, const SCircuitLocation &location){
    return DImplementation->AddPin(name,location);
}

std::size_t CCircuitLayer::NetCount() const{
    return DImplementation->DNets.size();
}

bool CCircuitLayer::CircuitNet(std::size_t index, CCircuitNet &net) const{
    return DImplementation->CircuitNet(index,net);
}

bool CCircuitLayer::CircuitNet(const TCircuitName &name, CCircuitNet &net) const{
    return DImplementation->CircuitNet(name,net);
}

bool CCircuitLayer::AddCircuitNet(const CCircuitNet &net, bool allowmerge){
    return DImplementation->AddCircuitNet(net,allowmerge);
}

bool CCircuitLayer::GetShortedNets(std::vector<std::pair<TCircuitName,TCircuitName>> &nets) const{
    return DImplementation->GetShortedNets(nets);
}

bool CCircuitLayer::GetBrokenNets(std::vector<TCircuitName> &nets) const{
    return DImplementation->GetBrokenNets(nets);
}
