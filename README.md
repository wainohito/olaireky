# Olaireky

<img src="macos/icon/preview-mac.png" width="112" align="right" alt="Olaireky のアイコン：開いた台帳に、受信と送信のバーと推移のグラフ">

**どのアプリが、どこと、どれだけ通信したか**を、あとから見返せるアプリです。
名前は「往来歴（おうらいれき）」から。macOS、Debian（ZacOS 9）、NextSpace-J で動きます。

<img src="docs/images/macos.png" width="1000" alt="Olaireky の画面（macOS）：アプリごとの受信・送信の量と、おもな通信先">

## 何の役に立つの？

パソコンの中では、ブラウザ以外にも、更新の確認、時刻合わせ、近くの機器探しなど、たくさんのプログラムが
知らないうちに通信しています。Olaireky はそれを **「どのアプリが」「どこと」「どれだけ」** の一覧にして、
過去 1 時間から 30 日まで、ひと目で見られるようにします。

- **見覚えのない通信を見分ける手がかりになります。**
  「知らないプログラムが、知らない相手と、思ったより多く通信している」といったことに気づけます。
  相手の名前（`github.com` など）、量、使ったポート（Web、メール、時刻合わせ…）、いつ通信したか（推移）が
  そろうので、それが**ふつうの動きなのか、気にすべきものなのか**を判断する材料になります。
