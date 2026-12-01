/**

    @file      slot_map.gtest.cpp
    @author    Khrapov
    @date      30.11.2026
    @copyright © Nick Khrapov, 2026. All right reserved.

**/
#include <common.h>

#include <qx/containers/slot_map.h>

#include <algorithm>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <vector>

namespace
{

template<class T>
constexpr std::vector<T> sorted_elements(const qx::slot_map<T>& map)
{
    std::vector<T> elements(map.begin(), map.end());
    std::ranges::sort(elements);
    return elements;
}

struct point
{
    constexpr point() noexcept = default;

    constexpr point(int nInitX, int nInitY) noexcept : nX(nInitX), nY(nInitY)
    {
    }

    constexpr bool operator==(const point&) const noexcept = default;

    int nX = 0;
    int nY = 0;
};

struct throwing_on_demand
{
    throwing_on_demand(int nInitValue, bool bThrow = false) : nValue(nInitValue)
    {
        if (bThrow)
            throw std::runtime_error("construction failed");
    }

    int nValue = 0;
};

} // namespace

static_assert(std::bidirectional_iterator<qx::slot_map<int>::iterator>);
static_assert(std::bidirectional_iterator<qx::slot_map<int>::const_iterator>);
static_assert(std::is_convertible_v<qx::slot_map<int>::iterator, qx::slot_map<int>::const_iterator>);
static_assert(!std::is_convertible_v<qx::slot_map<int>::const_iterator, qx::slot_map<int>::iterator>);
static_assert(!std::is_copy_constructible_v<qx::slot_map<std::unique_ptr<int>>>);
static_assert(!std::is_copy_assignable_v<qx::slot_map<std::unique_ptr<int>>>);
static_assert(std::is_nothrow_move_constructible_v<qx::slot_map<std::unique_ptr<int>>>);

namespace
{

constexpr bool slot_map_keys()
{
    const qx::slot_map_key nullKey;
    const bool             bNullKeyValid = !nullKey && nullKey == qx::slot_map_key {};

    qx::slot_map<int>             map;
    std::vector<qx::slot_map_key> keys;
    const int                     nCount = 32;
    for (int i = 0; i < nCount; ++i)
    {
        const qx::slot_map_key key = map.insert(i);
        if (!key || key == nullKey)
            return false;

        // Every new key differs from the issued ones
        for (const qx::slot_map_key issuedKey : keys)
            if (issuedKey == key)
                return false;

        keys.push_back(key);
    }

    const qx::slot_map_key keyCopy = keys[0];
    if (keyCopy != keys[0] || keys[0] == keys[1])
        return false;

    // An erased element's key stays non-null and distinct from the keys issued after it
    const qx::slot_map_key erasedKey = keys[0];
    if (!map.erase(erasedKey) || !erasedKey)
        return false;

    const qx::slot_map_key newKey = map.insert(-1);
    for (const qx::slot_map_key key : keys)
        if (key == newKey)
            return false;

    return bNullKeyValid;
}

} // namespace

TEST(slot_map, Key)
{
    static_assert(slot_map_keys());
    EXPECT_TRUE(slot_map_keys());
}

TEST(slot_map, KeyHash)
{
    qx::slot_map<int>                    map;
    std::unordered_set<qx::slot_map_key> keys;
    const size_t                         nCount = 100;
    for (size_t i = 0; i < nCount; ++i)
        keys.insert(map.insert(static_cast<int>(i)));

    EXPECT_EQ(keys.size(), nCount);

    const qx::slot_map_key key = map.insert(-1);
    EXPECT_EQ(std::hash<qx::slot_map_key>()(key), std::hash<qx::slot_map_key>()(key));
    EXPECT_FALSE(keys.contains(key));
}

namespace
{

constexpr bool slot_map_construction()
{
    qx::slot_map<int>        map;
    const qx::slot_map<int>& constMap = map;

    return map.empty() && map.size() == 0 && map.begin() == map.end() && map.cbegin() == map.cend()
           && constMap.begin() == constMap.end() && !map.contains(qx::slot_map_key {})
           && map.find(qx::slot_map_key {}) == map.end();
}

} // namespace

