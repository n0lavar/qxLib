/**

    @file      addressable_priority_queue.gtest.cpp
    @author    Khrapov
    @date      30.11.2026
    @copyright © Nick Khrapov, 2026. All right reserved.

**/
#include <common.h>

#include <qx/containers/addressable_priority_queue.h>

#include <algorithm>
#include <array>
#include <functional>
#include <memory>
#include <random>
#include <set>
#include <vector>

namespace
{

// Orders in reverse when m_bReverse is set
class switchable_less
{
public:
    constexpr switchable_less(bool bReverse) noexcept : m_bReverse(bReverse)
    {
    }

    constexpr bool operator()(int nLeft, int nRight) const noexcept
    {
        return m_bReverse ? nRight < nLeft : nLeft < nRight;
    }

    constexpr bool reversed() const noexcept
    {
        return m_bReverse;
    }

private:
    bool m_bReverse = false;
};

struct pointee_less
{
    constexpr bool operator()(const std::unique_ptr<int>& pLeft, const std::unique_ptr<int>& pRight) const noexcept
    {
        return *pLeft < *pRight;
    }
};

template<class T, class compare_t>
constexpr std::vector<T> pop_all(qx::addressable_priority_queue<T, compare_t>& queue)
{
    std::vector<T> popped;
    while (!queue.empty())
    {
        popped.push_back(queue.top());
        queue.pop();
    }
    return popped;
}

template<class T, class compare_t>
constexpr std::vector<T> sorted_elements(const qx::addressable_priority_queue<T, compare_t>& queue)
{
    std::vector<T> elements(queue.begin(), queue.end());
    std::ranges::sort(elements);
    return elements;
}

constexpr std::array<int, 12> k_Values { 5, 1, 9, 3, 9, 7, 1, 0, -4, 12, 5, 5 };

} // namespace

static_assert(std::bidirectional_iterator<qx::addressable_priority_queue<int>::const_iterator>);
static_assert(
    std::is_same_v<qx::addressable_priority_queue<int>::iterator, qx::addressable_priority_queue<int>::const_iterator>);
static_assert(std::is_same_v<qx::addressable_priority_queue<int>::value_compare, std::less<int>>);

namespace
{

constexpr bool addressable_priority_queue_construction()
{
    qx::addressable_priority_queue<int> queue;
    if (!queue.empty() || queue.size() != 0 || queue.begin() != queue.end() || queue.cbegin() != queue.cend()
        || queue.contains(qx::slot_map_key {}))
    {
        return false;
    }

    qx::addressable_priority_queue<int, switchable_less> reversed(switchable_less(true));
    return reversed.empty() && reversed.value_comp().reversed();
}

} // namespace

TEST(addressable_priority_queue, Construction)
{
    static_assert(addressable_priority_queue_construction());
    EXPECT_TRUE(addressable_priority_queue_construction());
}

namespace
{

constexpr bool addressable_priority_queue_value_comp()
{
    qx::addressable_priority_queue<int>                  queue;
    qx::addressable_priority_queue<int, switchable_less> direct(switchable_less(false));
    qx::addressable_priority_queue<int, switchable_less> reversed(switchable_less(true));

    return queue.value_comp()(1, 2) && !queue.value_comp()(2, 1) && !direct.value_comp().reversed()
           && reversed.value_comp().reversed() && reversed.value_comp()(2, 1);
}

} // namespace

TEST(addressable_priority_queue, ValueComp)
{
    static_assert(addressable_priority_queue_value_comp());
    EXPECT_TRUE(addressable_priority_queue_value_comp());
}

namespace
{

constexpr bool addressable_priority_queue_push()
{
    qx::addressable_priority_queue<int> queue;

    const int              nCopied = 2;
    const qx::slot_map_key key1    = queue.push(nCopied);
    if (!key1 || queue.size() != 1 || queue.top() != 2 || queue.top_key() != key1)
        return false;

    const qx::slot_map_key key2 = queue.push(1);
    if (key2 == key1 || queue.size() != 2 || queue.top() != 2 || queue.top_key() != key1)
        return false;

    const qx::slot_map_key key3 = queue.push(3);
    if (queue.size() != 3 || queue.top() != 3 || queue.top_key() != key3)
        return false;

    return queue[key1] == 2 && queue[key2] == 1 && queue[key3] == 3;
}

} // namespace

