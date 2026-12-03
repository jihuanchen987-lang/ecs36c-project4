#include "CircuitNetlist.h"
#include <iostream>
#include "TrieMap.h"
#include <vector>
#include <cstdint>




struct CCircuitNetlist::SImplementation{
    struct SCircuit{
        TCircuitName DName;
        std::vector<SCircuitLocation> DLocations;
    };

    CTrieMap<TCircuitName, std::size_t> DNameToIndex;
    std::vector<SCircuit> DCircuits;

    std::size_t CircuitCount() const{
        return DCircuits.size();
    }

    std::size_t PinCount(TCircuitID circuit) const{
        if(circuit < DCircuits.size()){
            return DCircuits[circuit].DLocations.size();
        }
        return 0;
    }
    
    bool CircuitName(TCircuitID circuit, TCircuitName &name) const{
        if(circuit < DCircuits.size()){
            name = DCircuits[circuit].DName;
            return true;
        }
        return false;
    }
    
    bool CircuitNameToIndex(const TCircuitName &name, TCircuitID &circuit) const{
        return DNameToIndex.Find(name,circuit);
    }

    bool PinLocation(TCircuitID circuit, TPinID pin, SCircuitLocation &location) const{
        location.DX = 0;
        location.DY = 0;
        if(circuit < DCircuits.size()){
            if(pin < DCircuits[circuit].DLocations.size()){
                location = DCircuits[circuit].DLocations[pin];
                return true;
            }
        }
        return false;
    }
    
    bool AddPin(TCircuitName circuit, const SCircuitLocation &location){
        std::size_t CircuitIndex;
        if(circuit.empty()){
            return false;
        }
        if(!DNameToIndex.Find(circuit,CircuitIndex)){
            CircuitIndex = DCircuits.size();
            if(!DNameToIndex.Add(circuit,CircuitIndex)){
                return false;
            }    
            DCircuits.push_back({circuit,{}});
        }
        for(auto Location : DCircuits[CircuitIndex].DLocations){
            if(Location == location){
                return false;
            }
        }
        DCircuits[CircuitIndex].DLocations.push_back(location);
        return true;
    }
};

CCircuitNetlist::CCircuitNetlist(){
    DImplementation = std::make_unique<SImplementation>();
}
 
CCircuitNetlist::CCircuitNetlist(const CCircuitNetlist &net){
    DImplementation = std::make_unique<SImplementation>();
    *DImplementation = *net.DImplementation;
}

CCircuitNetlist::CCircuitNetlist(CCircuitNetlist &&net) noexcept = default;

CCircuitNetlist::~CCircuitNetlist(){

}

CCircuitNetlist &CCircuitNetlist::operator=(const CCircuitNetlist &net){
    if(this != &net){
        *DImplementation = *net.DImplementation;
    }
    return *this;
}

CCircuitNetlist &CCircuitNetlist::operator=(CCircuitNetlist &&net) noexcept = default;


std::size_t CCircuitNetlist::CircuitCount() const{
    return DImplementation->CircuitCount();
}

std::size_t CCircuitNetlist::PinCount(TCircuitID circuit) const{
    return DImplementation->PinCount(circuit);
}

bool CCircuitNetlist::CircuitName(TCircuitID circuit, TCircuitName &name) const{
    return DImplementation->CircuitName(circuit,name);
}

bool CCircuitNetlist::CircuitNameToIndex(const TCircuitName &name, TCircuitID &circuit) const{
    return DImplementation->CircuitNameToIndex(name,circuit);
}

bool CCircuitNetlist::PinLocation(TCircuitID circuit, TPinID pin, SCircuitLocation &location) const{
    return DImplementation->PinLocation(circuit,pin,location);
}

bool CCircuitNetlist::AddPin(TCircuitName circuit, const SCircuitLocation &location){
    return DImplementation->AddPin(circuit,location);
}