TEST(slot_map, Construction)
{
    static_assert(slot_map_construction());
    EXPECT_TRUE(slot_map_construction());
}

namespace
{

constexpr bool slot_map_size()
{
    qx::slot_map<int> map;
    const size_t      nReserved = 50;
    map.reserve(nReserved);
    if (map.max_size() == 0 || map.capacity() < nReserved || !map.empty() || map.size() != 0)
        return false;

    const qx::slot_map_key key1 = map.insert(1);
    map.insert(2);
    if (map.size() != 2 || map.empty() || map.capacity() < map.size() || map.size() > map.max_size())
        return false;

    map.erase(key1);
    if (map.size() != 1)
        return false;

    // Reserving less than the capacity doesn't shrink it
    const size_t nCapacity = map.capacity();
    map.reserve(1);
    return map.capacity() == nCapacity && map.size() == 1;
}

} // namespace

TEST(slot_map, Size)
{
    static_assert(slot_map_size());
    EXPECT_TRUE(slot_map_size());
}

namespace
{

constexpr bool slot_map_insert()
{
    qx::slot_map<int> map;

    const int              nCopied = 1;
    const qx::slot_map_key key1    = map.insert(nCopied);
    if (!key1 || map.size() != 1 || map[key1] != 1)
        return false;

    int                    nMoved = 2;
    const qx::slot_map_key key2   = map.insert(std::move(nMoved));
    if (!key2 || key2 == key1 || map.size() != 2 || map[key2] != 2 || map[key1] != 1)
        return false;

    const qx::slot_map_key key3 = map.insert(int {});
    if (key3 == key1 || key3 == key2 || map[key3] != 0 || map.size() != 3)
        return false;

    // Inverse operation
    return map.erase(key3) && map.size() == 2 && sorted_elements(map) == std::vector<int> { 1, 2 };
}

} // namespace

TEST(slot_map, Insert)
{
    static_assert(slot_map_insert());
    EXPECT_TRUE(slot_map_insert());
}

namespace
{

constexpr bool slot_map_emplace()
{
    qx::slot_map<point> map;

    const qx::slot_map_key key1 = map.emplace(1, 2);
    const qx::slot_map_key key2 = map.emplace();
    return map.size() == 2 && map[key1] == point(1, 2) && map[key2] == point();
}

} // namespace

TEST(slot_map, Emplace)
{
    static_assert(slot_map_emplace());
    EXPECT_TRUE(slot_map_emplace());
}

namespace
{

constexpr bool slot_map_emplace_self_reference()
{
    // The arguments may refer to elements of the container, including while it grows
    const int nValue = 7;

    qx::slot_map<int>             map;
    std::vector<qx::slot_map_key> keys { map.insert(nValue) };
    for (size_t i = 0; i < 100; ++i)
        keys.push_back(map.emplace(map[keys.back()]));

    if (map.size() != keys.size())
        return false;

    for (const qx::slot_map_key key : keys)
        if (map[key] != nValue)
            return false;

    const qx::slot_map_key keyAppended = map.emplace(map[keys.front()] + 1);
    return map[keyAppended] == nValue + 1;
}

} // namespace

TEST(slot_map, EmplaceSelfReference)
{
    static_assert(slot_map_emplace_self_reference());
    EXPECT_TRUE(slot_map_emplace_self_reference());
}

namespace
{

constexpr bool slot_map_emplace_self_reference_string()
{
    // A non-trivially copyable argument may refer to an element while the container grows,
    // a read of the freed storage is a compile error in a constant expression
    const std::string sLong(100, 'x');

    qx::slot_map<std::string> map;
    const qx::slot_map_key    key = map.insert(sLong);
    while (map.size() < map.capacity())
        map.insert(std::string());

    const qx::slot_map_key keyCopied = map.emplace(map[key]);
    if (map[keyCopied] != sLong || map[key] != sLong)
        return false;

    const qx::slot_map_key keyAppended = map.emplace(map[key] + "y");
    return map[keyAppended] == sLong + "y";
}

} // namespace