TEST(addressable_priority_queue, Push)
{
    static_assert(addressable_priority_queue_push());
    EXPECT_TRUE(addressable_priority_queue_push());
}

namespace
{

constexpr bool addressable_priority_queue_emplace()
{
    qx::addressable_priority_queue<int> queue;

    const qx::slot_map_key key1 = queue.emplace(3);
    const qx::slot_map_key key2 = queue.emplace();
    return queue.size() == 2 && queue[key1] == 3 && queue[key2] == 0 && queue.top_key() == key1;
}

} // namespace

TEST(addressable_priority_queue, Emplace)
{
    static_assert(addressable_priority_queue_emplace());
    EXPECT_TRUE(addressable_priority_queue_emplace());
}

namespace
{

constexpr bool addressable_priority_queue_pop()
{
    qx::addressable_priority_queue<int> queue;
    queue.push(1);
    queue.pop();
    if (!queue.empty() || queue.begin() != queue.end())
        return false;

    // Inverse operation
    queue.push(2);
    queue.push(1);
    const qx::slot_map_key key3 = queue.push(3);
    queue.pop();
    return queue.size() == 2 && !queue.contains(key3) && queue.top() == 2
           && sorted_elements(queue) == std::vector<int> { 1, 2 };
}

} // namespace

TEST(addressable_priority_queue, Pop)
{
    static_assert(addressable_priority_queue_pop());
    EXPECT_TRUE(addressable_priority_queue_pop());
}

namespace
{

constexpr bool addressable_priority_queue_order()
{
    std::vector<int> expected(k_Values.begin(), k_Values.end());

    qx::addressable_priority_queue<int> maxQueue;
    for (const int nValue : k_Values)
        maxQueue.push(nValue);
    std::ranges::sort(expected, std::greater<int>());
    if (maxQueue.top() != 12 || pop_all(maxQueue) != expected)
        return false;

    qx::addressable_priority_queue<int, std::greater<int>> minQueue;
    for (const int nValue : k_Values)
        minQueue.push(nValue);
    std::ranges::sort(expected);
    if (minQueue.top() != -4 || pop_all(minQueue) != expected)
        return false;

    qx::addressable_priority_queue<int, switchable_less> reversedQueue(switchable_less(true));
    for (const int nValue : k_Values)
        reversedQueue.push(nValue);
    if (pop_all(reversedQueue) != expected)
        return false;

    // Equal elements only
    qx::addressable_priority_queue<int> equalQueue;
    for (int i = 0; i < 5; ++i)
        equalQueue.push(7);
    return pop_all(equalQueue) == std::vector<int>(5, 7);
}

} // namespace

TEST(addressable_priority_queue, Order)
{
    static_assert(addressable_priority_queue_order());
    EXPECT_TRUE(addressable_priority_queue_order());
}

namespace
{

constexpr bool addressable_priority_queue_erase()
{
    qx::addressable_priority_queue<int> queue;
    if (queue.erase(qx::slot_map_key {}))
        return false;

    std::vector<qx::slot_map_key> keys;
    for (const int nValue : { 10, 20, 30, 40, 50 })
        keys.push_back(queue.push(nValue));

    // Top element
    if (!queue.erase(queue.top_key()) || queue.size() != 4 || queue.contains(keys[4]) || queue.top() != 40
        || queue.top_key() != keys[3])
    {
        return false;
    }

    // Non-top element
    if (!queue.erase(keys[1]) || queue.size() != 3 || queue.contains(keys[1]))
        return false;

    // Stale and null keys
    if (queue.erase(keys[1]) || queue.erase(keys[4]) || queue.erase(qx::slot_map_key {}) || queue.size() != 3)
        return false;

    return queue[keys[0]] == 10 && queue[keys[2]] == 30 && queue[keys[3]] == 40
           && pop_all(queue) == std::vector<int> { 40, 30, 10 };
}

} // namespace

TEST(addressable_priority_queue, Erase)
{
    static_assert(addressable_priority_queue_erase());
    EXPECT_TRUE(addressable_priority_queue_erase());
}

