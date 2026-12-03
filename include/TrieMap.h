#ifndef TRIE_MAP_H
#define TRIE_MAP_H

#include <memory>
#include <string>
#include <cstddef>

// Symbol table implemented as a Ternary Search Trie (Lecture Notes 6).
// Each node stores one character of the key:
//   - DLeft   holds keys whose character is less than DChar
//   - DRight  holds keys whose character is greater than DChar
//   - DMiddle follows the next character of the key
// TKey must be a string type (used for TCircuitName).
template <typename TKey, typename TValue>
class CTrieMap{
    private:
        struct SNode{
            char DChar;
            bool DHasValue = false;
            TValue DValue{};
            std::unique_ptr<SNode> DLeft;
            std::unique_ptr<SNode> DMiddle;
            std::unique_ptr<SNode> DRight;
        };

        std::unique_ptr<SNode> DRoot;

        // Makes a deep copy of a node and all of its children
        static std::unique_ptr<SNode> CopyNode(const std::unique_ptr<SNode> &node){
            if(!node){
                return nullptr;
            }
            auto NewNode = std::make_unique<SNode>();
            NewNode->DChar = node->DChar;
            NewNode->DHasValue = node->DHasValue;
            NewNode->DValue = node->DValue;
            NewNode->DLeft = CopyNode(node->DLeft);
            NewNode->DMiddle = CopyNode(node->DMiddle);
            NewNode->DRight = CopyNode(node->DRight);
            return NewNode;
        }

        // Walks the trie following the key, returns the node of the last character or nullptr
        const SNode *FindNode(const TKey &key) const{
            if(key.empty()){
                return nullptr;
            }
            const SNode *Current = DRoot.get();
            std::size_t Index = 0;
            while(Current){
                if(key[Index] < Current->DChar){
                    Current = Current->DLeft.get();
                }
                else if(key[Index] > Current->DChar){
                    Current = Current->DRight.get();
                }
                else if(Index + 1 < key.size()){
                    Index++;
                    Current = Current->DMiddle.get();
                }
                else{
                    return Current;
                }
            }
            return nullptr;
        }

    public:
        CTrieMap() = default;

        CTrieMap(const CTrieMap &map){
            DRoot = CopyNode(map.DRoot);
        }

        CTrieMap(CTrieMap &&map) noexcept = default;

        ~CTrieMap() = default;

        CTrieMap &operator=(const CTrieMap &map){
            if(this != &map){
                DRoot = CopyNode(map.DRoot);
            }
            return *this;
        }

        CTrieMap &operator=(CTrieMap &&map) noexcept = default;

        // Gets the value of the key. Returns true if the key was found.
        bool Find(const TKey &key, TValue &value) const{
            auto Node = FindNode(key);
            if(Node && Node->DHasValue){
                value = Node->DValue;
                return true;
            }
            return false;
        }

        // Adds a new key with the value. Returns false if the key is empty or already exists.
        bool Add(const TKey &key, const TValue &value){
            if(key.empty()){
                return false;
            }
            std::unique_ptr<SNode> *Current = &DRoot;
            std::size_t Index = 0;
            while(true){
                if(!*Current){
                    *Current = std::make_unique<SNode>();
                    (*Current)->DChar = key[Index];
                }
                SNode *Node = Current->get();
                if(key[Index] < Node->DChar){
                    Current = &Node->DLeft;
                }
                else if(key[Index] > Node->DChar){
                    Current = &Node->DRight;
                }
                else if(Index + 1 < key.size()){
                    Index++;
                    Current = &Node->DMiddle;
                }
                else{
                    if(Node->DHasValue){
                        return false; // Key already exists
                    }
                    Node->DHasValue = true;
                    Node->DValue = value;
                    return true;
                }
            }
        }
};

#endif
