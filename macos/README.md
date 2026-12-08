# Olaireky for macOS

どのアプリが、どこと、どれだけ通信したかを、1 時間〜30 日の期間で見る画面です（仕様は [../olaireky.md](../olaireky.md)）。

記録は WhiteGate Lite のサービス **whitegated** が行います（§3.1）。Olaireky.app は見るときだけ起動し、
whitegated のソケット（`/var/run/whitegate.sock`）から `GetTraffic`・`GetTrafficSeries` で読みます。

## 作る・動かす

```sh
# 1. 通信量を記録する whitegated（WhiteGate のブランチ macos-traffic）
cd ../../whitegate/whitegate/macos && make && sudo make install
# 2. Olaireky.app
cd - && make run
```

ほかのソケットにつなぐときは `WHITEGATE_SOCKET=/path/to/sock`（`whitegated --user` で試すとき）。

## 画面

- 期間（1時間・24時間・7日・30日）、アプリ別・通信先別、「この Mac の中も含める」。選んだものは次回も使う。
- 1 行 1 アプリ（または通信先）。バーは全行共通の長さで、青が受信、橙が送信。
  右に、期間の推移（スパークライン）と、主な通信先（またはアプリ）の割合。
- 行をクリックすると、通信先（またはアプリ）ごとの量と、ポート別の割合を開く。
- 上位 20 行のあとは「その他」にまとめる。
- 下に whitegated の版と、whitegated 自身の負荷（CPU、メモリ）。

起動時の引数で選べる（UserDefaults）：`open Olaireky.app --args -span 1h -by remote -inside YES`。