namespace
{

constexpr bool addressable_priority_queue_extract()
{
    qx::addressable_priority_queue<int> queue;
    if (queue.extract(qx::slot_map_key {}))
        return false;

    const qx::slot_map_key key1 = queue.push(1);
    const qx::slot_map_key key2 = queue.push(2);
    const qx::slot_map_key key3 = queue.push(3);

    std::optional<int> optValue = queue.extract(key2);
    if (!optValue || *optValue != 2 || queue.size() != 2 || queue.contains(key2) || queue.top_key() != key3)
        return false;

    // Stale key
    if (queue.extract(key2) || queue.size() != 2)
        return false;

    // Inverse operation
    const qx::slot_map_key key4 = queue.push(std::move(*optValue));
    return queue.size() == 3 && queue[key4] == 2 && queue[key1] == 1 && pop_all(queue) == std::vector<int> { 3, 2, 1 };
}

} // namespace

TEST(addressable_priority_queue, Extract)
{
    static_assert(addressable_priority_queue_extract());
    EXPECT_TRUE(addressable_priority_queue_extract());
}

namespace
{

constexpr bool addressable_priority_queue_find_contains()
{
    qx::addressable_priority_queue<int> queue;
    if (queue.find(qx::slot_map_key {}) != queue.end())
        return false;

    const qx::slot_map_key key1 = queue.push(1);
    const qx::slot_map_key key2 = queue.push(2);
    if (!queue.contains(key1) || !queue.contains(key2) || queue.contains(qx::slot_map_key {}))
        return false;

    auto it = queue.find(key1);
    if (it == queue.end() || *it != 1 || it.key() != key1 || queue.find(qx::slot_map_key {}) != queue.end())
        return false;

    // Stale keys after pop and erase
    queue.pop();
    if (queue.contains(key2) || queue.find(key2) != queue.end() || !queue.erase(key1))
        return false;

    return !queue.contains(key1) && queue.find(key1) == queue.end() && queue.empty();
}

} // namespace

TEST(addressable_priority_queue, FindContains)
{
    static_assert(addressable_priority_queue_find_contains());
    EXPECT_TRUE(addressable_priority_queue_find_contains());
}

namespace
{

constexpr bool addressable_priority_queue_operator_square_brackets()
{
    qx::addressable_priority_queue<int> queue;
    const qx::slot_map_key              key1 = queue.push(1);
    const qx::slot_map_key              key2 = queue.push(2);

    return queue[key1] == 1 && queue[key2] == 2 && &queue[key1] == &*queue.find(key1);
}

} // namespace

TEST(addressable_priority_queue, OperatorSquareBrackets)
{
    static_assert(addressable_priority_queue_operator_square_brackets());
    EXPECT_TRUE(addressable_priority_queue_operator_square_brackets());
}

namespace
{

constexpr bool addressable_priority_queue_modify()
{
    qx::addressable_priority_queue<int> queue;
    std::vector<qx::slot_map_key>       keys;
    for (const int nValue : { 10, 20, 30, 40, 50 })
        keys.push_back(queue.push(nValue));

    // Increase the priority of a middle element
    const bool bIncreased = queue.modify(
        keys[2],
        [](int& nValue)
        {
            nValue = 100;
        });
    if (!bIncreased || queue[keys[2]] != 100 || queue.top() != 100 || queue.top_key() != keys[2])
        return false;

    // Decrease the priority of the top element
    const bool bDecreasedTop = queue.modify(
        keys[2],
        [](int& nValue)
        {
            nValue = 15;
        });
    if (!bDecreasedTop || queue.top() != 50 || queue.top_key() != keys[4])
        return false;

    // Decrease the priority of a middle element below all others
    const bool bDecreasedMiddle = queue.modify(
        keys[3],
        [](int& nValue)
        {
            nValue = -1;
        });
    if (!bDecreasedMiddle || queue.top_key() != keys[4])
        return false;

    // The value doesn't change
    const bool bUnchanged = queue.modify(
        keys[0],
        [](int&)
        {
        });
    if (!bUnchanged || queue.size() != 5 || pop_all(queue) != std::vector<int> { 50, 20, 15, 10, -1 })
        return false;

    // Stale and null keys
    bool       bCalled  = false;
    const auto modifier = [&bCalled](int&)
    {
        bCalled = true;
    };
    return !queue.modify(keys[0], modifier) && !queue.modify(qx::slot_map_key {}, modifier) && !bCalled;
}

} // namespace

