#include "CircuitUtils.h"
#include <unordered_map>
#include <iostream>
#include <fstream>
#include <string_view>
#include <algorithm>
#include <string>

std::vector<std::string> ParseCommaSeparatedLine(const std::string &str);
bool InputCommaSeparatedLine(std::ifstream &in,std::vector<std::string> &row);
void OutputCommaSeparatedRow(std::ostream &out, const std::vector<std::string_view> &row);
bool ValidHeaderValueRow(const std::string &header, const std::vector<std::string> &row);
std::unordered_map<std::string,std::size_t> HeaderToIndices(const std::vector<std::string> &row);


constexpr std::string_view HeadingCircuit = "Circuit";
constexpr std::string_view HeadingX = "X";
constexpr std::string_view HeadingY = "Y";
constexpr std::string_view HeadingTitle = "Title";
constexpr std::string_view HeadingCircuitCount = "CircuitCount";
constexpr std::string_view HeadingLayerCount = "LayerCount";
constexpr std::string_view HeadingLayer = "Layer ";
constexpr std::string_view HeadingSX = "SX";
constexpr std::string_view HeadingSY = "SY";
constexpr std::string_view HeadingDX = "DX";
constexpr std::string_view HeadingDY = "DY";

bool CCircuitUtils::LoadNetlist(const std::string &filename, CCircuitNetlist &netlist){
    std::ifstream NetlistFile(filename);
    if(NetlistFile.good()){
        std::vector<std::string> Row;
        if(!InputCommaSeparatedLine(NetlistFile,Row)){
            return false;
        }
        auto ColumnMapping = HeaderToIndices(Row);
        if(!ColumnMapping.contains(std::string(HeadingCircuit)) || !ColumnMapping.contains(std::string(HeadingX)) || !ColumnMapping.contains(std::string(HeadingY))){
            std::cerr<<" Not all headings found!!! "<<std::endl;
            return false;
        }
        int CircuitIndex = ColumnMapping[std::string(HeadingCircuit)];
        int XIndex = ColumnMapping[std::string(HeadingX)];
        int YIndex = ColumnMapping[std::string(HeadingY)] ;
        int MaxIndex = std::max(CircuitIndex,std::max(XIndex,YIndex));
        while(NetlistFile.good() && !NetlistFile.eof()){
            if(InputCommaSeparatedLine(NetlistFile,Row)){
                if(MaxIndex < (int)Row.size()){
                    auto X = std::stoul(Row[XIndex]);
                    auto Y = std::stoul(Row[YIndex]);
                    netlist.AddPin(Row[CircuitIndex],{X,Y});
                }
                else{
                    std::cout<<"IN "<<__FILE__<<" @ "<<__LINE__<<" "<<Row.size()<<std::endl;
                }
            }
        }
        return true;
    }
    return false;
}

void OutputRow(const std::vector<std::string> &row){
    for(auto &Col : row){
        std::cout<<Col<<" ";
    }
    std::cout<<std::endl;
}

