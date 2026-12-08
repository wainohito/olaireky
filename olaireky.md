# 通信モニタ 仕様書(ドラフト)

作成日: 2026-12-08 / 状態: ドラフト / 対象OS: Debian 13・macOS・RenkuOS

【案】と書いた項目は、ここまでの相談を元にした提案で、まだ決定していません。

名称は往来歴からとって　Olaireky とする。

## 1. 目的

自分のマシンで、どのアプリが・どこ向けに・どれだけ・何のプロトコルで通信しているかを記録し、グラフで可視化する個人向けツール(ntopのアプリ別版のイメージ)。

既存ツールでは条件を満たせなかったため自作する。

- Portmaster: macOS非対応。ネットワーク履歴や帯域の追跡は有料プラン側の機能のようで、無料版では履歴が見られない
- OpenSnitch(Linux): 接続の記録はできるが、バイト量が出ない
- Little Snitch(macOS): 希望に一番近いが、多機能すぎる
- Sniffnet: 軽量で両OSに対応するが、アプリ別に見られない(プロセス認識は未実装とされていた。現状は未確認)
- bandwhich / nethogs: リアルタイム表示のみで履歴が残らない

## 2. 要件

### 2.1 記録する項目

- 時刻
- アプリ(名前・識別子・アイコン)
- 通信先(IPアドレス、取れればホスト名、ポート)
- プロトコル(TCP/UDP。アプリ層はポート番号からの推定でよい)
- 送受信バイト数

### 2.2 優先したいこと

- 「接続先の記録」と「データ量の履歴」の両方を残す
- 一覧性を重視した、コンパクトな表示にする

### 2.3 非目標【案】

多機能にしないため、通信のブロックや許可ルール、確認ダイアログ、VPNなどの制御機能は持たない。監視と可視化だけに絞る。

### 2.4 その他の方針【案】

- データはローカルにだけ保存する。外部へは送らない
- 通信先のホスト名履歴は機微な情報になりうるため、保存期間を設定できるようにする

### 2.5 負荷の最小化【案】

- 常駐するのは収集部だけにする。表示部は見るときだけ起動する
- 外部コマンド(nettop、ss など)を定期的に起動せず、各OSのネイティブAPIを直接呼ぶ
- 取得間隔は数秒〜10秒程度から始め、変化のあった接続だけを記録する
- メモリ上で差分を集計し、SQLiteにはまとめて書き込む(WAL)
- 自分自身のCPU使用率とメモリ使用量を計測できるようにし、目標値(例: CPU常時1%未満)は実測してから決める

## 3. 全体構成【案】

次の3つに分ける。収集部と表示部はOSごとに作り、全OSで共通にするのは保存部のスキーマだけにする。

1. 収集部(OSごと): 各OSのネイティブAPIを直接呼び、アプリ別の接続情報とバイト数を定期的に取得する常駐プロセス。外部コマンドは使わない
2. 保存部(共通スキーマ): SQLiteに記録する。スキーマは全OSで共通
3. 表示部(OSごと): ネイティブUIで、保存部のSQLiteを読んで表示する。画面の構成は全OSで共通にする。常駐させず、見るときだけ起動する

### 3.1 macOS: 収集部は whitegated を使う(2026-12-08 決定)

macOSでは収集部を新しく作らず、WhiteGate Lite(`../whitegate/macos`)の常駐サービス whitegated に通信量の記録を足して使う。Olaireky のインストーラーは whitegated を同梱する。WhiteGate 側でも、あとで量を表示したくなったときに同じデータを使える。

whitegated がすでに持っているもの(2026-12-08 時点、0.2.x):

- NetworkStatistics(非公開)による全プロセスの通信の通知。root の LaunchDaemon で動く(`Sources/CNStat`)
- アプリの特定: epid、responsible pid、XPCサービスを親の .app にまとめる処理、コード署名の識別子(`WGCore/AppInfo.swift`)
- ホスト名: libpcap で DNS の応答、TLS の SNI、QUIC の Initial を読む(`Sources/CNames`)
- 通信先の分類: インターネット、LAN、仮想マシン、この Mac の中、内部の部品(`WGCore/Addr.swift`、`Known.swift`)
- Unix ソケットの JSON API(`/var/run/whitegate.sock`)。`getpeereid` で相手を確かめ、管理者でない人には自分のプロセスの分だけを見せる

