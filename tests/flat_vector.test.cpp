#define PROBLEM "https://onlinejudge.u-aizu.ac.jp/problems/ITP1_1_A"

#include "libraries/data_structure/FlatVector.hpp"
using namespace std;

static void check_bits(const BitVector& bits, const vector<bool>& expected) {
    assert(bits.size() == expected.size());
    size_t count = 0, first = expected.size();
    for (size_t i = 0; i < expected.size(); ++i) {
        assert(bits[i] == expected[i]);
        count += expected[i];
        if (expected[i] && first == expected.size()) first = i;
    }
    assert(bits.count() == count);
    assert(bits.any() == (count != 0));
    assert(bits.none() == (count == 0));
    assert(bits.all() == (count == expected.size()));
    assert(bits.find_first() == first);
    vector<size_t> found;
    for (size_t i = bits.find_first(); i < bits.size(); i = bits.find_next(i)) found.push_back(i);
    assert(found.size() == count);
    for (size_t i : found) assert(expected[i]);
    assert(bits.find_next(bits.size()) == bits.size());
    if (bits.size() % 64) assert((bits.words().back() >> (bits.size() % 64)) == 0);
    assert(size_t(bits.end() - bits.begin()) == bits.size());
}

static void test_bits() {
    mt19937_64 rng(714285);
    for (size_t n : {0, 1, 2, 31, 63, 64, 65, 127, 128, 129, 257}) {
        vector<bool> a(n), b(n);
        for (size_t i = 0; i < n; ++i) { a[i] = rng() & 1; b[i] = rng() & 1; }
        BitVector x(a), y(b);
        check_bits(x, a);
        for (int op = 0; op < 4; ++op) {
            BitVector z = op == 0 ? x | y : op == 1 ? x & y : op == 2 ? x ^ y : ~x;
            vector<bool> expected(n);
            for (size_t i = 0; i < n; ++i)
                expected[i] = op == 0 ? a[i] || b[i] : op == 1 ? a[i] && b[i] : op == 2 ? a[i] != b[i] : !a[i];
            check_bits(z, expected);
        }
        for (size_t shift : {size_t(0), size_t(1), size_t(63), size_t(64), size_t(65), n, n + 1}) {
            vector<bool> left(n), right(n);
            for (size_t i = 0; i < n; ++i) {
                left[i] = shift <= i && a[i - shift];
                right[i] = shift < n - i && a[i + shift];
            }
            check_bits(x << shift, left); check_bits(x >> shift, right);
        }
        auto sorted = x; sort(sorted.begin(), sorted.end());
        auto expected = a; sort(expected.begin(), expected.end()); check_bits(sorted, expected);
        reverse(sorted.begin(), sorted.end()); reverse(expected.begin(), expected.end()); check_bits(sorted, expected);
        BitVector copied = x;
        if (n) { copied[0] = !a[0]; assert(x[0] == a[0]); }
        BitVector moved = std::move(copied);
        assert(copied.empty()); copied.push_back(true); check_bits(copied, {true});
        check_bits(x, a);
    }
    BitVector bits;
    vector<bool> expected;
    for (int step = 0; step < 3000; ++step) {
        int op = rng() % 6;
        if (op < 2) { bool value = rng() & 1; bits.push_back(value); expected.push_back(value); }
        else if (op == 2) { size_t n = rng() % 300; bool value = rng() & 1; bits.resize(n, value); expected.resize(n, value); }
        else if (op == 3 && !bits.empty()) { size_t i = rng() % bits.size(); bits[i].flip(); expected[i] = !expected[i]; }
        else if (op == 4 && !bits.empty()) { size_t i = rng() % bits.size(), j = rng() % bits.size(); bits[i] = bits[j]; expected[i] = expected[j]; }
        else if (op == 5) { bits.flip(); for (size_t i = 0; i < expected.size(); ++i) expected[i] = !expected[i]; }
        check_bits(bits, expected);
    }
    bool threw = false;
    try { bits |= BitVector(bits.size() + 1); } catch (const invalid_argument&) { threw = true; }
    assert(threw);
}