TEST(addressable_priority_queue, Modify)
{
    static_assert(addressable_priority_queue_modify());
    EXPECT_TRUE(addressable_priority_queue_modify());
}

namespace
{

constexpr bool addressable_priority_queue_keys_stability()
{
    // The index of a key is the initial value of its element
    qx::addressable_priority_queue<int> queue;
    std::vector<qx::slot_map_key>       keys;
    for (int i = 0; i < 20; ++i)
        keys.push_back(queue.push(i));

    // Pop the greatest elements 19 and 18
    queue.pop();
    queue.pop();

    const bool bErased   = queue.erase(keys[5]);
    const bool bModified = queue.modify(
        keys[3],
        [](int& nValue)
        {
            nValue = 103;
        });
    if (!bErased || !bModified)
        return false;

    for (int i = 20; i < 30; ++i)
        keys.push_back(queue.push(i));

    const bool bModifiedNew = queue.modify(
        keys[25],
        [](int& nValue)
        {
            nValue = -25;
        });
    if (!bModifiedNew)
        return false;

    for (size_t i = 0; i < keys.size(); ++i)
    {
        const int  nValue   = static_cast<int>(i);
        const bool bRemoved = nValue == 18 || nValue == 19 || nValue == 5;
        if (queue.contains(keys[i]) == bRemoved)
            return false;

        const int nExpected = nValue == 3 ? 103 : nValue == 25 ? -25 : nValue;
        if (!bRemoved && queue[keys[i]] != nExpected)
            return false;
    }

    return true;
}

} // namespace

TEST(addressable_priority_queue, KeysStability)
{
    static_assert(addressable_priority_queue_keys_stability());
    EXPECT_TRUE(addressable_priority_queue_keys_stability());
}

namespace
{

constexpr bool addressable_priority_queue_iterators()
{
    qx::addressable_priority_queue<int> queue;
    for (const int nValue : k_Values)
        queue.push(nValue);

    std::vector<int> expected(k_Values.begin(), k_Values.end());
    std::ranges::sort(expected);
    if (sorted_elements(queue) != expected
        || static_cast<size_t>(std::distance(queue.cbegin(), queue.cend())) != queue.size())
    {
        return false;
    }

    // The key of an iterator finds the same element
    for (auto it = queue.begin(); it != queue.end(); ++it)
        if (!it.key() || queue.find(it.key()) != it || &queue[it.key()] != &*it)
            return false;

    // Backward iteration
    const std::vector<int> forward(queue.begin(), queue.end());
    std::vector<int>       backward;
    for (auto it = queue.end(); it != queue.begin();)
        backward.push_back(*--it);
    std::ranges::reverse(backward);
    if (backward != forward)
        return false;

    auto it  = queue.begin();
    auto it2 = it;
    return it2++ == it && it2-- == std::next(it) && it2 == it;
}

} // namespace

TEST(addressable_priority_queue, Iterators)
{
    static_assert(addressable_priority_queue_iterators());
    EXPECT_TRUE(addressable_priority_queue_iterators());
}

namespace
{

constexpr bool addressable_priority_queue_clear()
{
    qx::addressable_priority_queue<int> queue;
    queue.clear();
    if (!queue.empty())
        return false;

    std::vector<qx::slot_map_key> keys;
    for (const int nValue : k_Values)
        keys.push_back(queue.push(nValue));

    queue.clear();
    if (!queue.empty() || queue.size() != 0 || queue.begin() != queue.end())
        return false;

    for (const qx::slot_map_key key : keys)
        if (queue.contains(key))
            return false;

    // Old keys stay invalid after new insertions, which may reuse the storage
    for (const int nValue : k_Values)
        queue.push(nValue);

    for (const qx::slot_map_key key : keys)
        if (queue.contains(key))
            return false;

    return queue.size() == k_Values.size() && queue.top() == 12;
}

} // namespace

TEST(addressable_priority_queue, Clear)
{
    static_assert(addressable_priority_queue_clear());
    EXPECT_TRUE(addressable_priority_queue_clear());
}

namespace
{

constexpr bool addressable_priority_queue_reserve()
{
    qx::addressable_priority_queue<int> queue;
    queue.reserve(100);
    if (!queue.empty())
        return false;

    const qx::slot_map_key key = queue.push(1);
    queue.reserve(0);
    return queue.size() == 1 && queue[key] == 1;
}

} // namespace