whitegated に足すもの【案】:

- 通信量の集計: 接続ごとの rx/tx の差分を、1分単位で次の組に加算する。アプリ、プロトコル、通信先(ホスト名、無ければIP)、ポート、場所
- SQLite への保存: `/Library/Application Support/WhiteGate/traffic.sqlite`(root だけが読める、WAL)。スキーマは §5 の共通スキーマにそろえる
- API に読み出し用のメソッドを足す(例: `GetTraffic(期間, 単位, 切り口)`、`GetTrafficSeries`)。権限は既存の読み出しと同じ扱いにする
- API に、機能の有無と版を返す項目を足す(`GetStatus` に `features: ["traffic"]`、`api: 2` など)
- 自分自身の CPU とメモリの記録(§2.5)

表示部(Olaireky.app)は SQLite を直接読まず、このソケット API で読む【案】。DB を root 専用のままにでき、管理者でない人への絞り込みも whitegated 側で一か所にできるため。Debian 版も同じ方針にした(§3.2)。

#### 確かめたこと(2026-12-08、macOS 15.8.2、Intel)

- 一般ユーザーのままでも NetworkStatistics は動くが、見えるのは自分のプロセスだけ(root ならすべて。WhiteGate の試作結果)
- 接続が終わる直前に、最後の説明として最終のバイト数が届く。こちらから問い合わせなくても届いた。ローカルの 5MB の取得では rx=5000204、https://www.apple.com/ の取得(本文 253KB)では rx=259348
  - 数えるのは TCP の中身のバイト数。HTTP や TLS の上乗せ分は含むが、IP と TCP のヘッダは含まない
  - 続いている接続は、定期的に問い合わせて差分を取る(whitegated は 10 秒ごと)
- 宛先を固定していない UDP(QUIC など)は、通信先が空(`[::]:0`)のことがある

#### whitegated の同梱とインストール【案】

「入っていなければ入れる、入っていればそのまま使う」を基本とし、次の点を加える。

- 版の比較: 入っている whitegated が通信量の記録に対応していない(古い)ときは、同梱の版に入れ替える。新しい版や同じ版が入っていれば、そのまま使う。この Mac に入っている 0.2.0 は通信量の記録に未対応なので、入れ替えの対象になる
- パッケージを分ける: いまの WhiteGate Lite の .pkg は、アプリとデーモンが1つのパッケージ(`org.whitegate.WhiteGateLite.pkg`)になっている。これを「whitegated(デーモン、plist、whitegatectl)」と「WhiteGate Lite.app」の2つに分ける。Olaireky の .pkg は、デーモンのパッケージと Olaireky.app を含める。デーモンを入れるかどうかは、distribution.xml の JavaScript でパッケージの記録(receipt)の版を見て決める
- 取り除くとき: whitegated は、WhiteGate Lite と Olaireky の両方が無くなったときだけ取り除く。いまの WhiteGate Lite の uninstall.sh は、無条件で whitegated と記録を消すので、直す必要がある。記録(traffic.sqlite)を消すかどうかも、同じ考え方にする
- 制御の機能: whitegated は外からの受け付けの管理(pf)を持つが、初期値はオフで、Olaireky からは操作しない(§2.3 の非目標のまま)
- ライセンス: whitegated(`macos/`)は GPL-3.0。Olaireky は MIT、ただし macOS 版(`macos/`)だけ GPL-3.0 とする(2026-12-08 決定)。.pkg はインストーラーで macOS 版のライセンスを示す。同梱する .pkg には、whitegated のソースの場所を書く

### 3.2 Debian: 収集部は Linux 版の whitegated を使う(2026-12-08 決定・実装)

