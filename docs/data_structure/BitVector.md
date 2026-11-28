# BitVector

[分野別一覧](README.md) · [共通事項](../README.md#共通事項)

実装: [BitVector.hpp](../../libraries/data_structure/BitVector.hpp)

実行時に長さを決められる64ビット語ベースの真偽値配列です。
`vector<bool>` と同様の要素アクセスに加え、ビット演算・シフト・立っているビットの個数や位置の取得を提供します。
多次元版は [FlatVector](FlatVector.md) を使います。

## include

```cpp
#include "libraries/data_structure/BitVector.hpp"
```

## コンストラクタ・変換

```cpp
BitVector bits;
BitVector bits(n, false);
BitVector bits{true, false, true};
BitVector bits(vector_bool);
BitVector bits(bit_view);
```

最初のビットを下位ビットに格納します。保持する語数は $\lceil n/64 \rceil$ です。
末尾の未使用ビットは常に0です。コピーは独立した領域を持ち、ムーブ後の元オブジェクトは空になります。

### 制約

- 長さは `ptrdiff_t` の最大値以下。超える場合は `std::length_error` です。
- 語列の確保には `std::vector<uint64_t>` の長さ・メモリ制約も適用されます。

### 計算量

- 一様な初期値からの構築・コピー: $O(\lceil n/64 \rceil)$。
- `vector<bool>`・初期化リストからの構築: $O(n)$。
- ビューからの構築: $O(\lceil n/64 \rceil)$。

## vector と共通する操作

```cpp
bits[i] = value;
bool value = bits[i];
bits[i] = bits[j];
bits[i] |= true; bits[i] &= false; bits[i] ^= true;
bits[i].flip();
bits.front(); bits.back();
bits.size(); bits.empty();
bits.begin(); bits.end(); bits.cbegin(); bits.cend();
bits.assign(n, value);
bits.resize(n, value); // value の既定値は false
bits.reserve(n);
bits.push_back(value); bits.pop_back(); bits.clear();
bits.swap(other);
```

要素は代入できる代理参照です。`const BitVector` の要素は `bool` を返します。
ランダムアクセスイテレータを持ち、`std::fill`・`std::reverse`・`std::sort` を使えます。
伸長時は追加部分だけを指定した値で初期化します。縮小で捨てた値は次の伸長時に復元しません。

### 制約

- `0 <= i < size()`。`front/back/pop_back` には要素が必要です。
- `bool&`・`bool*` は取得できません。`auto value = bits[i]` は値のコピーではなくビット参照です。値を保存するときは `bool value` とします。
- 参照・イテレータは保持元の破棄、再確保・ムーブ・swapなどをまたいで使用しないでください。

### 計算量

- 要素アクセス・サイズ取得・イテレータの生成と算術: $O(1)$。
- `push_back`: ならし $O(1)$。`pop_back`: $O(1)$。
- `resize/reserve`: 変更する語数と、再確保する場合の保持語数に比例。
- `assign`: $O(\lceil n/64 \rceil)$。`clear`: 語列の長さ以下のコスト。

## 全体のビット演算

```cpp
a |= b; a &= b; a ^= b;
auto c = a | b;
auto c = a & b;
auto c = a ^ b;
auto c = ~a;
a <<= shift; a >>= shift;
auto c = a << shift;
auto c = a >> shift;
bool equal = (a == b);
```

二項ビット演算は対応するビットごとに演算し、シフトは配列の長さを維持します。
`<<` は添字を大きくする向き、`>>` は小さくする向きです。はみ出したビットは捨て、空いた位置を0にします。
`shift >= size()` の結果は全て0です。

### 制約

- `|, &, ^` とその代入形は長さが一致する必要があります。異なる場合は `std::invalid_argument` です。
- 比較では長さも比較します。

### 計算量

- $O(\lceil n/64 \rceil)$。コピーを返す演算には同じオーダーの追加領域が必要です。
- 代入形とシフト代入は追加のビット配列を確保しません。

## fill・flip・count・探索

```cpp
bits.fill(value);
bits.flip();
size_t count = bits.count();
bool any = bits.any();
bool none = bits.none();
bool all = bits.all();
size_t i = bits.find_first();
size_t j = bits.find_next(i);
const vector<uint64_t>& words = bits.words();
```

- `count`: true の個数。
- `any/none/all`: true が存在するか、存在しないか、全てtrueか。空配列では `none/all` がtrueです。
- `find_first`: 最初のtrueの添字。
- `find_next(i)`: `i` より後の最初のtrue。`i >= size()` の場合も `size()` を返します。
- 見つからない場合、探索結果は `size()` です。
- `words()` は格納語列の読み取り専用参照です。

### 計算量

- `words`: $O(1)$。
- その他は最悪 $O(\lceil n/64 \rceil)$。探索は見つかるまでの語数に比例します。

## BitView・ConstBitView

```cpp
auto row = bits.view(offset, length);
auto whole = bits.view();
row[i] = true;
row.fill(false); row.flip();
row |= other_view; row &= other_view; row ^= other_view;
row = other_view;
row.count(); row.any(); row.none(); row.all();
row.find_first(); row.find_next(pos);
row.begin(); row.end(); row.size(); row.empty();
```

任意のビット位置から始まる連続部分へのビューです。先頭・末尾が64ビット境界に揃っていなくても使え、対象外のビットを保持します。
`const BitVector::view()` は読み取り専用の `ConstBitView` です。`const BitView` 自体は浅い const です。
ビューのコピー構築は同じ部分への参照、ビューへの代入はビット列のコピーになります。

### 制約

- `offset <= size()` かつ `length <= size() - offset`。
- 二項演算・代入は長さが一致する必要があります。
- ビューは保持元より長生きできません。保持元のサイズ変更や再確保をまたいで使用しないでください。

### 計算量

- 構築・1要素の操作: $O(1)$。
- 一括演算: $O(\lceil length/64 \rceil)$。
- コピー元とコピー先が同じ保持領域でずれて重なる場合、一時的に $O(\lceil length/64 \rceil)$ 語を使い、変更前のコピー元に対する演算結果を返します。

## 使用例

```cpp
#include "libraries/data_structure/BitVector.hpp"
#include <iostream>
using namespace std;

int main() {
    BitVector possible(101);
    possible[0] = true;
    for (int weight : {3, 7, 10}) possible |= possible << weight;
    cout << bool(possible[20]) << '\n'; // 1
    cout << possible.count() << '\n'; // 7

    for (size_t i = possible.find_first(); i < possible.size(); i = possible.find_next(i))
        cout << i << ' '; // 0 3 7 10 13 17 20
    cout << '\n';
}
```

## 性能

`std::vector<bool>` も既にビット格納です。1要素ずつの読み書きが必ず速くなる保証はありません。
主な用途は、`count` や `|=`, `<<` などによる64ビット単位の一括処理です。[実測と再現手順](../flat-vector-performance.md) を参照してください。