bool CCircuitUtils::LoadBoard(const std::string &filename, CCircuitBoard &board){
    std::ifstream BoardFile(filename);
    if(BoardFile.good()){
        std::vector<CCircuitLayer> Layers;
        std::vector<std::string> Row;
        if(!InputCommaSeparatedLine(BoardFile,Row)){
            return false;
        }
        if(!ValidHeaderValueRow(std::string(HeadingCircuitCount),Row)){
            return false;
        }
        auto CircuitCount = std::stoul(Row[1]);
        // Input netlist
        CCircuitNetlist Netlist;
        for(std::size_t CircuitIndex = 0; CircuitIndex < CircuitCount; CircuitIndex++){
            // Input Circuit
            if(!InputCommaSeparatedLine(BoardFile,Row)){
                return false;
            }
            if(Row.size() < 2){
                OutputRow(Row);
                return false;
            }
            std::string CircuitName = Row[0];
            auto PinCount = std::stoull(Row[1]);
            if(!InputCommaSeparatedLine(BoardFile,Row)){
                return false;
            }
            auto ColumnMapping = HeaderToIndices(Row);
            if(!ColumnMapping.contains(std::string(HeadingX)) || !ColumnMapping.contains(std::string(HeadingY))){
                std::cerr<<" Not all headings found!!! "<<std::endl;
                return false;
            }
            int XIndex = ColumnMapping[std::string(HeadingX)];
            int YIndex = ColumnMapping[std::string(HeadingY)];
            std::size_t MaxIndex = std::max(XIndex,YIndex);
            for(std::size_t PinIndex = 0; PinIndex < PinCount; PinIndex++){
                if(!InputCommaSeparatedLine(BoardFile,Row)){
                    return false;
                }
                if(MaxIndex >= Row.size()){
                    return false;
                }
                if(!Netlist.AddPin(CircuitName,{std::stoul(Row[XIndex]),std::stoul(Row[YIndex])})){
                    return false;
                }
            }
        }
        if(!InputCommaSeparatedLine(BoardFile,Row)){
            return false;
        }
        if(!ValidHeaderValueRow(std::string(HeadingLayerCount),Row)){
            return false;
        }
        auto LayerCount = std::stoul(Row[1]);
        for(std::size_t LayerIndex = 0; LayerIndex < LayerCount; LayerIndex++){
            CCircuitLayer Layer;
            if(!InputCommaSeparatedLine(BoardFile,Row)){
                return false;
            }
            if(!ValidHeaderValueRow(std::string(HeadingLayer)+std::to_string(LayerIndex),Row)){
                return false;
            }
            auto NetCount = std::stoul(Row[1]);
            for(std::size_t NetIndex = 0; NetIndex < NetCount; NetIndex++){
                CCircuitNet Net;
                if(!InputCommaSeparatedLine(BoardFile,Row)){
                    return false;
                }
                if(Row.size() < 2){
                    return false;
                }
                Net.Name(Row[0]);
                CCircuitNetlist::TCircuitID CircuitID;
                if(!Netlist.CircuitNameToIndex(Net.Name(),CircuitID)){
                    return false;
                }
                for(std::size_t PinIndex = 0; PinIndex < Netlist.PinCount(CircuitID); PinIndex++){
                    SCircuitLocation PinLocation;
                    if(!Netlist.PinLocation(CircuitID,PinIndex,PinLocation)){
                        return false;
                    }
                    Net.AddPinLocation(PinLocation);
                }
                auto TraceCount = std::stoul(Row[1]);
                for(std::size_t TraceIndex = 0; TraceIndex < TraceCount; TraceIndex++){
                    CCircuitTrace Trace;
                    Trace.Name(Net.Name());
                    if(!InputCommaSeparatedLine(BoardFile,Row)){
                        return false;
                    }
                    if(!ValidHeaderValueRow(Net.Name() + " " + std::to_string(TraceIndex),Row)){
                        return false;
                    }
                    auto EdgeCount = std::stoul(Row[1]);
                    if(!InputCommaSeparatedLine(BoardFile,Row)){
                        return false;
                    }
                    auto ColumnMapping = HeaderToIndices(Row);
                    if(!ColumnMapping.contains(std::string(HeadingSX)) || !ColumnMapping.contains(std::string(HeadingSY)) || !ColumnMapping.contains(std::string(HeadingDX)) || !ColumnMapping.contains(std::string(HeadingDY))){
                        std::cerr<<" Not all headings found!!! "<<std::endl;
                        return false;
                    }
                    int SXIndex = ColumnMapping[std::string(HeadingSX)];
                    int SYIndex = ColumnMapping[std::string(HeadingSY)];
                    int DXIndex = ColumnMapping[std::string(HeadingDX)];
                    int DYIndex = ColumnMapping[std::string(HeadingDY)];
                    std::size_t MaxIndex = std::max(std::max(SXIndex,SYIndex),std::max(DXIndex,DYIndex));
                    for(std::size_t EdgeIndex = 0; EdgeIndex < EdgeCount; EdgeIndex++){
                        SCircuitTraceEdge Edge;
                        if(!InputCommaSeparatedLine(BoardFile,Row)){
                            return false;
                        }
                        if(Row.size() <= MaxIndex){
                            return false;
                        }
                        Edge.DSource.DX = std::stoul(Row[SXIndex]);
                        Edge.DSource.DY = std::stoul(Row[SYIndex]);
                        Edge.DDestination.DX = std::stoul(Row[DXIndex]);
                        Edge.DDestination.DY = std::stoul(Row[DYIndex]);
                        Trace.AddEdge(Edge);
                    }
                    Net.AddTrace(Trace);
                }
                Layer.AddCircuitNet(Net);
            }
            Layers.push_back(Layer);
        }
        board = CCircuitBoard::CreateBoardFromNetlistAndLayers(Netlist,Layers);
        return true;
    }
    return false;
}