Debian でも収集部を新しく作らず、WhiteGate(`../whitegate`、Linux 版)の常駐サービス whitegated に通信量の記録を足した(WhiteGate 0.3.0)。Olaireky の deb は `whitegate (>= 0.3.0~)` に依存する。ただし Qt 版(ZacOS 9 など)は 0.1.2 から推奨(Recommends)にした。ZacOS 9 JA はアップデートで Olaireky を入れるので、WhiteGate を削除した人のアップデートが依存で失敗しないようにするため。WhiteGate が無いか古いときは、起動時に一度だけダイアログで勧め、ZacOS 9 JA なら `zacos9-update --whitegate` でインストールする(2026-12-08 決定)。

- 量の取り方: conntrack(netfilter の接続追跡)。`nf_conntrack_acct=1` にして、10秒ごとに IPv4・IPv6 の接続表を読み、接続ごとの送受信バイトの差分を足す。接続の始まりと終わり(NEW・DESTROY)は libnetfilter\_conntrack のイベントで受ける
  - 接続は conntrack の ID ではなく元の向きの組(プロトコル、送信元、送信元ポート、宛先、宛先ポート)で見分ける。DESTROY のイベントは ID が変わることがあるため
  - 読む前にたまったイベントを先に処理し、表に見えなくなった接続も1回分は残す(終わりの分を二重に数えないため)
  - 数えるのは中身のバイト数にそろえる(macOS と同じ)。conntrack のバイト数から、パケットごとの IP ヘッダ(IPv4 20、IPv6 40)と TCP 32・UDP 8 を引く。生のカウンタの差分で計算する
  - whitegated が起動したときにすでにあった接続は、起点として数えない
- アプリの特定: まず WhiteGate が接続を許したときのプロセスの記録を使う。無ければ、初めてバイトを数えるときに sock\_diag でソケットの持ち主を引く(完全一致の問い合わせだけ、軽い)。このコンピュータの中の接続は、始まりのイベントで引く(1回の読み取りで200件まで)
  - 100ms 以内に終わるようなプログラムは、特定できずに「不明なプログラム」になることがある(WhiteGate の既存の動きと同じ)
- 保存: `traffic.sqlite`。表の作りと残す期間は macOS と同じ(§5)。apps 表だけ Linux 向けの列(実行ファイル、.desktop、アイコン、パッケージ、systemd のユニット)にした。集計は SQL の GROUP BY
- API: D-Bus(システムバス、`org.whitegate.Daemon1`)に `GetTraffic(s)→s` と `GetTrafficSeries(s)→s`(引数も答えも JSON、macOS のソケット API と同じ形)。`GetStatus` に `api: 2`、`features: ["traffic"]`、`usage`(CPU、メモリ、接続の数)。管理者(root と sudo グループ)はすべて、ほかの人は自分の uid の分だけ見える(`only_yours`)。`ClearLog` は通信量の記録も消す
- コマンド: `whitegatectl traffic [1h|24h|7d|30d] [apps|hosts] [--inside]`
- このコンピュータの中の通信: ループバックの接続も1回だけ数える(macOS とは数え方が少し違う)。表示部の初期値では「このコンピュータの中」を含めない

確かめたこと(ZacDev、Debian 13):HTTPS で本文 138,611 バイトの取得が 145,630 バイト、ループバックの 20MB の転送が 20,000,008 バイトと記録された。38MB の取得は TIME\_WAIT が切れたあとも1回だけ数えた。1回の読み取りは約 7ms。

## 4. OSごとの収集方式

| OS | 収集方法(ネイティブ) | 取れるもの | 注意点 |
| --- | --- | --- | --- |
| macOS | whitegated(WhiteGate Lite)の収集を使う(§3.1)。中身は非公開の NetworkStatistics.framework で、通信量もこれで取れる。libproc は pid から実行ファイルをたどる用途だけに使う。公式の代替は Network Extension | ① アプリ・アドレス・状態 ② プロセス別・接続別のバイト数 | 量を取る公開APIはない。NetworkStatistics は非公開のため、OS更新で動かなくなる恐れがある。Network Extension は権限の設定が重い。nettop の定期起動は高CPUになった報告がある |
| Debian 13 | whitegated(Linux 版 WhiteGate)の収集を使う(§3.2)。量は conntrack の接続ごとのカウンタ、プロセスは WhiteGate の記録と sock\_diag | 接続ごとの送受信バイト数(TCP・UDP とも)・通信先・プロセス | conntrack のバイト数はヘッダを含むため、パケット数から差し引いて中身にそろえる。ごく短いプログラムは特定できないことがある |
| RenkuOS(Haiku系) | カーネルのソケット情報取得を直接呼び、定期的に記録する(netstat -p と同じ仕組み) | アプリ・プロトコル・アドレス・状態 | 量は取れない(下記)。privateヘッダ経由で、公開APIではない |

