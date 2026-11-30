/**

    @file      double_dispatch_matrix.gtest.cpp
    @author    Khrapov
    @date      25.05.2025
    @copyright © Nick Khrapov, 2025. All right reserved.

**/
#include <common.h>

#include <qx/containers/string/string.h>
#include <qx/patterns/double_dispatch_matrix.h>

#include <numeric>

//V_EXCLUDE_PATH *.gtest.cpp

namespace
{

struct storage_string
{
    qx::string sNumber;
};

struct storage_int
{
    int nNumber = 0;
};

struct storage_vector
{
    std::vector<int> numbers;
};

int get_number(const storage_string& storage)
{
    return *storage.sNumber.to<int>();
}

int get_number(const storage_int& storage)
{
    return storage.nNumber;
}

int get_number(const storage_vector& storage)
{
    return std::accumulate(storage.numbers.begin(), storage.numbers.end(), 0);
}

template<class first_t, class second_t>
int sum(const first_t& first, const second_t& second)
{
    return get_number(first) + get_number(second);
}

template<class first_t, class second_t>
void register_sum(qx::double_dispatch_matrix<int>& matrix)
{
    matrix.register_function<first_t, second_t>(&sum<first_t, second_t>);
}

} // namespace

TEST(double_dispatch_matrix, main)
{
    qx::double_dispatch_matrix<int> matrix;
    register_sum<storage_string, storage_string>(matrix);
    register_sum<storage_string, storage_int>(matrix);
    register_sum<storage_string, storage_vector>(matrix);
    register_sum<storage_int, storage_int>(matrix);

    // the int and the vector have no function
    EXPECT_FALSE(matrix.check_matrix_completeness());
    EXPECT_FALSE(matrix.invoke(storage_int { 1 }, storage_vector { { 1 } }));

    register_sum<storage_int, storage_vector>(matrix);
    register_sum<storage_vector, storage_vector>(matrix);
    ASSERT_TRUE(matrix.check_matrix_completeness());

    const storage_string storageString10 { QXT("10") };
    const storage_int    storageInt10 { 10 };
    const storage_vector storageVector10 { { 1, 2, 3, 4 } };

    const storage_string storageString6 { QXT("6") };
    const storage_int    storageInt6 { 6 };
    const storage_vector storageVector6 { { 1, 2, 3 } };

    EXPECT_EQ(matrix.invoke(storageString10, storageString6), 16);
    EXPECT_EQ(matrix.invoke(storageString10, storageInt6), 16);
    EXPECT_EQ(matrix.invoke(storageString10, storageVector6), 16);
    EXPECT_EQ(matrix.invoke(storageInt10, storageInt6), 16);
    EXPECT_EQ(matrix.invoke(storageInt10, storageVector6), 16);
    EXPECT_EQ(matrix.invoke(storageVector10, storageVector6), 16);

    // the other order of the arguments
    EXPECT_EQ(matrix.invoke(storageVector6, storageString10), 16);

    // by the ids, as the type erased objects
    EXPECT_EQ(
        matrix.invoke(
            qx::class_id::create<storage_int>(),
            &storageInt10,
            qx::class_id::create<storage_string>(),
            &storageString6),
        16);
}