static void test_bit_views() {
    mt19937 rng(120001);
    for (size_t offset : {0, 1, 17, 63, 64, 65}) for (size_t n : {0, 1, 63, 64, 65, 127, 130}) {
        BitVector a(400), b(400);
        vector<bool> expected(400);
        for (size_t i = 0; i < 400; ++i) a[i] = expected[i] = rng() & 1, b[i] = rng() & 1;
        auto view = a.view(offset, n);
        auto other = as_const(b).view(11, n);
        view = other;
        for (size_t i = 0; i < n; ++i) expected[offset + i] = b[11 + i];
        check_bits(a, expected);
        view.flip();
        for (size_t i = 0; i < n; ++i) expected[offset + i] = !expected[offset + i];
        check_bits(a, expected);
        view |= other;
        for (size_t i = 0; i < n; ++i) expected[offset + i] = expected[offset + i] || b[11 + i];
        check_bits(a, expected);
        view ^= other;
        for (size_t i = 0; i < n; ++i) expected[offset + i] = expected[offset + i] != b[11 + i];
        check_bits(a, expected);
        view &= other;
        for (size_t i = 0; i < n; ++i) expected[offset + i] = expected[offset + i] && b[11 + i];
        check_bits(a, expected);
        view.fill(true);
        for (size_t i = 0; i < n; ++i) expected[offset + i] = true;
        assert(view.count() == n && view.all()); check_bits(a, expected);
        view.fill(false);
        for (size_t i = 0; i < n; ++i) expected[offset + i] = false;
        check_bits(a, expected);
    }
    for (size_t from : {0, 7, 63}) for (size_t to : {0, 3, 64}) for (int op = 0; op < 4; ++op) {
        BitVector bits(300);
        vector<bool> initial(300), expected;
        for (size_t i = 0; i < 300; ++i) bits[i] = initial[i] = rng() & 1;
        expected = initial;
        auto a = bits.view(to, 150), b = bits.view(from, 150);
        if (op == 0) a = b;
        if (op == 1) a |= b;
        if (op == 2) a &= b;
        if (op == 3) a ^= b;
        for (size_t i = 0; i < 150; ++i) expected[to + i] = op == 0 ? initial[from + i] :
            op == 1 ? initial[to + i] || initial[from + i] : op == 2 ? initial[to + i] && initial[from + i] : initial[to + i] != initial[from + i];
        check_bits(bits, expected);
    }
}

static void test_flat_numeric() {
    FlatVector<vector<int>> a(4, vector<int>(5, -7));
    static_assert(decltype(a)::rank == 2);
    static_assert(is_same_v<decltype(a[0][0]), int&>);
    static_assert(is_same_v<decltype(as_const(a)[0][0]), const int&>);
    assert(a.size() == 4 && a[0].size() == 5 && a.total_size() == 20);
    iota(a.flat().begin(), a.flat().end(), 0);
    for (int i = 0; i < 4; ++i) for (int j = 0; j < 5; ++j) {
        assert(a[i][j] == i * 5 + j && a(i, j) == i * 5 + j);
        assert(&a[i][j] == a.data() + i * 5 + j);
    }
    a[0] = a[1]; assert(a[0][3] == 8);
    a[2] = as_const(a)[1]; assert(a[2][3] == 8);
    a[3] = vector<int>{1,2,3,4,5};
    auto row = a[3]; row[0] = 99; assert(a[3][0] == 99);
    vector<int> row_copy = a[3]; row_copy[0] = 0; assert(a[3][0] == 99);
    a.push_back(a[3]); assert(a.size() == 5 && a[4][0] == 99);
    a.resize(7, vector<int>(5, 42)); assert(a[6][4] == 42);
    a.pop_back(); assert(a.size() == 6);
    a.resize(7); assert(a[6][4] == 0);
    a[1].fill(10);
    for (auto&& r : a) for (auto& x : r) ++x;
    assert(a[1][2] == 11);
    reverse(a.begin(), a.end()); assert(a[5][2] == 11);
    sort(a.begin(), a.end(), [](const auto& x, const auto& y) { return x[0] < y[0]; });
    for (size_t i = 1; i < a.size(); ++i) assert(a[i - 1][0] <= a[i][0]);
    auto copy = flatten_vector(a.to_nested());
    assert(copy.to_nested() == a.to_nested());
    copy[0][0] = -999; assert(a[0][0] != -999);
    auto moved = std::move(copy); assert(copy.empty()); copy.push_back(vector<int>(2, 7)); assert(copy[0][1] == 7);
    FlatVector<int> one{3, 1, 2}; sort(one.begin(), one.end()); assert(one[0] == 1);
    auto moved_one = std::move(one); one.push_back(8); assert(one[0] == 8);
    FlatVector<FlatVector<int>> aliases(2, FlatVector<int>(3, 8)); assert(aliases[1][2] == 8);
    FlatVector<vector<vector<string>>> text(2, vector<vector<string>>(3, vector<string>(4, "abc")));
    text[1][2][3] += "d"; assert(text(1, 2, 3) == "abcd");
    FlatVector<int, 4> four({2,3,4,5}, -2); four[1][2][3][4] = 17; assert(four(1,2,3,4) == 17);
}