TEST(slot_map, EmplaceSelfReferenceString)
{
    static_assert(slot_map_emplace_self_reference_string());
    EXPECT_TRUE(slot_map_emplace_self_reference_string());
}

TEST(slot_map, EmplaceThrowing)
{
    qx::slot_map<throwing_on_demand> map;

    const qx::slot_map_key key1 = map.emplace(1);
    const qx::slot_map_key key2 = map.emplace(2);

    EXPECT_THROW(map.emplace(3, true), std::runtime_error);
    EXPECT_EQ(map.size(), 2);
    EXPECT_EQ(map[key1].nValue, 1);
    EXPECT_EQ(map[key2].nValue, 2);

    const qx::slot_map_key key3 = map.emplace(3);
    EXPECT_EQ(map.size(), 3);
    EXPECT_EQ(map[key3].nValue, 3);
    EXPECT_NE(key3, key1);
    EXPECT_NE(key3, key2);
}

namespace
{

constexpr bool slot_map_erase_by_key()
{
    qx::slot_map<int> map;
    if (map.erase(qx::slot_map_key {}))
        return false;

    const qx::slot_map_key key1 = map.insert(1);
    const qx::slot_map_key key2 = map.insert(2);
    const qx::slot_map_key key3 = map.insert(3);

    if (!map.erase(key2) || map.size() != 2 || map.contains(key2) || map[key1] != 1 || map[key3] != 3
        || sorted_elements(map) != std::vector<int> { 1, 3 })
    {
        return false;
    }

    // Stale and null keys
    if (map.erase(key2) || map.erase(qx::slot_map_key {}) || map.size() != 2)
        return false;

    // The new element may reuse the storage of the erased one
    const qx::slot_map_key key4 = map.insert(4);
    if (key4 == key2 || map.contains(key2) || map.find(key2) != map.end() || map[key4] != 4)
        return false;

    return map.erase(key1) && map.erase(key3) && map.erase(key4) && map.empty() && map.begin() == map.end();
}

} // namespace

TEST(slot_map, EraseByKey)
{
    static_assert(slot_map_erase_by_key());
    EXPECT_TRUE(slot_map_erase_by_key());
}

namespace
{

constexpr bool slot_map_erase_by_iterator()
{
    qx::slot_map<int> map;
    for (int i = 0; i < 10; ++i)
        map.insert(i);

    // Erasing during iteration visits all remaining elements
    std::vector<int> visited;
    for (auto it = map.begin(); it != map.end();)
    {
        visited.push_back(*it);
        if (*it % 2 == 0)
            it = map.erase(it);
        else
            ++it;
    }

    std::ranges::sort(visited);
    if (visited != std::vector<int> { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 } || map.size() != 5
        || sorted_elements(map) != std::vector<int> { 1, 3, 5, 7, 9 })
    {
        return false;
    }

    // Erasing the only element returns end()
    qx::slot_map<int>      single;
    const qx::slot_map_key key = single.insert(1);
    if (single.erase(single.cbegin()) != single.end() || !single.empty() || single.contains(key))
        return false;

    // Erasing everything through the returned iterators
    for (auto it = map.begin(); it != map.end();)
        it = map.erase(it);

    return map.empty() && map.begin() == map.end();
}

} // namespace

TEST(slot_map, EraseByIterator)
{
    static_assert(slot_map_erase_by_iterator());
    EXPECT_TRUE(slot_map_erase_by_iterator());
}

namespace
{

constexpr bool slot_map_extract()
{
    qx::slot_map<int> map;
    if (map.extract(qx::slot_map_key {}))
        return false;

    const qx::slot_map_key key1 = map.insert(1);
    const qx::slot_map_key key2 = map.insert(2);

    std::optional<int> optValue = map.extract(key1);
    if (!optValue || *optValue != 1 || map.size() != 1 || map.contains(key1) || map[key2] != 2)
        return false;

    // Stale key
    if (map.extract(key1) || map.size() != 1)
        return false;

    // Inverse operation
    const qx::slot_map_key key3 = map.insert(std::move(*optValue));
    return map.size() == 2 && map[key3] == 1 && !map.contains(key1);
}

} // namespace

