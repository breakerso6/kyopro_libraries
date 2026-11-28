# FlatVector・BitVector の性能測定

[FlatVector](data_structure/FlatVector.md) · [BitVector](data_structure/BitVector.md) · [ドキュメント一覧](README.md)

型の置き換えによる連続配置と、処理をビット演算へ置き換える効果を分けて測定しています。

## 環境と再現

- CPU: Intel Core Ultra 9 285H（仮想環境）
- コンパイラ: GCC 15.2.0 / libstdc++
- C++17、`-O3 -DNDEBUG -march=native`
- 各ケースを3回実行し、最短時間を採用。構築・初期化・結果の集計も時間に含めます。
- 各組のチェックサムが一致することをプログラムで確認します。

```bash
g++ -std=c++17 -O3 -DNDEBUG -march=native -I. \
  tools/benchmark_flat_vector.cpp -o /tmp/benchmark_flat_vector
/tmp/benchmark_flat_vector
```

測定コード: [benchmark_flat_vector.cpp](../tools/benchmark_flat_vector.cpp)

## 入力・操作

1. 数値3次元配列: `24 × 200 × 32` の `uint32_t`。前の面の値を参照して更新する走査を25回実施。配列の型の外側だけを変更し、同じ `a[z][y][x]` の処理を使用。
2. 数値配列の構築: 同じ形の `int` 配列を150回構築・破棄し、末尾要素を集計。
3. bool 行 OR: `128 × 4097` の配列へ決定的な値を設定。隣接する行との OR を64回実施。標準版の列ループを `a[i] |= a[j]` に変更。行の境界は64ビットに揃いません。
4. bool 個別 XOR: 同じ bool 配列の各要素を更新する処理を8回実施。配列の型だけを変更し、同じ要素単位の処理を使用。

## 実測値

| ケース | 通常の多次元 vector | FlatVector | 速度比 |
| --- | ---: | ---: | ---: |
| 数値3次元配列の走査 | 0.438 ms | 0.276 ms | 1.59倍 |
| 数値配列の構築・破棄 | 12.074 ms | 3.192 ms | 3.78倍 |
| bool 行 OR | 38.688 ms | 1.674 ms | 23.11倍 |
| bool 個別 XOR | 6.604 ms | 6.422 ms | 1.03倍 |

bool 行 OR の改善は、型変更と行全体のビット演算を組み合わせた結果です。型変更だけの改善として解釈しないでください。
通常の `vector<bool>` もビットを詰めて保持するため、要素単位の読み書きの大きな速度向上や8分の1のメモリ使用量は保証しません。

この結果は上記の入力・アクセス順・CPU・コンパイラでの測定値です。小さい配列、行優先以外のアクセス、異なる最適化フラグでは結果が変わります。
`-DNDEBUG` は添字の `assert` を無効にします。検証時は `assert` を有効にしたビルドも使ってください。

## 検証

[flat_vector.test.cpp](../tests/flat_vector.test.cpp) で通常の多次元配列との比較、ビット境界・重なるビュー・シフト・コピー・外側のサイズ変更を確認します。
推移閉包と部分和DPについても通常の実装との結果を比較します。

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Wshadow -I. \
  tests/flat_vector.test.cpp -o /tmp/flat_vector_test
/tmp/flat_vector_test
```
