#include "GridGraph.h"
#include "MyImplGridGraph.h"
#include <memory>


template <typename T>
struct SGridGraphFactory;

template<>
struct SGridGraphFactory<CMyImplGridGraph> {
    static std::unique_ptr<CGraph> Create(
        TGridCoordinate width,
        TGridCoordinate height,
        const SGridConnectionPattern& pattern = {}){
        return std::make_unique<CMyImplGridGraph>(width,height,pattern);
    }
};
