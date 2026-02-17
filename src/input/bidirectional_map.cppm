module;
// Dependencies
// #include "glaze/glaze.hpp"
// #include "glaze/core/reflect.hpp"

// C++ standard
#include <unordered_set>
#include <set>
#include <algorithm>

export module bimap;

// Declaring a custom comparator
template<class T1, class T2>
struct CompareFirstToSecond
{
    // Operator() overloading
    bool operator()(const std::pair<T1, T2>& p1, const std::pair<T1, T2>& p2) const
    {
        // 1st element ranks higher than 2nd element
        if (p1.first == p2.first) 
        {
            return p1.second < p2.second;
        }
        else 
        {
            return p1.first < p2.first;
        }
    }
};


export template<
    class Key_T, class Value_T,
    class Key_Container = std::set<std::pair<Key_T, Value_T>, CompareFirstToSecond<Key_T, Value_T>>,
    class value_Container = std::set<std::pair<Value_T, Key_T>, CompareFirstToSecond<Value_T, Key_T>>
>class BiMap
{
public:
    class const_iterator
    {
    public:
        typedef const_iterator self_type;
        typedef std::pair<typename Key_Container::iterator, typename value_Container::iterator> value_type;
        typedef int difference_type;
        explicit const_iterator(const value_type& value) : m_data(value) { }
        const self_type& operator++() { ++this->m_data.first; ++this->m_data.second; return *this; }
        const value_type& operator*() { return this->m_data; }
        bool operator==(const self_type& rhs) { return this->m_data.first == rhs.m_data.first; }
        bool operator!=(const self_type& rhs) { return this->m_data.first != rhs.m_data.first; }
    private:
        value_type m_data;
    };
private:
    using _Tree = Key_Container;
    using _RTree = value_Container;
    using _Tree_Node = std::pair<Key_T, Value_T>;
    using _RTree_Node = std::pair<Value_T, Key_T>;
private:
    _Tree m_key_tree;
    _RTree m_value_tree;
public:
    /* Constructors */
    BiMap() = default;
    BiMap(std::initializer_list<_Tree_Node> init)
    {
        for (const auto& elem : init)
            this->insert(elem);
    }
public:
    /* Iterator functions */
    const_iterator    begin()    const { return const_iterator({ this->m_key_tree.begin(), this->m_value_tree.begin() }); }
    const_iterator    end()    const { return const_iterator({ this->m_key_tree.end(), this->m_value_tree.end() }); }
public:
    /* Helper functions */
    bool has_key(const Key_T& key) const
    {
        const auto k_itr = std::find_if(this->m_key_tree.begin(), this->m_key_tree.end(),
            [&](const _Tree_Node& p) { return key == p.first; });
        return k_itr != this->m_key_tree.end();
    }
    bool has_value(const Value_T& value) const
    {
        const auto v_itr = std::find_if(this->m_value_tree.begin(), this->m_value_tree.end(),
            [&](const _RTree_Node& p) { return value == p.first; });
        return v_itr != this->m_value_tree.end();
    }
    Value_T get_value(const Key_T& key) const
    {
        // key tree is sorted by key so it's faster to find with key
        const auto k_itr = std::find_if(this->m_key_tree.begin(), this->m_key_tree.end(),
            [&](const _Tree_Node& p) { return key == p.first; });
        return k_itr->second;
    }
    Key_T get_key(const Value_T& value) const
    {
        // value tree is sorted by value so it's faster to find with value
        const auto v_itr = std::find_if(this->m_value_tree.begin(), this->m_value_tree.end(),
            [&](const _RTree_Node& p) { return value == p.first; });
        return v_itr->second;
    }
    Value_T get_safe_value(const Key_T& key) const
    {
        // key tree is sorted by key so it's faster to find with key
        const auto k_itr = std::find_if(this->m_key_tree.begin(), this->m_key_tree.end(),
            [&](const _Tree_Node& p) { return key == p.first; });
        if (this->m_key_tree.end() == k_itr){
            return Value_T();
        }
        return k_itr->second;
    }
    Key_T get_safe_key(const Value_T& value) const
    {
        // value tree is sorted by value so it's faster to find with value
        const auto v_itr = std::find_if(this->m_value_tree.begin(), this->m_value_tree.end(),
            [&](const _RTree_Node& p) { return value == p.first; });
        if (this->m_value_tree.end() == v_itr){
            return Key_T();
        }
        return v_itr->second;
    }
    std::set<Key_T> get_keys() const
    {
        std::set<Key_T> ret{};
        for (auto const &_key_val : this->m_key_tree) {
            ret.emplace_hint(ret.end(), _key_val.first);
        }
        return ret;
    }
    std::set<Value_T> get_values() const
    {
        std::set<Value_T> ret{};
        for (auto const &_val_key : this->m_value_tree) {
            ret.emplace_hint(ret.end(), _val_key.first);
        }
        return ret;
    }
    size_t size() const
    {
        return this->m_key_tree.size() + this->m_value_tree.size();
    }
    bool empty()
    {
        return size() == 0;
    }
public:
    /* Modification functions */
    void insert(_Tree_Node&& node)
    {
        this->m_key_tree.emplace_hint(this->m_key_tree.begin(), std::move(node));
        this->m_value_tree.emplace_hint(this->m_value_tree.begin(), std::move(_RTree_Node(node.second, node.first)));
    }
    void insert(const _Tree_Node& node)
    {
        this->m_key_tree.emplace_hint(this->m_key_tree.begin(), std::move(node));
        this->m_value_tree.emplace_hint(this->m_value_tree.begin(), std::move(_RTree_Node(node.second, node.first)));
    }
    void insert(const Key_T& key, const Value_T& value)
    {
        this->m_key_tree.emplace_hint(this->m_key_tree.begin(), std::move(_Tree_Node(key, value)));
        this->m_value_tree.emplace_hint(this->m_value_tree.begin(), std::move(_RTree_Node(value, key)));
    }
    void erase_key(const Key_T& key)
    {
        const auto k_itr = std::find_if(this->m_key_tree.begin(), this->m_key_tree.end(),
            [&](const _Tree_Node& p) { return key == p.first; });
        if (k_itr != this->m_key_tree.end())
        {
            auto v_itr = std::find_if(this->m_value_tree.begin(), this->m_value_tree.end(),
                [&](const _RTree_Node& p) { return k_itr->second == p.first; });
            this->m_key_tree.erase(k_itr);
            this->m_value_tree.erase(v_itr);
        }        
    }
    void erase_value(const Value_T& value)
    {
        const auto v_itr = std::find_if(this->m_value_tree.begin(), this->m_value_tree.end(),
            [&](const _RTree_Node& p) { return value == p.first; });
        if (v_itr != this->m_value_tree.end())
        {
            auto k_itr = std::find_if(this->m_key_tree.begin(), this->m_key_tree.end(),
                [&](const _Tree_Node& p) { return v_itr->second == p.first; });
            this->m_value_tree.erase(v_itr);
            this->m_key_tree.erase(k_itr);
        }        
    }
};


// template <typename T>
// struct GlazeHash
// {
//     size_t operator()(const T& obj) const noexcept
//     {
//         size_t seed = 0;
//         glz::for_each_field(obj, [&](auto& field) {
//             using FieldType = std::decay_t<decltype(field)>;
//             size_t h = std::hash<FieldType>{}(field);
//             seed ^= h + 0x9e3779b97f4a7c15ULL + (seed<<6) + (seed>>2);
//         });
//         return seed;
//     }
// };


// export template<class Key_T, class Value_T>
// using UnorderedBiMap = BiMap<
//     Key_T, Value_T,
//     std::unordered_set<std::pair<Key_T, Value_T>, GlazeHash<std::pair<Key_T, Value_T>>>,
//     std::unordered_set<std::pair<Value_T, Key_T>, GlazeHash<std::pair<Value_T, Key_T>>>
// >;