TEST(addressable_priority_queue, Reserve)
{
    static_assert(addressable_priority_queue_reserve());
    EXPECT_TRUE(addressable_priority_queue_reserve());
}

namespace
{

constexpr bool addressable_priority_queue_swap()
{
    qx::addressable_priority_queue<int, switchable_less> queue1(switchable_less(false));
    const qx::slot_map_key                               key1 = queue1.push(1);
    queue1.push(5);

    qx::addressable_priority_queue<int, switchable_less> queue2(switchable_less(true));
    const qx::slot_map_key                               key2 = queue2.push(2);
    queue2.push(3);
    queue2.push(4);

    queue1.swap(queue2);
    if (queue1.size() != 3 || queue2.size() != 2 || !queue1.value_comp().reversed() || queue2.value_comp().reversed()
        || queue1.top() != 2 || queue2.top() != 5 || queue1[key2] != 2 || queue2[key1] != 1)
    {
        return false;
    }

    swap(queue1, queue2);
    return queue1.size() == 2 && queue2.size() == 3 && !queue1.value_comp().reversed()
           && pop_all(queue1) == std::vector<int> { 5, 1 } && pop_all(queue2) == std::vector<int> { 2, 3, 4 };
}

} // namespace

TEST(addressable_priority_queue, Swap)
{
    static_assert(addressable_priority_queue_swap());
    EXPECT_TRUE(addressable_priority_queue_swap());
}

namespace
{

constexpr bool addressable_priority_queue_move_only()
{
    qx::addressable_priority_queue<std::unique_ptr<int>, pointee_less> queue;

    const qx::slot_map_key key1 = queue.push(std::make_unique<int>(1));
    queue.push(std::make_unique<int>(3));
    queue.emplace(new int(2));
    if (queue.size() != 3 || *queue.top() != 3)
        return false;

    std::optional<std::unique_ptr<int>> optValue = queue.extract(key1);
    if (!optValue || !*optValue || **optValue != 1)
        return false;

    queue.pop();
    if (queue.size() != 1 || *queue.top() != 2)
        return false;

    queue.pop();
    return queue.empty();
}

} // namespace

TEST(addressable_priority_queue, MoveOnly)
{
    static_assert(addressable_priority_queue_move_only());
    EXPECT_TRUE(addressable_priority_queue_move_only());
}

TEST(addressable_priority_queue, RandomOperations)
{
    qx::addressable_priority_queue<int> queue;
    std::multiset<int>                  reference;
    std::vector<qx::slot_map_key>       keys;

    std::mt19937 generator(12345);
    auto         random = [&generator](int nMax)
    {
        return static_cast<int>(generator() % static_cast<unsigned>(nMax + 1));
    };

    for (int i = 0; i < 2000; ++i)
    {
        const int nOperation = keys.empty() ? 0 : random(3);
        if (nOperation == 0)
        {
            const int nValue = random(50);
            keys.push_back(queue.push(nValue));
            reference.insert(nValue);
        }
        else if (nOperation == 3)
        {
            const qx::slot_map_key topKey = queue.top_key();
            EXPECT_EQ(queue.top(), *reference.rbegin());
            reference.erase(std::prev(reference.end()));
            queue.pop();
            std::erase(keys, topKey);
        }
        else
        {
            const size_t           nIndex = static_cast<size_t>(random(static_cast<int>(keys.size()) - 1));
            const qx::slot_map_key key    = keys[nIndex];
            reference.erase(reference.find(queue[key]));

            if (nOperation == 1)
            {
                EXPECT_TRUE(queue.erase(key));
                keys.erase(keys.begin() + static_cast<std::ptrdiff_t>(nIndex));
            }
            else
            {
                const int nNewValue = random(50);
                EXPECT_TRUE(queue.modify(
                    key,
                    [nNewValue](int& nValue)
                    {
                        nValue = nNewValue;
                    }));
                reference.insert(nNewValue);
            }
        }

        ASSERT_EQ(queue.size(), reference.size());
        if (!queue.empty())
            ASSERT_EQ(queue.top(), *reference.rbegin());
    }

    std::vector<int> expected(reference.rbegin(), reference.rend());
    EXPECT_EQ(pop_all(queue), expected);
}
