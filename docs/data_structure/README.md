# Data structures

[全ライブラリ一覧](../README.md) · [共通事項](../README.md#共通事項)

区間クエリ、集合管理、永続化、オフライン処理をまとめています。迷ったら次の基準で選びます。

- 静的RMQ: `SparseTable`
- 静的一般モノイド区間積: `DisjointSparseTable`
- 一点更新 + 区間積: 通常のセグ木が必要。広い疎座標なら `DynamicSegmentTree`
- 区間 `chmin/chmax/add` + min/max/sum: `SegmentTreeBeats`
- 動的列 + 区間 `chmin/chmax/add` + min/max/sum: `ImplicitTreapBeats`
- 過去versionを参照する: `Persistent*`
- 直線最小値: 傾き単調なら `ConvexHullTrick`、任意順なら `LiChaoTree`
- 値域頻度・k番目: `WaveletMatrix`
- 長方形の多次元配列を連続配置: `FlatVector`
- 動的なビット列・64ビット単位の一括演算: `BitVector`、多次元では `FlatVector<bool, D>`

| library | 主な関数 | 計算量 |
| --- | --- | --- |
| [FlatVector.hpp](FlatVector.md) | 多次元添字・行ビュー・連続配置、bool の一括演算 | 固定次元の要素アクセス $O(1)$、bool の一括演算 $O(\lceil N/64 \rceil)$ |
| [BitVector.hpp](BitVector.md) | 動的ビット列・シフト・`count`・真ビット探索 | 要素アクセス $O(1)$、一括演算 $O(\lceil N/64 \rceil)$ |
| [BinaryTrie.hpp](BinaryTrie.md) | multiset、XOR順序統計・全体XOR・mex、可換モノイド値域集約 | `xor_all`: $O(1)$、他 $O(BITS)$ |
| [RollbackDSU.hpp](RollbackDSU.md) | `merge`, `undo`, `snapshot`, `rollback` | `merge`/`undo`: $O(\log N)$ |
| [WeightedDSU.hpp](WeightedDSU.md) | `merge(a,b,w)`, `diff`, `same` | 償却 $O(alpha(N))$ |
| [SparseTable.hpp](SparseTable.md) | `prod(l,r)` | 構築 $O(N \log N)$、取得 $O(1)$ |
| [DisjointSparseTable.hpp](DisjointSparseTable.md) | `prod(l,r)` | 構築 $O(N \log N)$、取得 $O(1)$ |
| [SWAG.hpp](SWAG.md) | `push`, `pop`, `prod` | 償却 $O(1)$ |
| [LiChaoTree.hpp](LiChaoTree.md) | `add_line(a,b)`, `min(x)` | $O(\log X)$ |
| [ConvexHullTrick.hpp](ConvexHullTrick.md) | `add_line(a,b)`, `query(x)` | 追加 $O(1)$ 償却、取得 $O(\log N)$ |
| [IntervalSet.hpp](IntervalSet.md) | `insert`, `erase`, `contains`, `covers`, `mex` | 変更区間数に依存、検索 $O(\log N)$ |
| [Indexset.hpp](Indexset.md) | `push`, `erase`, `contain`, `random` | 1操作 $O(1)$ |
| [Compress.hpp](Compress.md) | `index`, `contains`, `compressed` | 構築 $O(N \log N)$、変換 $O(\log N)$ |
| [ImplicitTreap.hpp](ImplicitTreap.md) | `insert`, `erase`, `reverse`, `apply`, `prod`, 安定ハンドル | 期待 $O(\log N)$ |
| [ImplicitTreapBeats.hpp](ImplicitTreapBeats.md) | `insert`, `erase`, `reverse`, `range_chmin`, `range_chmax`, 区間集約, 安定ハンドル | 期待ならし $O(\log^2 N)$ |
| [SplayTreeSequence.hpp](SplayTreeSequence.md) | `insert`, `erase`, `reverse`, `prod` | ならし $O(\log N)$ |
| [PersistentSegmentTree.hpp](Persistence.md#persistentsegmenttree) | `build`, `set`, `prod`, `get` | 取得・更新 $O(\log N)$ |
| [DynamicSegmentTree.hpp](DynamicSegmentTree.md) | `set`, `get`, `prod` | 取得・更新 $O(\log X)$ |
| [PersistentLazySegmentTree.hpp](Persistence.md#persistentlazysegmenttree) | `build`, `add`, `prod`, `get` | 取得・更新 $O(\log N)$ |
| [PersistentDSU.hpp](Persistence.md#persistentdsu) | `build`, `merge`, `same`, `size` | 各操作 $O(\log^2 N)$ |
| [PersistentBinaryTrie.hpp](Persistence.md#persistentbinarytrie) | `insert`, `erase`, `kth_xor` | 1操作 $O(BITS)$ |
| [CumulativeSumND.hpp](CumulativeSumND.md) | `add`, `build`, `sum` | 構築 $O(D prod(shape_i+1))$、取得 $O(D 2^D)$ |
| [SegmentTree2D.hpp](SegmentTree2D.md) | `set`, `prod` | $O(\log H \log W)$ |
| [LazySegmentTree2D.hpp](LazySegmentTree2D.md) | `add`, `sum` | $O(\log H \log W)$ |
| [WaveletMatrix.hpp](WaveletMatrix.md) | 順序統計、XOR順序、重み付き値域集約・更新、矩形クエリ | 静的 $O(\log sigma)$、更新版 $O(\log sigma \log N)$ |
| [SegmentTreeBeats.hpp](SegmentTreeBeats.md) | `range_chmin`, `range_chmax`, `range_add`, 区間集約 | 償却 $O(\log^2 N)$ |
| [OfflineDynamicConnectivity.hpp](OfflineDynamicConnectivity.md) | 辺追加・削除、`same_query`, `size_query` | 全体 $O((Q \log Q) \log N)$ |
| [CartesianTree.hpp](CartesianTree.md) | `parent`, `left`, `right`, `root` | 構築 $O(N)$ |
| [SlopeTrick.hpp](SlopeTrick.md) | `add_abs`, `add_x_minus_a`, `shift`, `min_f` | 追加 $O(\log N)$ |

## 注意

- `SparseTable` の演算は結合的かつ冪等である必要があります。一般の結合的演算には `DisjointSparseTable` を使います。
- `WeightedDSU::merge(a,b,w)` は `potential(b)-potential(a)=w` を追加します。同一成分で矛盾する場合は `false` です。
- `IntervalSet` はすべて半開区間 `[l,r)` です。
- `LiChaoTree` の座標範囲はコンストラクタで `[low,high)` として固定します。
- `ConvexHullTrick` は最小値なら傾き降順、最大値なら傾き昇順で直線を追加します。任意順追加には `LiChaoTree` を使います。
- `Compress` は値を追加して `build()` するか、`vector` から直接構築します。
- `LazySegmentTree2D.hpp` は長方形加算・長方形和に特化した `RangeAddRangeSum2D` です。
- IndexSetの詳細は [Indexset.md](Indexset.md) を参照してください。
- 永続データ構造のversion管理と制約は [Persistence.md](Persistence.md) を参照してください。

## 使い分け

### 動的座標

```cpp
DynamicSegmentTree<long long, op, e> seg(-INF, INF);
seg.set(x, value);
auto total = seg.prod(l, r);
```

座標圧縮できるなら普通の配列セグ木の方が軽いです。オンラインで未知座標が来る場合や、範囲が `1e18` 近い場合に使います。

### 長方形クエリ

```cpp
CumulativeSumND<long long> cs({h, w}, flat_values);
auto rect = cs.sum({r1, c1}, {r2, c2});
SegmentTree2D<long long, op, e> static_grid(values);
RangeAddRangeSum2D<long long> add_sum(h, w);
```

`CumulativeSumND` は静的な n 次元直方体和、`SegmentTree2D` は一点更新・長方形積、`RangeAddRangeSum2D` は長方形加算・長方形和に使います。

## Binary Trie

詳細: [BinaryTrie.md](BinaryTrie.md)

```cpp
BinaryTrie<unsigned, 30> trie;
trie.insert(value);
trie.xor_all(mask);
trie.kth_xor(query_mask, k);
trie.range_freq(lower, upper, query_mask);
trie.mex();

BinaryTrieSum<unsigned, long long, 30> weighted;
weighted.set(key, payload);
weighted.prod(lower, upper, query_mask);
```

`BinaryTrie` は重複を許す動的 multiset で、全体 XOR、XOR 後の k 番目・頻度・前後要素・mex に対応します。`BinaryTrieMonoid` は key ごとの payload を管理し、XOR 値域の可換モノイド集約と集約値による prefix 探索を行います。永続 version には `PersistentBinaryTrie`、静的な添字区間との組み合わせには `WaveletMatrix` を使います。

## Wavelet Matrix

詳細: [WaveletMatrix.md](WaveletMatrix.md)

```cpp
WaveletMatrix<long long> wm(values);
wm.kth_smallest(l, r, k);       // 0-indexed
wm.range_freq(l, r, low, high); // low <= x < high

XorWaveletMatrix<unsigned, 30> xor_wm(unsigned_values);
xor_wm.kth_smallest(l, r, k, xor_mask);

WaveletMatrixSum<long long, long long> sum_wm(keys, weights);
sum_wm.prod(l, r, low, high);

WaveletMatrix2DMax<int, int, long long> rect_max(x, y, weights);
rect_max.set(point_index, new_weight);
rect_max.rectangle_prod(left, right, down, up);
```

基本版は値を座標圧縮して構築し、`count_less`、`count`、`kth_largest`、`rank`、`select`、前後要素などを提供します。整数の XOR 順序は `XorWaveletMatrix`、別配列の静的和は `WaveletMatrixSum`、一点更新を伴う可換モノイド集約は `WaveletMatrixMonoid`、2次元矩形処理は `WaveletMatrix2D*` を使います。独自の補助構造を接続するための canonical node 分解も取得できます。

## Segment Tree Beats

詳細: [SegmentTreeBeats.md](SegmentTreeBeats.md)

`long long` 配列に対し、半開区間へ `chmin`、`chmax`、加算を行い、`range_sum`、`range_min`、`range_max` を取得します。空区間の最小・最大取得は対象外です。各変更は償却 $O(\log^2 N)$ です。

## Implicit Treap Beats

詳細: [ImplicitTreapBeats.md](ImplicitTreapBeats.md)

`long long` の動的列に対し、挿入・削除・反転を行いながら、半開区間へ `chmin`、`chmax`、加算を行い、`range_sum`、`range_min`、`range_max` を取得します。安定ハンドルから要素の現在位置を取得したり、ハンドルを維持したまま要素を移動したりできます。各変更は期待ならし $O(\log^2 N)$ です。

## Offline Dynamic Connectivity

詳細: [OfflineDynamicConnectivity.md](OfflineDynamicConnectivity.md)

操作を時系列順に `add_edge`、`remove_edge`、各種 `*_query` で登録し、最後に `run()` すると、クエリID順の `vector<long long>` を返します。`components_query` も利用できます。同じ辺の多重追加に対応し、追加されていない辺の削除は `invalid_argument` です。オンラインで答える構造ではありません。

## Cartesian Tree

詳細: [CartesianTree.md](CartesianTree.md)

既定では最小Cartesian Treeを構築します。同値要素は先に現れた要素を上側に保ちます。`std::greater<T>` を渡すと最大Cartesian Treeになります。根からの中間順巡回は元の添字順です。

## Slope Trick

詳細: [SlopeTrick.md](SlopeTrick.md)

凸な区分線形関数を管理します。初期値は `f(x)=0` です。

- `add_abs(a)`: `|x-a|` を加算
- `add_a_minus_x(a)`: `max(a-x,0)` を加算
- `add_x_minus_a(a)`: `max(x-a,0)` を加算
- `shift(l,r)`: `g(x)=min_{x-r <= y <= x-l} f(y)` へ変換
- `min_f`, `argmin`: 最小値と最小点区間を取得
- `clear_left`, `clear_right`: 左右いずれかの傾きを除去
