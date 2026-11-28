# kyopro_libraries

[![Verify](https://github.com/breakerso6/kyopro_libraries/actions/workflows/verify.yml/badge.svg)](https://github.com/breakerso6/kyopro_libraries/actions/workflows/verify.yml)

ICPC・競技プログラミング用の C++17 ライブラリ集です。

本リポジトリのコード・ドキュメントには [CC0 1.0 Universal](LICENSE) を適用します。ライセンス全文は `LICENSE`、公式の説明は [Creative Commons](https://creativecommons.org/publicdomain/zero/1.0/deed.ja) を参照してください。AtCoder Libraryなどの外部依存ライブラリには、それぞれのライセンスが適用されます。

[ドキュメント一覧](docs/README.md)から各APIを参照できます。宣言・動作・制約・計算量・使用例の構成はACLを参考にしています。追加・編集時の書式は [ドキュメント記法](docs/STYLE.md) を参照してください。

## Directory Layout

`libraries/` と `docs/` は同じ分野名で整理しています。

| category | contents | documentation |
| --- | --- | --- |
| `algorithm` | Mo's algorithm、SMAWK、Kitamasa、Z-algorithm、BeamSearch（固定幅・chokudai・key別） | [docs/algorithm](docs/algorithm/README.md) |
| `data_structure` | DSU、区間積、Wavelet Matrix、永続・動的データ構造、CHT、多次元連続配列・動的ビット列 | [docs/data_structure](docs/data_structure/README.md) |
| `geometry` | 整数・実数幾何、最近点対、KD-tree、長方形和集合 | [docs/geometry](docs/geometry/README.md) |
| `graph` | 共通グラフ表現、BFS、SCC、LowLink、二重連結成分、Euler路、二部マッチング、最短路、MST | [docs/graph](docs/graph/README.md) |
| `math` | 整数演算、modint組合せ、FPS、XOR線形基底、64-bit素因数分解、行列、Mobius、写像12相 | [docs/math](docs/math/README.md) |
| `string` | Aho-Corasick、Rolling Hash、回文 | [docs/string](docs/string/README.md) |
| `tree` | 汎用の木・森、LCA、直径・重心、HLD、Virtual Tree、重心分解、全方位木DP | [docs/tree](docs/tree/README.md) |
| `utility` | 乱数生成器、時間計測 | [docs/utility](docs/utility/README.md) |

ライブラリはリポジトリルートからのパスでincludeします。

```cpp
#include "libraries/geometry/GeometryInt.hpp"
#include "libraries/tree/HLD.hpp"
```

## 多次元配列・ビット列

多次元 `vector` の添字を維持して連続配置する [FlatVector](docs/data_structure/FlatVector.md) と、動的ビット列の [BitVector](docs/data_structure/BitVector.md) も提供しています。
`FlatVector<vector<int>> a(h, vector<int>(w, 0));` のように外側の型だけを変更できます。`bool` は多次元を含めてビット格納になり、行同士の OR・AND・XOR を64ビット単位で処理できます。
変更例と互換性は各APIページ、実測値は [性能測定](docs/flat-vector-performance.md) を参照してください。

## Requirements

汎用グラフ・木ライブラリの使い方は [Graph](docs/graph/Graph.md)、[GraphAlgorithms](docs/graph/GraphAlgorithms.md)、[Tree](docs/tree/Tree.md) を参照してください。これらはACL不要です。実行例は [examples/graph_and_tree.cpp](examples/graph_and_tree.cpp) にあります。

- C++17
- AtCoder Library
  - `libraries/math/FormalPowerSeries.hpp`
  - `libraries/tree/HLD_seg.hpp`
  - `libraries/tree/HLD_lseg.hpp`
  - `libraries/tree/HLD_seg_edge.hpp`
  - `libraries/tree/HLD_lseg_edge.hpp`
  - ACL includeを展開する場合

`ac-library/` はGit管理対象外です。必要な場合はリポジトリ直下へ配置してください。

## Include Expander

`tools/expand_includes.py` は、提出用に C++ ソースを 1 ファイルへまとめるためのスクリプトです。

展開対象:

- `#include "libraries/tree/HLD.hpp"` のようなローカル include
- `#include <atcoder/segtree>` のような ACL include
- ACL 内部の再帰 include

`ac-library/` は Git 管理対象外です。ACL を展開する場合は、このリポジトリ直下、またはこのリポジトリと同じ親ディレクトリの下へ AtCoder Library を配置してください。

スクリプトの配置場所を基準に、リポジトリルート・`libraries/`・上記の `ac-library/` を自動で探索します。
別のディレクトリから実行しても、`#include "libraries/..."` や `#include "geometry/ClosestPair.hpp"`、ライブラリ内部の再帰 include を追加の `-I` なしで展開できます。
include 元のファイルと同じディレクトリ、実行ディレクトリ、入力ファイルのディレクトリ、`CPLUS_INCLUDE_PATH`、`-I` で指定した探索先も利用できます。

標準ライブラリの include、例えば `#include <bits/stdc++.h>` はそのまま残します。
各ライブラリの先頭には、そのファイルに対応する GitHub URL をコメントで記載しています。このコメントは展開後も残るため、提出用コードから元のライブラリを確認できます。
ACL include はデフォルトで展開します。ACL を展開せず、`#include <atcoder/all>` などをそのまま残したい場合は `--no-expand-acl` を指定してください。

### Basic Usage

```bash
tools/expand_includes.py main.cpp -o combined.cpp
tools/expand_includes.py main.cpp --stdout
tools/expand_includes.py main.cpp -I other_libs -o combined.cpp
```

このリポジトリを `kyopro_libraries/` として作業ディレクトリ内に配置した場合:

```bash
python3 kyopro_libraries/tools/expand_includes.py a.cpp -o combined.cpp
```

ACL include を展開しない場合:

```bash
tools/expand_includes.py main.cpp --no-expand-acl -o combined.cpp
```

### Compile Example

```bash
tools/expand_includes.py main.cpp -o combined.cpp
g++ -std=c++17 -O2 -Wall -Wextra combined.cpp -o main
```

## AtCoder Userscript

[tools/atcoder-library-expander.user.js](tools/atcoder-library-expander.user.js) を Tampermonkey に登録すると、AtCoder の提出欄・コードテストページから GitHub 上のライブラリを取得・展開できます。
内部の include も再帰展開し、「元に戻す」で展開前のコードに戻せます。取得先のリポジトリとブランチも設定できます。
コード内に展開対象の include が残っている場合は、件数・ヘッダ名・行番号を表示します。
インストール方法・使用例は [AtCoder ユーザースクリプト](docs/atcoder-userscript.md) を参照してください。

## Tests

include 展開スクリプトの回帰テストは、追加パッケージなしで実行できます。

```bash
python3 -m unittest discover -s tests -p 'test_*.py'
```

テストは [online-judge-tools/verification-helper](https://github.com/online-judge-tools/verification-helper) で管理しています。
`tests/*.test.cpp` は AOJ の Hello World 問題をダミーとして使い、内部の決定的テスト・ランダムテストを実行します。

AtCoder Library をリポジトリ直下に配置した後、次のコマンドですべてのテストを実行できます。

```bash
python3 -m pip install -r requirements-verification.txt
oj-verify run --jobs 2
```

コンパイラとオプションは [`.verify-helper/config.toml`](.verify-helper/config.toml) に固定しています。
push・pull request 時にも GitHub Actions で同じ検証が走ります。

ツールを使わず個別に実行する場合:

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Wshadow -I. -Iac-library \
  tests/geometry_and_more.test.cpp -o /tmp/geometry_and_more.test
/tmp/geometry_and_more.test
```

展開後のソースもinclude pathなしでコンパイルできます。

```bash
tools/expand_includes.py tests/geometry_and_more.test.cpp -o /tmp/combined.cpp
g++ -std=c++17 -O2 -Wall -Wextra /tmp/combined.cpp -o /tmp/combined
/tmp/combined
```

`template.cpp` は提出用テンプレート、`tests/` は決定的テストとランダムテストです。

性能比較の入力・実行手順・測定結果は [docs/performance.md](docs/performance.md) を参照してください。`tools/benchmark_performance.cpp` で同じ入力を再測定できます。
Wavelet Matrix・Mo・素因数分解の追加高速化は [docs/wavelet-performance.md](docs/wavelet-performance.md) にまとめています。再測定には `tools/benchmark_wavelet.cpp` を使います。
SMAWK・Li Chao Tree・セグメント木・二部マッチングの追加高速化は [docs/more-performance.md](docs/more-performance.md) にまとめています。再測定には `tools/benchmark_more.cpp` を使います。