TEST(slot_map, Extract)
{
    static_assert(slot_map_extract());
    EXPECT_TRUE(slot_map_extract());
}

namespace
{

constexpr bool slot_map_find_contains()
{
    qx::slot_map<int>        map;
    const qx::slot_map<int>& constMap = map;

    const qx::slot_map_key key1 = map.insert(10);
    const qx::slot_map_key key2 = map.insert(20);
    if (!map.contains(key1) || !map.contains(key2) || map.contains(qx::slot_map_key {}))
        return false;

    auto it1 = map.find(key1);
    if (it1 == map.end() || *it1 != 10 || it1.key() != key1)
        return false;

    auto constIt2 = constMap.find(key2);
    if (constIt2 == constMap.end() || *constIt2 != 20 || constIt2.key() != key2)
        return false;

    if (map.find(qx::slot_map_key {}) != map.end() || constMap.find(qx::slot_map_key {}) != constMap.end())
        return false;

    // A stale key after new insertions, which may reuse its storage
    map.erase(key2);
    const qx::slot_map_key key3     = map.insert(30);
    auto                   constIt3 = constMap.find(key3);
    return !map.contains(key2) && map.find(key2) == map.end() && constMap.find(key2) == constMap.end()
           && constMap.contains(key3) && constIt3 != constMap.end() && *constIt3 == 30 && constIt3.key() == key3;
}

} // namespace

TEST(slot_map, FindContains)
{
    static_assert(slot_map_find_contains());
    EXPECT_TRUE(slot_map_find_contains());
}

namespace
{

constexpr bool slot_map_stale_keys()
{
    qx::slot_map<int> map;

    const qx::slot_map_key erasedKey    = map.insert(1);
    const qx::slot_map_key extractedKey = map.insert(2);
    if (!map.erase(erasedKey) || !map.extract(extractedKey))
        return false;

    // New elements may reuse the storage
    std::vector<qx::slot_map_key> newKeys;
    for (int i = 0; i < 20; ++i)
    {
        newKeys.push_back(map.insert(100 + i));

        if (map.contains(erasedKey) || map.contains(extractedKey) || map.find(erasedKey) != map.end()
            || map.find(extractedKey) != map.end())
        {
            return false;
        }
    }

    if (map.erase(erasedKey) || map.extract(extractedKey) || map.size() != newKeys.size())
        return false;

    for (size_t i = 0; i < newKeys.size(); ++i)
        if (map[newKeys[i]] != 100 + static_cast<int>(i))
            return false;

    // Repeated erasures and insertions, which may reuse the same storage
    qx::slot_map_key key = map.insert(0);
    for (int i = 1; i < 100; ++i)
    {
        const qx::slot_map_key oldKey = key;
        if (!map.erase(oldKey))
            return false;

        key = map.insert(i);
        if (map.contains(oldKey) || key == oldKey || map[key] != i)
            return false;
    }

    return true;
}

} // namespace

TEST(slot_map, StaleKeys)
{
    static_assert(slot_map_stale_keys());
    EXPECT_TRUE(slot_map_stale_keys());
}

namespace
{

constexpr bool slot_map_clear()
{
    qx::slot_map<int>             map;
    std::vector<qx::slot_map_key> keys;
    for (int i = 0; i < 10; ++i)
        keys.push_back(map.insert(i));

    const size_t nCapacity = map.capacity();
    map.clear();
    if (!map.empty() || map.size() != 0 || map.begin() != map.end() || map.capacity() != nCapacity)
        return false;

    for (const qx::slot_map_key key : keys)
        if (map.contains(key))
            return false;

    // Old keys stay invalid after new insertions, which may reuse the storage
    qx::slot_map_key lastKey;
    for (int i = 0; i < 10; ++i)
        lastKey = map.insert(i);

    for (const qx::slot_map_key key : keys)
        if (map.contains(key) || map.erase(key))
            return false;

    if (map.size() != 10 || map[lastKey] != 9)
        return false;

    qx::slot_map<int> empty;
    empty.clear();
    return empty.empty();
}

} // namespace

