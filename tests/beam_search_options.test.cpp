#define PROBLEM "https://onlinejudge.u-aizu.ac.jp/problems/ITP1_1_A"
#include "libraries/algorithm/BeamSearch.hpp"
#include <iostream>
#include <thread>

struct Info {
    int cost = 0;
    std::optional<std::uint64_t> hash;
    bool finished = false;
    int final_cost = 0;
};
struct State {
    int value = 0;
    void apply(int action) { value += action; }
    void undo(int action) { value -= action; }
    template<class Emit> void expand(const Info& parent, Emit emit) const {
        assert(value == -parent.cost);
        for (int i = 1; i <= 8; ++i) {
            int next = value + i;
            emit(i, Info{-next, std::uint64_t(next), false, next});
        }
    }
};
using Tree = TreeSearch<State, int, Info>;
using Copy = CopySearch<State, int, Info>;
using Result = SearchResult<int, int>;

void check_stats(const Result& r) {
    std::uint64_t expanded = 0, generated = 0, duplicates = 0;
    double seconds = 0;
    for (const auto& [depth, layer] : r.stats.by_depth) {
        assert(depth >= 0 && layer.elapsed_sec >= 0 && layer.expanded <= layer.selected);
        expanded += layer.expanded;
        generated += layer.generated;
        duplicates += layer.duplicates;
        seconds += layer.elapsed_sec;
    }
    assert(expanded == r.stats.expanded && generated == r.stats.generated);
    assert(duplicates == r.stats.duplicates && seconds <= r.stats.elapsed_sec + 1e-9);
}

template<class Search>
void options(const Search& search) {
    // Legacy aggregate initialization and a pre-existing final_cost field.
    SearchConfig config{3, std::nullopt, std::nullopt, true, false, 1, false, true};
    auto old = search.run(FixedBeam{1}, config);
    assert(old.best->cost == -24 && old.stats.by_depth.empty());
    config.use_final_cost = true;
    config.collect_depth_stats = true;
    auto result = search.run(FixedBeam{1}, config);
    assert(result.best->cost == 17 && result.best->actions == std::vector<int>({8,8,1}));
    assert(result.partial->cost == -16 && result.partial->depth == 2);
    check_stats(result);
    config.width_at_depth = [](int d) { return d == 1 ? 2 : 4; };
    result = search.run(FixedBeam{1}, config);
    const auto& layers = result.stats.by_depth;
    assert(layers.size() == 3 && result.stats.expanded == 7);
    assert(layers.at(0).width == 1 && layers.at(1).width == 2 && layers.at(2).width == 4);
    assert(layers.at(1).generated == 16 && layers.at(1).duplicates > 0);
    assert(result.best->cost == 14);
    check_stats(result);

    config.max_expansions = 5;
    result = search.run(FixedBeam{128}, config);
    assert(result.best && result.stop_reason == SearchStopReason::expansion_limit);
    assert(result.stats.by_depth.at(2).selected == 4 && result.stats.by_depth.at(2).expanded == 2);
    check_stats(result);
    config.adaptive_width = true;
    result = search.run(FixedBeam{128}, config);
    assert(result.best && result.stats.expanded == 5 && result.stats.by_depth.at(2).width == 2);
    assert(result.best->cost == 16);
    check_stats(result);
    config.width_at_depth = {};
    config.time_limit_sec = 60;
    config.max_expansions = 6;
    result = search.run(FixedBeam{128}, config);
    assert(result.best && result.stats.expanded == 6 && result.stats.by_depth.at(2).width == 3);
    check_stats(result);
    config.time_limit_sec = 0;
    result = search.run(FixedBeam{128}, config);
    assert(result.stop_reason == SearchStopReason::time_limit && !result.stats.expanded);
    check_stats(result);

    config = {};
    config.max_depth = 3;
    config.collect_depth_stats = config.use_final_cost = true;
    auto repeated = search.run(Chokudai(FixedBeam{1}, FixedBeam{3}), config);
    assert(repeated.stats.by_depth.at(1).expanded == 3 && repeated.best->cost == 13);
    check_stats(repeated);
    config.max_expansions = 5;
    auto interrupted = search.run(Chokudai(FixedBeam{1}, FixedBeam{3}), config);
    assert(interrupted.stop_reason == SearchStopReason::expansion_limit);
    check_stats(interrupted);
}

void euler_and_adaptive() {
    Tree search({}, {});
    for (bool count : {false, true}) {
        SearchConfig config;
        config.max_depth = 40;
        config.max_expansions = 120;
        config.adaptive_width = true;
        config.collect_depth_stats = true;
        config.count_duplicates = count;
        config.width_at_depth = [](int d) { return d % 5 == 0 ? 1 : 160; };
        config.tree_dfs_order = true;
        auto dfs = search.run(FixedBeam{160}, config);
        config.tree_dfs_order = false;
        config.tree_euler_tour = true;
        auto tour = search.run(FixedBeam{160}, config);
        assert(tour.best && tour.best->actions == dfs.best->actions && tour.best->cost == -320);
        assert(tour.partial->actions == dfs.partial->actions && tour.stats.expanded == 120);
        assert(tour.stats.duplicates == dfs.stats.duplicates);
        assert(tour.stats.by_depth.at(5).width == 1);
        check_stats(tour);
    }
}

struct ShortTree {
    int depth = 0;
    void apply(int) { ++depth; }
    void undo(int) { --depth; }
    template<class Emit> void expand(const Info&, Emit emit) const {
        if (!depth) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            for (int i = 1; i <= 8; ++i) emit(i, Info{-i, std::nullopt, false, i});
        } else {
            emit(1, Info{-10, std::nullopt, true, 10});
            emit(2, Info{0, std::nullopt, true, 2});
        }
    }
};

void time_budget() {
    // A large horizon gives a tiny per-layer share without a fragile short deadline.
    SearchConfig config;
    config.max_depth = 100000000;
    config.time_limit_sec = 60;
    config.use_final_cost = config.adaptive_width = config.collect_depth_stats = true;
    TreeSearch<ShortTree,int,Info> search({}, {});
    auto result = search.run(FixedBeam{8}, config);
    assert(result.stats.by_depth.at(1).width == 1 && result.stats.expanded == 2);
    assert(result.best->cost == 2 && result.best->actions == std::vector<int>({8,2}));
    check_stats(result);
    config.stop_on_first_solution = true;
    result = search.run(FixedBeam{8}, config);
    assert(result.stop_reason == SearchStopReason::solution_found && result.best->cost == 10);
    check_stats(result);
}

template<class F> void invalid(F run) {
    try { run(); } catch (const std::invalid_argument&) { return; }
    assert(false);
}
int main() {
    Tree search({}, {});
    Copy copy({}, {});
    options(search);
    options(copy);
    euler_and_adaptive();
    time_budget();
    SearchConfig config;
    config.use_final_cost = true;
    Tree terminal({}, Info{0, std::nullopt, true, 42});
    assert(terminal.run(FixedBeam{1}, config).best->cost == 42);
    config.max_depth = 2;
    config.width_at_depth = [](int) { return 0; };
    invalid([&]{ search.run(FixedBeam{1}, config); });
    config.width_at_depth = {};
    config.adaptive_width = true;
    invalid([&]{ search.run(FixedBeam{1}, config); });
    config.adaptive_width = false;
    config.tree_euler_tour = true;
    invalid([&]{ copy.run(FixedBeam{1}, config); });
    invalid([&]{ search.run(Chokudai(FixedBeam{1}, FixedBeam{2}), config); });
    std::cout << "Hello World\n";
}