### RenkuOSのデータ量について

ソケット情報にあるのは送受信キューのサイズだけで、累積バイト数はない。また、この取得処理はprivateヘッダ経由で、公開APIではない。

量を取る方法は2つある。

1. ユーザーランドでパケットを集計し、接続一覧と突き合わせる(Haikuで使えるキャプチャ手段は未確認)
2. ネットワークスタック(カーネルアドオン `src/add-ons/kernel/network/stack`)で、ソケットごとに送受信バイトの累積カウンタを足して取得情報に出す。確実だが改造が必要

まず接続の記録だけを作り、量は後から足す。

## 5. データモデル【案】

- apps: アプリの一覧(id、名前、識別子、アイコン参照)
- samples: 一定間隔ごとの記録(時刻、app\_id、プロトコル、ローカルポート、通信先アドレス、通信先ホスト名、通信先ポート、受信バイト差分、送信バイト差分、取得間隔)
- rollups: 時間別・日別の集計(長期保存用)

RenkuOSの第1段階では、バイト数の列は空(NULL)にしておく。

macOSの実装(whitegated の traffic.sqlite、2026-12-08)では、次のように変えた。

- samples は接続ごとではなく、「1分 × アプリ × プロトコル × 向き × 通信先 × 通信先ポート」を1行にまとめて加算する(minutes 表)。ローカルポートと取得間隔の列は持たない(間隔は表ごとに固定)
- 通信先は、分かればホスト名(DNS・TLS・QUIC)、なければIPでまとめる。IP、ホスト名、その取得元、場所(インターネット/LAN など)は列として添える
- rollups は hours 表と days 表(日は現地時間の1日)。minutes 表と同じ列にする
- apps は「アプリ × 動かしたユーザー」を1行にする(管理者でない人には自分の分だけを見せるため)
- 残す期間: 分は2日、時間は90日、日は2年
- usage 表に、収集部自身の CPU とメモリを1分ごとに残す

Debian の実装(Linux 版 whitegated、2026-12-08)も同じ表と期間にした。apps 表の列だけ、実行ファイル、.desktop、アイコン、パッケージ、systemd のユニットにしている。

## 6. 表示画面

### 6.1 方針

- 1画面で全体を見渡せるコンパクトさにする
- アプリのアイコンと通信先ごとの量を、バーで一目で比べられるようにする
- 量の多い上位N件だけを表示し、残りは「その他」にまとめる

画面の構成と表示内容は全OSで共通にし、描画はOSごとのネイティブUIで行う。

macOSでは、WhiteGate Lite(同じ whitegated を使う)と見た目・言葉づかい・操作をそろえ、行き来しても違和感が少ないようにする。ただし見やすさを優先し、そろえることは制約にしない(2026-12-08)。

### 6.2 レイアウト【案】

```
[期間: 1h | 24h | 7d | 30d]   [表示: アプリ別 | 通信先別]   合計 ↓1.2GB ↑230MB
----------------------------------------------------------------------
[icon] Firefox   ██████████░░ ↓820MB ↑45MB  ▁▃▇▅▂  cdn… 55% / video… 20% / 他
[icon] Mail      ███░░░░░░░░░ ↓210MB ↑30MB  ▁▁▃▂▁  imap… 80% / smtp… 15% / 他
[icon] Steam     ██░░░░░░░░░░ ↓120MB ↑ 2MB  ▇▁▁▁▁  cdn… 90% / 他
```

- 1行1アプリで、行の高さは小さく抑える
- バーは送受信を色分けする。長さは全行共通のスケールにし、数値も併記する
- 行ごとに小さな時間推移(スパークライン)と、主な通信先の内訳を出す
- 行を展開すると、通信先別・プロトコル別の量が見られる
- 「通信先別」に切り替えると、行が通信先になり、そこへ通信しているアプリのアイコンを小さく並べる