TEST(slot_map, Clear)
{
    static_assert(slot_map_clear());
    EXPECT_TRUE(slot_map_clear());
}

namespace
{

constexpr bool slot_map_operator_square_brackets()
{
    qx::slot_map<int>        map;
    const qx::slot_map<int>& constMap = map;

    const qx::slot_map_key key1 = map.insert(1);
    const qx::slot_map_key key2 = map.insert(2);
    if (map[key1] != 1 || constMap[key2] != 2)
        return false;

    map[key1] = 10;
    return constMap[key1] == 10 && constMap[key2] == 2;
}

} // namespace

TEST(slot_map, OperatorSquareBrackets)
{
    static_assert(slot_map_operator_square_brackets());
    EXPECT_TRUE(slot_map_operator_square_brackets());
}

namespace
{

constexpr bool slot_map_iterators()
{
    qx::slot_map<int>             map;
    std::vector<qx::slot_map_key> keys;
    for (int i = 0; i < 10; ++i)
        keys.push_back(map.insert(i));
    map.erase(keys[0]);
    map.erase(keys[5]);
    map.erase(keys[9]);

    // Forward iteration visits exactly the elements
    if (sorted_elements(map) != std::vector<int> { 1, 2, 3, 4, 6, 7, 8 }
        || static_cast<size_t>(std::distance(map.begin(), map.end())) != map.size()
        || static_cast<size_t>(std::distance(map.cbegin(), map.cend())) != map.size())
    {
        return false;
    }

    // Backward iteration visits the same elements in the reverse order
    const std::vector<int> forward(map.begin(), map.end());
    std::vector<int>       backward;
    for (auto it = map.end(); it != map.begin();)
    {
        --it;
        if (map.find(it.key()) != it)
            return false;

        backward.push_back(*it);
    }

    std::ranges::reverse(backward);
    if (backward != forward)
        return false;

    // The key of an iterator finds the same element
    for (auto it = map.begin(); it != map.end(); ++it)
        if (!it.key() || map.find(it.key()) != it || &map[it.key()] != &*it)
            return false;

    // Copying, post increment and post decrement
    auto it  = map.begin();
    auto it2 = it;
    if (it2 != it || it2++ != it || it2 == it || it2-- != std::next(it) || it2 != it || it.operator->() != &*it)
        return false;

    // Mutable to constant conversion
    qx::slot_map<int>::const_iterator constIt = it;
    if (constIt != map.cbegin() || constIt.key() != it.key() || &*constIt != &*it)
        return false;

    // Modification through an iterator
    const int nIncrement = 100;
    for (int& nValue : map)
        nValue += nIncrement;
    if (map[keys[1]] != 1 + nIncrement || map[keys[4]] != 4 + nIncrement || map[keys[8]] != 8 + nIncrement)
        return false;

    const int nAssigned = -2;
    *map.find(keys[2])  = nAssigned;
    if (map[keys[2]] != nAssigned)
        return false;

    // Constant container
    const qx::slot_map<int>& constMap = map;
    return static_cast<size_t>(std::distance(constMap.begin(), constMap.end())) == map.size();
}

} // namespace

TEST(slot_map, Iterators)
{
    static_assert(slot_map_iterators());
    EXPECT_TRUE(slot_map_iterators());
}