- **止めるための情報がそろいます。**
  止めたい通信が見つかったら、同じ記録を使う [WhiteGate](https://github.com/wainohito/whitegate)
  （アプリごとに通信を許可・拒否するファイアウォール）で止められます。Olaireky に出ている
  **アプリの名前と通信先**が、そのまま WhiteGate で選ぶものです。
- **通信量の多いアプリがわかります。** 回線の量に限りがあるとき、どこで使っているかを確かめられます。

Olaireky 自身は見るだけのアプリで、通信を止めたり、記録を外へ送ったりはしません。
記録はこのコンピュータの中だけに残ります。

## 画面の見方

![画面の各部に番号をつけた説明図](docs/images/guide.png)

| | 何か | 見方 |
|---|---|---|
| ① | **期間** | 直近 1 時間・24 時間・7 日・30 日から選びます。 |
| ② | **表示** | 「アプリ別」はアプリが 1 行。「通信先別」は通信の相手が 1 行で、そこと通信したアプリが並びます。 |
| ③ | **このコンピュータの中も含める** | ふだんはオフです。同じコンピュータの中のプログラムどうしの通信は、外への通信ではないので数えません。 |
| ④ | **合計** | 期間全体の受信（↓）と送信（↑）。 |
| ⑤ | **アプリ**（または通信先） | 量の多い順。上位 20 行より下は「その他」にまとまります。 |
| ⑥ | **量のバー** | **青が受信、橙が送信**。長さは全部の行で同じ物差しなので、行どうしで比べられます。 |
| ⑦ | **受信・送信** | 実際の量。 |
| ⑧ | **推移** | 期間の中で、いつ通信したか。右端が今です。 |
| ⑨ | **おもな通信先**（または、おもなアプリ） | 量の多い相手と、その割合。 |
| ⑩ | **行を開いたところ** | 行をクリックすると、通信先ごとの量と割合が出ます。🌐 はインターネット、🏠 は家や会社の中のネットワーク（LAN）です。 |
| ⑪ | **ポート別** | どんな種類の通信か。443/tcp なら暗号化した Web、53 なら名前の問い合わせ（DNS）、123 なら時刻合わせ、など。 |
| ⑫ | **記録しているサービス** | 記録をしている whitegated の版と、whitegated 自身の負荷（CPU、メモリ）。 |

### 見かたの例

上の図では「（不明なプログラム）」の行を開いています。

1. **相手を見る**：`network-test.debian.org`（Debian がネットにつながっているかの確認）、
   `debian.map.fastlydns.net`（Debian のソフトの配布元）など。名前で調べると、何の相手かがわかります。
2. **量と種類を見る**：ほとんどが 80/tcp の Web で、量も 1 KB ほど。ほかは近くの機器探し（5353/udp）、
   時刻合わせ（123/udp）。**少しの量を、決まった相手と**なら、たいていは OS の決まった動きです。
3. **気になるとき**：知らない相手へ大きな量を送っている（橙のバーが長い）、夜中にずっと通信している（推移）など、
   説明がつかないときは、WhiteGate でそのアプリや相手を止めて、様子を見られます。

「（不明なプログラム）」は、とても短い時間で終わったため、どのプログラムかを確かめられなかった通信です。
「閉じたポートへの接続」は、外からこのコンピュータに来たけれど、誰も受け付けていなかった通信です。

### 通信先別

![通信先別の表示：相手ごとの量と、そこと通信したアプリ](docs/images/remote.png)

「表示：通信先別」にすると、相手ごとに並びます。ひとつの相手に、どのアプリが通信しているかがわかります
（上の図では、`debian.map.fastlydns.net` から apt が 119 MB を受信）。

### macOS では

一番上の画面が macOS 版です（開発に使っている Mac の、ある日の 24 時間）。読み方は同じで、たとえば：

- **Claude Code** と **ssh** は、受信より送信（橙）がずっと多い。コードを送ったり、仮想マシンへファイルを送ったりしているためで、使っている本人には説明がつきます。
- **天気** や **株価** などのアプリは、開いていなくても少しずつ通信しています（推移）。
- 黒い四角のアイコンは、画面を持たないプログラム（`curl`、`gh`、OS の部品など）です。名前で調べると何かがわかります。

説明のつかない送信が多いアプリがあれば、それが「調べる・止める」の候補です。

### NextSpace-J では

![NextSpace-J の Olaireky.app](docs/images/nextspace.png)

NextSpace-J（GNUstep）版は、同じ画面を NeXT の見た目で表示します。行をクリックすると開きます
（ウインドウが後ろにあるときは、1 回目のクリックでウインドウが前に出ます）。

## 入れる

記録は、WhiteGate のサービス **whitegated**（0.3.0 以降）が行います。Olaireky は、見るときにその記録を読むだけです。
macOS のインストーラーは whitegated も一緒に入れます（通信は止めません）。Debian・NextSpace-J では、
WhiteGate を「記録だけ」のモードにしておけば、通信を止めずに Olaireky だけを使えます。

ZacOS 9 JA では、1.18.58+ja1 から Olaireky が最初から入っています（アップデートでも入ります）。
WhiteGate が入っていないときは、Olaireky を開くとインストールを勧めるので、そこから入れられます。

ほかの OS では、Olaireky は[リリース](https://github.com/wainohito/olaireky/releases/latest)から、
Linux で必要な WhiteGate は [WhiteGate のリリース](https://github.com/wainohito/whitegate/releases/latest)からダウンロードできます。

| OS | Olaireky | WhiteGate |
|---|---|---|
| macOS 14 以降 | `Olaireky-版.pkg` | 要りません（.pkg に whitegated が入っています） |
| ZacOS 9・Debian 13 | `olaireky_版_amd64.deb`（i386・arm64 もあります） | `whitegate_0.3.0_amd64.deb` など |
| Debian 12（i386） | `olaireky_版.deb12u1_i386.deb` | `whitegate_0.3.0.deb12u1_i386.deb` |
| NextSpace-J | `olaireky-gnustep_版_amd64.deb`（arm64、Debian 12 の i386 もあります） | `whitegate_0.3.0_amd64.deb` など |
| Gershwin（NextBSD） | `olaireky-版-gershwin.pkg` | `whitegate-0.3.0-gershwin.pkg`（[入れ方](https://github.com/wainohito/whitegate/blob/gershwin/bsd/README.md)） |

```sh
# ZacOS 9・Debian 13（64 ビット）
sudo apt install ./whitegate_0.3.0_amd64.deb ./olaireky_0.1.2_amd64.deb
```

```sh
# Gershwin（NextBSD）
sudo pkg add whitegate-0.3.0-gershwin.pkg olaireky-0.1.2-gershwin.pkg
```

Mac の .pkg は Apple の開発者の署名がないので、最初は「開けません」と出ます。
**システム設定 → プライバシーとセキュリティ** の「このまま開く」を押して、もう一度開いてください。

ソースから作るときは：

| OS | 場所 | 作り方 |
|---|---|---|
| macOS 14 以降 | [`macos/`](macos/) | [macos/README.md](macos/README.md)。`make pkg` で whitegated も入ったインストーラーができます |
| Debian 13・ZacOS 9 | [`linux/`](linux/) | Qt 6 版。`cd linux && dpkg-buildpackage -us -uc -b` で `olaireky` パッケージ |
| NextSpace-J | [`gnustep/`](gnustep/) | GNUstep 版。`cd gnustep && dpkg-buildpackage -us -uc -b` で `olaireky-gnustep` パッケージ |
| Gershwin（NextBSD） | [`gnustep/`](gnustep/) | 同じ GNUstep 版。`sh gnustep/package-nextbsd.sh` で `olaireky-版-gershwin.pkg` |

Debian・NextSpace-J では、先に WhiteGate 0.3.0 以降を入れておいてください
（[WhiteGate](https://github.com/wainohito/whitegate) のリポジトリから作れます）。
入っていない、または止まっているときは、Olaireky の画面にそう出ます。
（Qt 版のパッケージは WhiteGate を「推奨」にしているので、WhiteGate なしでも入ります。）

管理者でない人が開くと、自分が動かしたプログラムの分だけが見えます。

## 仕組み

- macOS：whitegated が、macOS の通信の統計（NetworkStatistics）から、アプリごとの量を 10 秒ごとに集めます。
- Linux：whitegated が、Linux の接続の記録（conntrack）から、接続ごとの量を 10 秒ごとに集めます。
- 記録は 1 分ごとにまとめて SQLite に残します（分単位は 2 日、時間単位は 90 日、日単位は 2 年）。
- 詳しくは仕様書 [olaireky.md](olaireky.md) を見てください。

## ライセンス

MIT（[LICENSE](LICENSE)）。ただし macOS 版（[`macos/`](macos/)）だけは GPL-3.0（[macos/LICENSE](macos/LICENSE)）です。