static void test_flat_random() {
    mt19937 rng(234728);
    for (int trial = 0; trial < 100; ++trial) {
        int h = 1 + rng() % 8, w = 1 + rng() % 80, d = 1 + rng() % 5;
        FlatVector<int, 3> a({d,h,w}, -1);
        vector<vector<vector<int>>> expected(d, vector<vector<int>>(h, vector<int>(w, -1)));
        FlatVector<vector<vector<bool>>> bits(d, vector<vector<bool>>(h, vector<bool>(w)));
        vector<vector<vector<bool>>> binary(d, vector<vector<bool>>(h, vector<bool>(w)));
        for (int step = 0; step < 300; ++step) {
            int z = rng() % d, x = rng() % h, y = rng() % w;
            int value = int(rng() % 200) - 100;
            a[z][x][y] = value; expected[z][x][y] = value;
            bits[z][x][y] = value & 1; binary[z][x][y] = value & 1;
            if (step % 9 == 0) {
                int z2 = rng() % d, x2 = rng() % h;
                bits[z][x] |= as_const(bits)[z2][x2];
                for (int i = 0; i < w; ++i) binary[z][x][i] = binary[z][x][i] || binary[z2][x2][i];
            }
        }
        assert(a.to_nested() == expected);
        assert(bits.to_nested() == binary);
        size_t count = 0;
        for (const auto& plane : binary) for (const auto& row : plane) for (bool bit : row) count += bit;
        assert(bits.count() == count);
        assert(bits.flat().words().size() == (bits.total_size() + 63) / 64);
        auto copied = flatten_vector(binary); assert(copied.to_nested() == binary);
        auto b = bits;
        b[0] ^= b[0]; assert(b[0].none());
        b[0].fill(true); assert(b[0].count() == size_t(h * w));
        if (d > 1) { b[0] = b[1]; assert(b[0].to_nested() == b[1].to_nested()); }
        auto reversed = bits.to_nested(); reverse(reversed.begin(), reversed.end());
        reverse(bits.begin(), bits.end()); assert(bits.to_nested() == reversed);
    }
}

static void test_edges() {
    for (array<int,3> shape : {array<int,3>{0,4,7}, {3,0,7}, {3,4,0}}) {
        FlatVector<int,3> a(shape, 1);
        FlatVector<bool,3> b(shape, true);
        assert(a.total_size() == 0 && b.count() == 0 && b.all());
        assert(flatten_vector(a).shape() == a.shape());
        assert(flatten_vector(b).shape() == b.shape());
        a.fill(2); b.flip();
        if (a.size()) assert(a[0].total_size() == 0);
    }
    FlatVector<vector<int>> empty_rows(3); assert(empty_rows.size() == 3 && empty_rows[0].empty());
    FlatVector<vector<bool>> many_empty(1000000000, vector<bool>{});
    assert(many_empty.total_size() == 0 && many_empty.size() == 1000000000);
    assert(flatten_vector(many_empty).shape() == many_empty.shape());
    empty_rows.clear(); empty_rows.push_back(vector<int>(5,9)); assert(empty_rows[0][4] == 9);
    FlatVector<vector<int>> reserved(0, vector<int>(3));
    reserved.reserve(10); size_t capacity = reserved.flat().capacity();
    reserved.push_back(vector<int>(3, 8)); reserved.clear(); reserved.push_back(vector<int>(3, 9));
    assert(reserved.flat().capacity() == capacity && reserved[0][2] == 9);
    FlatVector<BitVector> packed(2, BitVector(65, true)); assert(packed.count() == 130);
    FlatVector<bool> one(65, true); assert(one.count() == 65);
    one[1] = false; one[2] = one[1]; one[3] ^= true; assert(one.count() == 62);
    FlatVector<bool,2> small({2,3}, true), other({2,3}, false);
    small &= other; assert(small.none()); other.fill(true); small |= other; assert(small.all()); small ^= other; assert(small.none());
    int failures = 0;
    try { flatten_vector(vector<vector<int>>{{1},{2,3}}); } catch (const invalid_argument&) { ++failures; }
    try { FlatVector<int,2> bad({-1,2}); } catch (const invalid_argument&) { ++failures; }
    try { FlatVector<int,2> bad({1,2,3}); } catch (const invalid_argument&) { ++failures; }
    try { FlatVector<int,2> bad({numeric_limits<ptrdiff_t>::max(),2}); } catch (const length_error&) { ++failures; }
    try { empty_rows[0] = vector<int>(3); } catch (const invalid_argument&) { ++failures; }
    try { empty_rows.push_back(vector<int>(3)); } catch (const invalid_argument&) { ++failures; }
    assert(failures == 6);
}

static void test_algorithms() {
    mt19937 rng(778193);
    for (int trial = 0; trial < 30; ++trial) {
        int n = 1 + rng() % 90;
        FlatVector<vector<bool>> reach(n, vector<bool>(n));
        vector<vector<bool>> expected(n, vector<bool>(n));
        for (int i = 0; i < n; ++i) for (int j = 0; j < n; ++j)
            reach[i][j] = expected[i][j] = rng() % 20 == 0;
        for (int k = 0; k < n; ++k) for (int i = 0; i < n; ++i) {
            if (reach[i][k]) reach[i] |= reach[k];
            for (int j = 0; j < n; ++j) expected[i][j] = expected[i][j] || (expected[i][k] && expected[k][j]);
        }
        assert(reach.to_nested() == expected);
    }
    BitVector possible(321); possible[0] = true;
    vector<bool> expected(321); expected[0] = true;
    for (int weight : {0,1,7,63,64,65,129,600}) {
        possible |= possible << weight;
        for (int i = 320; i >= weight; --i) expected[i] = expected[i] || expected[i - weight];
        check_bits(possible, expected);
    }
}

int main() {
    test_bits(); test_bit_views(); test_flat_numeric(); test_flat_random(); test_edges(); test_algorithms();
    cout << "Hello World\n";
}