### 6.3 アイコンの取得

表示部がOSごとのネイティブAPIで取得する。取れない場合は、頭文字を使った代替アイコンを出す。

- macOS: アプリバンドルのアイコン(NSWorkspace)
- Debian: .desktop ファイルのIconを、アイコンテーマから引く(Qt 版は QIcon、GNUstep 版はアイコンのディレクトリを直接探す)。無いときは空けておく
- RenkuOS: 実行ファイルのアイコン(HVIF)をそのまま表示する

## 7. 開発の進め方【案】

着手するOSの順番は未決定。機能の段階としては次の順を想定する。

1. 共通スキーマを決め、最初に作るOSの表示部をダミーデータで作って画面を固める
   - macOS(2026-12-08): ダミーデータではなく whitegated の実データで、`macos/` に Olaireky.app を作った。§6.2 のレイアウト(期間、アプリ別・通信先別、共通スケールのバー、スパークライン、主な内訳、行の展開、その他)を実装済み
2. そのOSの収集部をつなぐ
   - macOS(2026-12-08): インストーラー(`make pkg`)。whitegated 0.3.0 を同梱し、古いときだけ入れる。取り除きは `uninstall --app olaireky`(§3.1 のとおり、両方のアプリが無くなったときだけ whitegated を消す)。実機で、入れる・Olaireky だけ取り除く・入れ直す、を確かめた
3. 残りのOS(macOS / Debian)の収集部と表示部を足す(画面は最初のOSに合わせる)
   - Debian(2026-12-08): 収集部は WhiteGate 0.3.0 の whitegated(§3.2)。表示部は2つ作った。どちらも macOS 版と同じ画面で、それぞれのデスクトップの見た目に合わせた
     - `linux/`: ZacOS 9 向けの Qt 6 Widgets 版(Platinum の見た目)。deb は `olaireky`
     - `gnustep/`: NextSpace-J 向けの GNUstep 版 Olaireky.app(NeXT の見た目、GIO で D-Bus を読む)。deb は `olaireky-gnustep`
     - ZacDev と NSJ で deb を作って入れ、アプリ別・通信先別・行を開いたところを確かめた
4. RenkuOSで接続の記録を実装する(収集部と表示部)
5. RenkuOSでバイト計上(スタック改造など)を足す

## 8. 未決事項・要確認

- ~~最初に作るOS~~ → macOS(2026-12-08)
- 実装言語とUIツールキット(macOSはSwift、RenkuOSはC++とHaikuのInterface Kitを想定)。~~Debian~~ → Qt 6 Widgets(C++)と GNUstep(Objective-C)の2つ(2026-12-08)
- ~~ZacOS 9 で追加パッケージなしに Qt 6 のアプリを動かせるか~~ → Widgets と DBus だけを使い、SQLite は whitegated 側で読むので QtSql は不要(2026-12-08)
- ~~macOSで量を取る方法~~ → NetworkStatistics。whitegated に記録を足す(§3.1、2026-12-08)
- ~~whitegated の API に足すメソッドの形と、traffic.sqlite のスキーマ~~ → GetTraffic・GetTrafficSeries(JSON)、§5 の表(macOS・Debian とも、2026-12-08)
- ~~WhiteGate Lite の .pkg の分割と、uninstall.sh の直し~~ → whitegate 0.3.0 で済み(2026-12-08)
- WhiteGate Lite と Olaireky の両方が同じ whitegated を使う間の、版の上げ方(APIの互換性)
- ~~Debianで eBPF に切り替える時期と、root権限の扱い~~ → eBPF は使わず conntrack。whitegated(root の常駐サービス)が集め、表示部は D-Bus で読む(2026-12-08)
- 各OSの取得APIの実機確認(macOSのlibproc、Debianのsock\_diagなど)
- RenkuOSでSQLiteを使えるか
- Haikuで使えるパケットキャプチャ手段があるか
- RenkuOSで通信制御の機能にもスタックを改造するなら、バイト計上を同時に入れるか
- 負荷の目標値(CPU・メモリ)と、その計測方法
- データの保持期間と、集計(rollup)のタイミング