bool CCircuitUtils::SaveNetlist(const std::string &filename, CCircuitNetlist &netlist){
    std::ofstream OutFile(filename);
    OutputCommaSeparatedRow(OutFile,{HeadingCircuit,HeadingX,HeadingY});
    for(std::size_t CircuitIndex = 0; CircuitIndex < netlist.CircuitCount(); CircuitIndex++){
        std::string CircuitName;
        if(netlist.CircuitName(CircuitIndex,CircuitName)){
            auto PinCount = netlist.PinCount(CircuitIndex);
            for(std::size_t PinIndex = 0; PinIndex < PinCount; PinIndex++){
                SCircuitLocation PinLocation;
                if(netlist.PinLocation(CircuitIndex,PinIndex,PinLocation)){
                    OutputCommaSeparatedRow(OutFile,{CircuitName,std::to_string(PinLocation.DX),std::to_string(PinLocation.DY)});
                }
                else{
                    return false;
                }
            }
        }
        else{
            return false;
        }
    }
    return true;
}

bool CCircuitUtils::SaveBoard(const std::string &filename, CCircuitBoard &board){
    std::ofstream OutFile(filename);
    auto &Netlist = board.Netlist();
    OutputCommaSeparatedRow(OutFile,{HeadingCircuitCount,std::to_string(Netlist.CircuitCount())});
    // Output netlist
    for(std::size_t CircuitIndex = 0; CircuitIndex < Netlist.CircuitCount(); CircuitIndex++){
        std::string CircuitName;
        if(Netlist.CircuitName(CircuitIndex,CircuitName)){
            auto PinCount = Netlist.PinCount(CircuitIndex);
            OutputCommaSeparatedRow(OutFile,{CircuitName,std::to_string(PinCount)});
            OutputCommaSeparatedRow(OutFile,{HeadingX,HeadingY});
            for(std::size_t PinIndex = 0; PinIndex < PinCount; PinIndex++){
                SCircuitLocation PinLocation;
                if(Netlist.PinLocation(CircuitIndex,PinIndex,PinLocation)){
                    OutputCommaSeparatedRow(OutFile,{std::to_string(PinLocation.DX),std::to_string(PinLocation.DY)});
                }
                else{
                    return false;
                }
            }
        }
        else{
            return false;
        }
    }
    // Output Layers
    OutputCommaSeparatedRow(OutFile,{HeadingLayerCount,std::to_string(board.LayerCount())});
    for(std::size_t LayerIndex = 0; LayerIndex < board.LayerCount(); LayerIndex++){
        CCircuitLayer Layer;
        if(board.Layer(LayerIndex,Layer)){
            // Output Layer
            OutputCommaSeparatedRow(OutFile,{std::string(HeadingLayer)+std::to_string(LayerIndex), std::to_string(Layer.NetCount())});
            for(std::size_t NetIndex = 0; NetIndex < Layer.NetCount(); NetIndex++){
                CCircuitNet Net;
                if(Layer.CircuitNet(NetIndex,Net)){
                    // Output Net
                    OutputCommaSeparatedRow(OutFile,{Net.Name(), std::to_string(Net.TraceCount())});
                    for(std::size_t TraceIndex = 0; TraceIndex < Net.TraceCount(); TraceIndex++){
                        CCircuitTrace Trace;
                        if(Net.Trace(TraceIndex,Trace)){
                            // Output Trace
                            OutputCommaSeparatedRow(OutFile,{Net.Name() + " " + std::to_string(TraceIndex), std::to_string(Trace.EdgeCount())});
                            OutputCommaSeparatedRow(OutFile,{HeadingSX,HeadingSY,HeadingDX,HeadingDY});
                            for(std::size_t EdgeIndex = 0; EdgeIndex < Trace.EdgeCount(); EdgeIndex++){
                                SCircuitTraceEdge Edge;
                                if(Trace.Edge(EdgeIndex,Edge)){
                                    OutputCommaSeparatedRow(OutFile,{std::to_string(Edge.DSource.DX),std::to_string(Edge.DSource.DY),
                                                          std::to_string(Edge.DDestination.DX),std::to_string(Edge.DDestination.DY)});
                                }
                                else{
                                    return false;
                                }
                            }
                        }
                        else{
                            return false;
                        }
                    }
                }
                else{
                    return false;
                }
            }
        }
        else{
            return false;
        }
    }
    return true;
}

