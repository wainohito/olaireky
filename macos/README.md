# Olaireky for macOS

<img src="icon/preview-mac.png" width="128" alt="Olaireky のアイコン：開いた台帳に、受信と送信のバーと推移のグラフ">

どのアプリが、どこと、どれだけ通信したかを、1 時間〜30 日の期間で見る画面です（仕様は [../olaireky.md](../olaireky.md)）。

記録は WhiteGate Lite のサービス **whitegated** が行います（§3.1）。Olaireky.app は見るときだけ起動し、
whitegated のソケット（`/var/run/whitegate.sock`）から `GetTraffic`・`GetTrafficSeries` で読みます。

## 入れる

`make pkg` で `.build/pkg/Olaireky-版.pkg` ができます（Intel と Apple シリコンの両方。ad-hoc 署名なので、
最初は「システム設定 → プライバシーとセキュリティ → このまま開く」が要ります）。

| 場所 | 何か |
|---|---|
| `/Applications/Olaireky.app` | 画面（見るときだけ起動） |
| `/usr/local/libexec/whitegate/whitegated` | 記録をするサービス（root、Mac の起動時に動く） |
| `/usr/local/bin/whitegatectl` | コマンド（`whitegatectl traffic 24h` など） |
| `/Library/Application Support/WhiteGate/traffic.sqlite` | 記録（root だけが読める） |

whitegated は WhiteGate Lite と共通です。インストーラーは、入っている whitegated が古いか、無いときだけ入れます
（同じか新しい版ならそのまま使う）。whitegated のソースは WhiteGate のリポジトリ（`WHITEGATE` で場所を指定、
既定は `../../whitegate/whitegate/macos`）から `make daemon-pkg` で作ります。

取り除くとき：`sudo /usr/local/libexec/whitegate/uninstall --app olaireky`
（WhiteGate Lite も入っていれば whitegated と記録は残します。`--keep-log` で記録を残す）

## 作る・動かす（開発）

```sh
# 1. 通信量を記録する whitegated（WhiteGate 0.3.0 以降）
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

## アイコン

開いた台帳。左のページに受信（青）と送信（橙）のバーを大きい順に、右のページに推移の柱、綴じ目にしおり。
WhiteGate Lite と同じ紺の角丸の地にのせている。`cd icon && swift make-icon.swift && iconutil -c icns Olaireky.iconset`
で描き直す（線と塗りだけで描いているので、フォントは使っていない）。

## ライセンス

macOS 版（このディレクトリ）は GPL-3.0（[LICENSE](LICENSE)）。Olaireky のほかの部分（Linux・GNUstep 版）は MIT（[../LICENSE](../LICENSE)）。