namespace
{

constexpr bool slot_map_copy()
{
    qx::slot_map<int>      source;
    const qx::slot_map_key key1 = source.insert(1);
    const qx::slot_map_key key2 = source.insert(2);

    qx::slot_map<int> copy(source);
    if (copy.size() != 2 || copy[key1] != 1 || copy[key2] != 2)
        return false;

    copy[key1] = 10;
    if (copy[key1] != 10 || source[key1] != 1 || !copy.erase(key2) || !source.contains(key2))
        return false;

    qx::slot_map<int> assigned;
    assigned.insert(5);
    assigned = source;
    if (assigned.size() != 2 || assigned[key1] != 1 || assigned[key2] != 2
        || sorted_elements(assigned) != sorted_elements(source) || source.size() != 2)
    {
        return false;
    }

    // Stale keys stay stale in a copy
    const qx::slot_map_key erasedKey = source.insert(3);
    source.erase(erasedKey);
    qx::slot_map<int> copy2(source);
    return !copy2.contains(erasedKey);
}

} // namespace

TEST(slot_map, Copy)
{
    static_assert(slot_map_copy());
    EXPECT_TRUE(slot_map_copy());
}

namespace
{

constexpr bool slot_map_move()
{
    qx::slot_map<int>      source;
    const qx::slot_map_key key1 = source.insert(1);
    const qx::slot_map_key key2 = source.insert(2);

    qx::slot_map<int> moved(std::move(source));
    if (moved.size() != 2 || moved[key1] != 1 || moved[key2] != 2)
        return false;

    // The moved-from container is reusable
    source.clear();
    if (!source.empty())
        return false;

    const qx::slot_map_key key3 = source.insert(3);
    if (source.size() != 1 || source[key3] != 3)
        return false;

    qx::slot_map<int> assigned;
    assigned.insert(5);
    assigned = std::move(moved);
    if (assigned.size() != 2 || assigned[key1] != 1 || assigned[key2] != 2)
        return false;

    moved.clear();
    if (!moved.empty())
        return false;

    const qx::slot_map_key key4 = moved.insert(4);
    return moved[key4] == 4;
}

} // namespace

TEST(slot_map, Move)
{
    static_assert(slot_map_move());
    EXPECT_TRUE(slot_map_move());
}

namespace
{

constexpr bool slot_map_move_only()
{
    qx::slot_map<std::unique_ptr<int>> map;

    const qx::slot_map_key key1 = map.insert(std::make_unique<int>(1));
    const qx::slot_map_key key2 = map.emplace(std::make_unique<int>(2));
    const qx::slot_map_key key3 = map.emplace(new int(3));
    if (map.size() != 3 || *map[key1] != 1 || *map[key2] != 2 || *map[key3] != 3)
        return false;

    std::optional<std::unique_ptr<int>> optValue = map.extract(key2);
    if (!optValue || !*optValue || **optValue != 2)
        return false;

    if (!map.erase(key1) || map.size() != 1)
        return false;

    qx::slot_map<std::unique_ptr<int>> moved(std::move(map));
    return *moved[key3] == 3;
}

} // namespace

TEST(slot_map, MoveOnly)
{
    static_assert(slot_map_move_only());
    EXPECT_TRUE(slot_map_move_only());
}

namespace
{

constexpr bool slot_map_swap()
{
    qx::slot_map<int>      map1;
    const qx::slot_map_key key1 = map1.insert(1);

    qx::slot_map<int>      map2;
    const qx::slot_map_key key2 = map2.insert(2);
    map2.insert(3);

    map1.swap(map2);
    if (map1.size() != 2 || map2.size() != 1 || sorted_elements(map1) != std::vector<int> { 2, 3 }
        || sorted_elements(map2) != std::vector<int> { 1 } || map1[key2] != 2 || map2[key1] != 1)
    {
        return false;
    }

    swap(map1, map2);
    if (sorted_elements(map1) != std::vector<int> { 1 } || sorted_elements(map2) != std::vector<int> { 2, 3 }
        || map1[key1] != 1 || map2[key2] != 2)
    {
        return false;
    }

    qx::slot_map<int> empty;
    map1.swap(empty);
    return map1.empty() && empty.size() == 1;
}

} // namespace

TEST(slot_map, Swap)
{
    static_assert(slot_map_swap());
    EXPECT_TRUE(slot_map_swap());
}