std::vector<std::string> ParseCommaSeparatedLine(const std::string &str){
    std::size_t Start = 0;
    std::vector<std::string> ReturnStrings;
    while(Start < str.length()){
        auto Next = str.find(',',Start);
        if(Next == std::string::npos){
            ReturnStrings.push_back(StringStrip(str.substr(Start)));
            break;
        }
        else{
            ReturnStrings.push_back(StringStrip(str.substr(Start,Next-Start)));
            Start = Next + 1;
        }
    }
    return ReturnStrings;
}

bool InputCommaSeparatedLine(std::ifstream &in,std::vector<std::string> &row){
    std::string InputLine;
    std::getline(in,InputLine);
    if(!in.good() && !in.eof()){
        return false;
    }
    row = ParseCommaSeparatedLine(InputLine);
    return true;
}

void OutputCommaSeparatedRow(std::ostream &out, const std::vector<std::string_view> &row){
    bool First = true;
    for(auto &Column : row){
        if(!First){
            out<<",";
        }
        out<<Column;
        First = false;
    }
    out<<std::endl;
}

bool ValidHeaderValueRow(const std::string &header, const std::vector<std::string> &row){
    return (row.size() > 1)&&(row[0] == header);
}

std::unordered_map<std::string,std::size_t> HeaderToIndices(const std::vector<std::string> &row){
    std::unordered_map<std::string,std::size_t> Mapping;
    for(std::size_t Index = 0; Index < row.size(); Index++){
        Mapping[row[Index]] = Index;
    }
    return Mapping;
}

// from https://stackoverflow.com/questions/216823/whats-the-best-way-to-trim-stdstring
// trim from start (in place)
static inline void StringLTrim(std::string &str) {
    str.erase(str.begin(), std::find_if(str.begin(), str.end(), [](int ch) {
        return !std::isspace(ch);
    }));
}

// trim from end (in place)
static inline void StringRTrim(std::string &str) {
    str.erase(std::find_if(str.rbegin(), str.rend(), [](int ch) {
        return !std::isspace(ch);
    }).base(), str.end());
}

std::string StringLStrip(const std::string &str) noexcept{
    std::string ReturnStr = str;
    StringLTrim(ReturnStr);
    return ReturnStr;
}

std::string StringRStrip(const std::string &str) noexcept{
    std::string ReturnStr = str;
    StringRTrim(ReturnStr);
    return ReturnStr;
}

std::string StringStrip(const std::string &str) noexcept{
    std::string ReturnStr = str;
    StringLTrim(ReturnStr);
    StringRTrim(ReturnStr);
    return ReturnStr;
}



std::string StringReplace(const std::string &str, const std::string &old, const std::string &rep) noexcept{
    auto OldLen = old.length();
    auto NextReplacement = str.find(old);
    decltype(NextReplacement) Anchor = 0;
    std::string ReturnString;
    ReturnString = str.substr(Anchor,NextReplacement);
    while(NextReplacement != std::string::npos){
        ReturnString += rep;
        Anchor = NextReplacement + OldLen;
        NextReplacement = str.find(old, Anchor);
        ReturnString += str.substr(Anchor,NextReplacement-Anchor);
    }
    return ReturnString;
}

std::string StringReplace(const std::string &str, const std::unordered_map<std::string,std::string> &context){
    std::string ReturnString = str;
    for(auto &KeyValue : context){
        ReturnString = StringReplace(ReturnString,KeyValue.first,KeyValue.second);
    }
    return ReturnString;
}

std::string StringUpper(const std::string &str) noexcept{
    std::string ReturnString;
    for(const auto &Char : str){
        ReturnString += toupper(Char);
    }
    return ReturnString;
}

std::string StringLower(const std::string &str) noexcept{
    std::string ReturnString;
    for(const auto &Char : str){
        ReturnString += tolower(Char);
    }
    return ReturnString;
}