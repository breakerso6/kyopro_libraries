// g++ -std=c++17 -O3 -DNDEBUG -march=native -I. tools/benchmark_flat_vector.cpp -o /tmp/benchmark_flat_vector
#include "libraries/data_structure/FlatVector.hpp"
using namespace std;

static volatile uint64_t sink;

template<class Run>
static pair<double, uint64_t> measure(const string& name, Run run) {
    double best = numeric_limits<double>::max();
    uint64_t checksum = 0;
    for (int trial = 0; trial < 3; ++trial) {
        auto start = chrono::steady_clock::now();
        checksum = run();
        auto stop = chrono::steady_clock::now();
        sink = checksum;
        best = min(best, chrono::duration<double, milli>(stop - start).count());
    }
    cout << name << '\t' << fixed << setprecision(3) << best << " ms\t" << checksum << '\n';
    return {best, checksum};
}

template<class Array>
static uint64_t traverse(Array& a) {
    uint64_t checksum = 0;
    for (int round = 0; round < 25; ++round)
        for (int z = 1; z < 24; ++z) for (int y = 0; y < 200; ++y) for (int x = 1; x < 32; ++x)
            a[z][y][x] += a[z - 1][y][x - 1] + uint32_t(round);
    for (const auto& plane : a) for (const auto& row : plane) for (auto value : row) checksum += value;
    return checksum;
}

int main() {
    cout << "Each time is the minimum of 3 runs; construction is included.\n";
    auto standard = measure("3D numeric: vector", [] {
        vector<vector<vector<uint32_t>>> a(24, vector<vector<uint32_t>>(200, vector<uint32_t>(32, 1)));
        return traverse(a);
    });
    auto flat = measure("3D numeric: FlatVector", [] {
        FlatVector<vector<vector<uint32_t>>> a(24, vector<vector<uint32_t>>(200, vector<uint32_t>(32, 1)));
        return traverse(a);
    });
    if (standard.second != flat.second) return 1;

    auto construct_std = measure("3D construction: vector", [] {
        uint64_t checksum = 0;
        for (int i = 0; i < 150; ++i) {
            vector<vector<vector<int>>> a(24, vector<vector<int>>(200, vector<int>(32, i)));
            checksum += a[23][199][31];
        }
        return checksum;
    });
    auto construct_flat = measure("3D construction: FlatVector", [] {
        uint64_t checksum = 0;
        for (int i = 0; i < 150; ++i) {
            FlatVector<vector<vector<int>>> a(24, vector<vector<int>>(200, vector<int>(32, i)));
            checksum += a[23][199][31];
        }
        return checksum;
    });
    if (construct_std.second != construct_flat.second) return 1;

    constexpr int h = 128, w = 4097;
    auto bool_std = measure("bool rows OR: vector<bool>", [] {
        vector<vector<bool>> a(h, vector<bool>(w));
        for (int i = 0; i < h; ++i) for (int j = 0; j < w; ++j) a[i][j] = (i * 131 + j * 17) % 97 == 0;
        for (int round = 0; round < 64; ++round) for (int i = 0; i < h; ++i)
            for (int j = 0; j < w; ++j) a[i][j] = a[i][j] || a[(i + 1) % h][j];
        uint64_t count = 0;
        for (const auto& row : a) count += std::count(row.begin(), row.end(), true);
        return count;
    });
    auto bool_flat = measure("bool rows OR: FlatVector<bool>", [] {
        FlatVector<vector<bool>> a(h, vector<bool>(w));
        for (int i = 0; i < h; ++i) for (int j = 0; j < w; ++j) a[i][j] = (i * 131 + j * 17) % 97 == 0;
        for (int round = 0; round < 64; ++round) for (int i = 0; i < h; ++i) a[i] |= a[(i + 1) % h];
        return a.count();
    });
    if (bool_std.second != bool_flat.second) return 1;

    auto scalar_std = measure("bool scalar XOR: vector<bool>", [] {
        vector<vector<bool>> a(h, vector<bool>(w));
        for (int i = 0; i < h; ++i) for (int j = 0; j < w; ++j) a[i][j] = (i * 131 + j * 17) % 97 == 0;
        for (int round = 0; round < 8; ++round) for (int i = 0; i < h; ++i)
            for (int j = 0; j < w; ++j) a[i][j] = a[i][j] != a[(i + 1) % h][j];
        uint64_t count = 0; for (const auto& row : a) count += std::count(row.begin(), row.end(), true);
        return count;
    });
    auto scalar_flat = measure("bool scalar XOR: FlatVector<bool>", [] {
        FlatVector<vector<bool>> a(h, vector<bool>(w));
        for (int i = 0; i < h; ++i) for (int j = 0; j < w; ++j) a[i][j] = (i * 131 + j * 17) % 97 == 0;
        for (int round = 0; round < 8; ++round) for (int i = 0; i < h; ++i)
            for (int j = 0; j < w; ++j) a[i][j] = a[i][j] != a[(i + 1) % h][j];
        return a.count();
    });
    if (scalar_std.second != scalar_flat.second) return 1;
}
