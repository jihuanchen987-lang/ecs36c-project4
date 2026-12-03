#ifndef MIN_HEAP_H
#define MIN_HEAP_H

#include <vector>
#include <utility>
#include <cstddef>

// Simple binary min heap stored in a vector (Lecture Notes: priority queues / heaps).
// The project does not allow std::priority_queue or the std heap algorithms,
// so the sift up and sift down operations are written by hand.
// Entries are compared by key first, then by value.
template <typename TKey, typename TValue>
class CMinHeap{
    private:
        using TEntry = std::pair<TKey,TValue>;
        std::vector<TEntry> DEntries;

        // Returns true if entry a should be above entry b in the heap
        static bool Less(const TEntry &a, const TEntry &b){
            if(a.first < b.first){
                return true;
            }
            if(b.first < a.first){
                return false;
            }
            return a.second < b.second;
        }

        // Moves the entry at index up until its parent is smaller
        void SiftUp(std::size_t index){
            while(index > 0){
                std::size_t Parent = (index - 1) / 2;
                if(!Less(DEntries[index],DEntries[Parent])){
                    break;
                }
                std::swap(DEntries[index],DEntries[Parent]);
                index = Parent;
            }
        }

        // Moves the entry at index down until both children are larger
        void SiftDown(std::size_t index){
            std::size_t Count = DEntries.size();
            while(true){
                std::size_t Left = index * 2 + 1;
                std::size_t Right = Left + 1;
                std::size_t Smallest = index;
                if(Left < Count && Less(DEntries[Left],DEntries[Smallest])){
                    Smallest = Left;
                }
                if(Right < Count && Less(DEntries[Right],DEntries[Smallest])){
                    Smallest = Right;
                }
                if(Smallest == index){
                    break;
                }
                std::swap(DEntries[index],DEntries[Smallest]);
                index = Smallest;
            }
        }

    public:
        // Returns true if the heap has no entries
        bool Empty() const{
            return DEntries.empty();
        }

        // Adds a new key/value pair to the heap
        void Push(const TKey &key, const TValue &value){
            DEntries.push_back({key,value});
            SiftUp(DEntries.size() - 1);
        }

        // Returns the smallest entry (heap must not be empty)
        const TEntry &Top() const{
            return DEntries.front();
        }

        // Removes the smallest entry (does nothing if empty)
        void Pop(){
            if(DEntries.empty()){
                return;
            }
            DEntries.front() = DEntries.back();
            DEntries.pop_back();
            if(!DEntries.empty()){
                SiftDown(0);
            }
        }
};

#endif
