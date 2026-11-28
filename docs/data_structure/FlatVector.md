# FlatVector

[分野別一覧](README.md) · [共通事項](../README.md#共通事項)

実装: [FlatVector.hpp](../../libraries/data_structure/FlatVector.hpp)

長方形の多次元 `vector` を、添字アクセスを維持しながら単一の連続配列へ置き換えます。
最も内側の添字が連続する行優先の配置です。`bool` は [BitVector](BitVector.md) による64ビット単位の格納になります。
ACLには依存しません。

## include

```cpp
#include "libraries/data_structure/FlatVector.hpp"
```

## 型の置き換え

外側の型だけを変更できます。初期化用の内側の `vector` はそのまま使えます。

```cpp
// 変更前
std::vector<std::vector<int>> dp(h, std::vector<int>(w, -1));
std::vector<std::vector<bool>> seen(h, std::vector<bool>(w, false));

// 変更後（変更前の宣言と入れ替える）
FlatVector<std::vector<int>> dp(h, std::vector<int>(w, -1));
FlatVector<std::vector<bool>> seen(h, std::vector<bool>(w, false));

// 以降の要素アクセスは同じ
dp[2][3] = 10;
seen[2][3] = true;
```

この場合、テンプレート引数の `vector<int>` は次元と要素型を決めるために使います。実際の保持領域には行ごとの `vector` はありません。
3次元以上や `FlatVector<FlatVector<int>>` も同様です。

```cpp
template<class T> using vec = FlatVector<T>;
vec<vec<vec<int>>> dp(d, vec<vec<int>>(h, vec<int>(w, -1)));
dp[z][y][x] = 1;
```

各次元の大きさは実行時に決められます。次元数はコンパイル時に決まります。

## コンストラクタ

```cpp
template<class T, size_t D = /* T の入れ子の深さ + 1 */>
class FlatVector;

FlatVector<T, D> a;
FlatVector<T, D> a(n);
FlatVector<T, D> a(n, row);
FlatVector<T, D> a(values);
FlatVector<T, D> a(std::array<Index, D> shape, initial_value);

// D >= 2。初期値は省略可能
FlatVector<Scalar, D> a({extent0, extent1, ...}, initial_value);

auto a = flatten_vector(values);
```

- `Scalar`: 最も内側の要素型。`T` の `vector`・`FlatVector`・`BitVector` の入れ子を取り除いた型です。
- `n, row`: 外側に `row` を `n` 個並べた形。`row` は `D-1` 次元です。1次元ではスカラーを渡します。
- `a(n)`: 外側の長さが `n`、残りの次元は0。1次元では値初期化した要素を `n` 個持ちます。
- `values`: 同じ次元数の `vector`・`FlatVector`・ビュー。内容をコピーします。
- `flatten_vector(values)`: 入力から要素型と次元数を推論して構築します。入力は変更しません。
- 次元を明示する場合は `FlatVector<int, 3> dp({d, h, w}, -1);` のように書けます。
- 1次元の波括弧は通常の `vector` と同様に要素列です。`FlatVector<int> a{2,3};` は長さ2、値が2と3です。
- コピーは保持領域を複製します。ムーブ後の元オブジェクトは空になり、再利用できます。

### 制約

- 入力は長方形である必要があります。途中の行・面で形が異なる入力は `std::invalid_argument` です。
- 次元の個数が異なる形の指定、負の形の指定も `std::invalid_argument` です。
- 次元・stride・要素数が `ptrdiff_t` の範囲を超えると `std::length_error` です。メモリ確保には格納コンテナの制約も適用されます。
- 空の次元も指定できます。空の通常の `vector` からは、その先の次元の大きさは0として推論します。`FlatVector` やそのビューからの構築では、既知の形を維持します。

### 計算量

`N` を全要素数、`P` を初期化用 `row` の要素数、`C` を入力のコンテナ数とします。

- 数値型の構築・変換: $O(N + P + C + D)$。各要素のコピー・初期化を $O(1)$ とします。
- `bool` の形と一様な初期値による構築: $O(D + \lceil N/64 \rceil)$。
- 通常の多次元 `vector<bool>` からの変換: $O(N + C + D)$。
- 保持メモリ: 通常型は $O(N + D)$、`bool` は64ビット語を $\lceil N/64 \rceil$ 個と $O(D)$ の管理情報。
- 通常型の繰り返し行による構築には、一時的に $O(P)$ の作業領域を使います。

## 添字アクセス・行ビュー

```cpp
a[i][j][k];
a(i, j, k);
a.front();
a.back();

auto row = a[i];
row[j] = value;
a[i] = a[j];
a[i] = std::vector<int>(width, value);
a[i].fill(value);
```

最後の添字まではコピーを伴わない `FlatVectorView` を返します。通常型の最後の要素は `Scalar&`、`bool` は代入可能なビット参照です。
`const FlatVector` からは読み取り専用のビュー・要素を返します。

行・面への代入は要素をコピーします。長さ・形が異なる代入は `std::invalid_argument` です。
ビューのコピー構築は同じ領域の参照になり、ビューへの代入はその領域の内容を書き換えます。

### 制約

- 添字は各次元の範囲内である必要があります。範囲は `assert` で確認します。
- ビューの寿命は保持元以下です。保持元の破棄・ムーブ・swap・形や格納領域を変更する操作をまたいで使わないでください。
- `const auto row = a[i]` は浅い const です。元の `a` が非 const なら要素を変更できます。読み取り専用にする場合は `std::as_const(a)[i]` を使います。

### 計算量

- 添字1つ・ビューの生成: $O(1)$。全添字でのアクセス: $O(D)$、固定次元では $O(1)$。
- 通常型の行代入・`fill`: 対象の全要素数に比例。
- `bool` のビュー同士の代入・`fill`: 対象の $\lceil N/64 \rceil$ に比例。

## size・形・平坦な領域

```cpp
a.size();          // 外側の次元の長さ
a.empty();         // size() == 0
a.total_size();    // 全要素数
a.extent(axis);
a.shape();         // std::array<size_t, D>
a.flat();          // std::vector<Scalar>&、bool なら BitVector&
a.data();          // bool 以外の先頭ポインタ
a.to_nested();     // 通常の多次元 vector へコピー
```

ビューにも `size`・`empty`・`total_size`・`extent`・`shape`・`data`・`to_nested` があります。
`a.size() > 0` でも、内側に長さ0の次元があれば `total_size() == 0` です。

### 制約

- `flat()` から返した格納コンテナの長さを変更しないでください。要素の更新・並べ替え・同じ長さのビット演算は可能です。
- `data()` は `bool` にはありません。ビット操作には `flat()` またはビューの `bits()` を使います。

### 計算量

- `shape`: ビューでは $O(D)$、保持元では const 参照を返し $O(1)$。
- `to_nested`: 出力する要素数と行・面などのコンテナ数に比例。
- その他: $O(1)$。

## イテレータ

```cpp
for (auto&& row : a) {
    for (auto&& value : row) value = 0;
}
std::fill(a[i].begin(), a[i].end(), 1);
```

`begin/end/cbegin/cend` を提供します。1次元の数値型は通常の要素参照、多次元では行・面のビューを返すランダムアクセスイテレータです。
ビューには `begin/end` があります。1次元のソートや、行の `std::reverse` に対応します。
行のソートでは、`[](const auto& x, const auto& y) { return x[0] < y[0]; }` のように比較関数を指定してください。

### 注意

- `for (auto& row : a)` は `for (auto&& row : a)` に変更してください。行ビューは一時オブジェクトです。
- `auto row = a[i]` はコピーではなくビューになります。独立した行が必要なら `auto row = a[i].to_nested();` または明示的に `vector<int> row = a[i];` とします。
- ビット参照も `vector<bool>` と同様に代理参照です。値を保存するときは `bool value = a[i][j];` としてください。
- 通常の多次元 `vector` を受け取る関数へ保持元を渡すときは `a.to_nested()` を使えます。この変換にはコピーが発生します。

## fill・外側のサイズ変更

```cpp
a.fill(value);
a.assign(n, row);
a.resize(n);
a.resize(n, row);
a.reserve(n);
a.push_back(row);
a.pop_back();
a.clear();
```

`resize`・`push_back` は既存の内側の形を維持します。追加する行の形が異なれば `std::invalid_argument` です。
外側が空の場合は、指定した `row` から内側の形を設定します。`assign` は全体を作り直します。
`resize(n)` で追加した行は既知の内側の形を持ち、各要素を値初期化します。通常の多次元 `vector` のような空の行にはなりません。
`clear()` は外側を0にし、内側の形を保持します。行ビュー自身にはサイズ変更操作はありません。

### 計算量

`M` を1行の全要素数とします。

- 数値型の `fill`: $O(N)$、`bool` は $O(\lceil N/64 \rceil)$。
- 数値型のサイズ変更: 追加・削除する要素数と、再確保があれば既存要素の移動数に比例。指定した行のコピーにはさらに $O(M)$ の作業領域を使います。
- `bool` のサイズ変更: 格納語数と行のコピーに依存。指定した行からの変換には $O(M)$ を使います。
- `reserve`: 再確保があれば保持要素数に比例。`assign`: 構築と同じ。
- 任意の要素のデストラクタ・コピーが重い場合、そのコストもかかります。

## bool の一括演算

```cpp
a[i] |= a[j];
a[i] &= a[j];
a[i] ^= a[j];
a[i].flip();
a[i].count();
a[i].any(); a[i].none(); a[i].all();
a[i].find_first(); a[i].find_next(pos);
a[i].bits(); // BitView / ConstBitView
```

`bool` に対して、同じ形の行・面を64ビット単位で演算できます。行の長さは64の倍数でなくてもよく、前後の行のビットは変更しません。
保持元全体にも `|=, &=, ^=, flip, count, any, none, all` があります。
探索関数の結果は対象ビューを1次元化した添字です。見つからなければ対象の `total_size()` を返します。
計算量は対象の $\lceil N/64 \rceil$ に比例します。探索は先頭から見つかるまでの語数に比例します。

## 使用例

```cpp
#include "libraries/data_structure/FlatVector.hpp"
#include <iostream>
#include <vector>
using namespace std;

int main() {
    FlatVector<vector<int>> dp(3, vector<int>(4, -1));
    dp[1][2] = 7;
    cout << dp(1, 2) << '\n'; // 7

    FlatVector<vector<bool>> reach(3, vector<bool>(3));
    reach[0][1] = reach[1][2] = true;
    for (int k = 0; k < 3; ++k)
        for (int i = 0; i < 3; ++i)
            if (reach[i][k]) reach[i] |= reach[k];
    cout << bool(reach[0][2]) << '\n'; // 1
}
```

## 性能と互換性

`std::vector<bool>` も既にビット格納です。型変更だけでメモリ使用量が8分の1になるわけではありません。
`FlatVector<bool>` は行ごとの領域・端数をまとめ、`|=`・`count` などの語単位の処理を提供します。要素ごとの読み書きが必ず速くなる保証はありません。
数値型もアクセス順・配列の形・コンパイラで性能が変わります。[ベンチマークと再現手順](../flat-vector-performance.md) を参照してください。

`std::vector` の完全な代替ではありません。可変長の隣接リスト、行ごとの `resize/push_back`、`erase/insert`、通常の行参照を要求する関数にはそのまま置き換えられません。
