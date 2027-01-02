# HuSIC

HuSICは、PCエンジン／TurboGrafx-16向けのMMLコンパイラと再生ドライバです。MMLで書いた曲を、HES形式の音楽ファイルや、プレイヤー付きのPCE ROMに変換できます。

## 0.53の主な変更

Windows用ZIPは [GitHub Releases](https://github.com/BouKiCHi/HuSIC/releases) から入手できます。

- **曲選択と再生操作**：PCE ROMに曲名一覧を追加。IまたはRUNで再生、RUNで一時停止・再開、Iで先頭から再生、IIで選曲画面に戻ります。
- **曲ごとの音色定義**：複数のMMLを1つのPCE/HESにまとめるとき、波形・エンベロープ・XPCMなどを曲単位で独立させられます。
- **ビルドバッチ**：複数曲指定時は独立モードを標準とし、共有モードも利用できます。

詳しくは [0.53のリリースノート](docs/release-0.53.md) を参照してください。

0.52で追加された次の機能も引き続き使えます。

- **ROMプレイヤー**：o0〜o8の全9オクターブを3段の鍵盤で表示し、6トラックの発音を同時に確認できます。各トラックの音名・音量・休符・ノイズ・PCMの状態も表示します。SELECTで詳細画面に切り替え、左右で対象トラックを選べます。

詳しくは [0.52のリリースノート](docs/release-0.52.md) を参照してください。

0.51で追加された次の機能も引き続き使えます。

- **MMLマクロ**：`$b` などの旧式1文字マクロと、`#DEFINE` / `${名前}` による名前付きマクロに対応。別のプリプロセッサは不要です。
- **再生処理の高速化**：PCM非再生時のタイマー割り込みを約17%短縮。6音同時の波形転送が集中する試験ではVBlankのピーク負荷を約30%削減しました。XPCMデータを含む曲は従来の波形転送経路を使います。
- **Windows用コンパイラ**：`hmckc.exe` / `hmckc_j.exe` をMSVCで32ビット x86 向けに更新しました。

高速化によってPSGへの書き込み時刻が変わるため、0.50と録音が完全一致しない場合があります。詳しくは [0.51のリリースノート](docs/release-0.51.md) を参照してください。

0.50で追加した次の機能も引き続き使えます。

- **ノイズエンベロープ**：E/Fトラックで、1音の途中でも波形とノイズを切り替えられます。`@N` で定義し、`@@n` で呼び出します。

## Windowsで最初のROMを作る

Windows用ZIPを展開するか、リポジトリ一式を取得します。MMLからPCE ROMを作るだけなら、同梱の `hmckc.exe` と `pceas.exe` を使うので、HuCを別途ビルドする必要はありません。旧版にEXEだけを上書きせず、`hescode` なども同じ版のものを使ってください。

リポジトリまたはZIPを展開したフォルダの直下から、コマンドプロンプトで次を実行します。

```bat
cd tests\rom-keyboard
..\..\songs\make_pce.bat selector.mml
```

生成された `selector.pce` をPCエンジンエミュレーターで開きます。**RUN** で再生、**SELECT** で鍵盤と詳細表示を切り替えます。詳細画面では **左右** で対象トラックを選びます。Eトラックは2回目のGの途中でノイズに切り替わります。全6トラックの同時表示は、同じ手順で `all-tracks.mml` をビルドして確認できます。

HESを作る場合は、同じフォルダで `..\..\songs\make_hes.bat selector.mml` を実行します。鍵盤と詳細画面が付くのはPCE ROMです。

複数のMMLを指定すると、PCE・HESともに曲ごとの音色やエンベロープを独立させて1つのファイルにまとめられます。

```bat
..\..\songs\make_pce.bat one.mml two.mml
..\..\songs\make_hes.bat one.mml two.mml
```

定義を共有する場合は `make_pce_share.bat` / `make_hes_share.bat` を使います。詳しくは [曲別の音色・エンベロープ](docs/song-local-effects.md) を参照してください。

## MMLマクロの使用例

旧式のMMLでは、1文字マクロをそのまま使えます。

```mml
$b v15 o3 c
$s v12 o3 d
A t120 l8 $b4$s$b$s8 L r1
```

新しく書くMMLでは、16進数表記との衝突を避けられる名前付きマクロを推奨します。

```mml
#DEFINE note v15 o3 c
A t120 l8 ${note}4 ${note}8 r8 L r1
```

詳しくは [MMLマクロの書き方](docs/mml-macro.md) を参照してください。

## ドキュメント

- [MMLマクロの書き方](docs/mml-macro.md)
- [ノイズエンベロープの書き方](docs/noise-envelope.md)
- [ROMプレイヤーの操作と詳細表示](docs/rom-keyboard-prototype.md)
- [曲別の音色・エンベロープ](docs/song-local-effects.md)
- [HuSICのMMLコマンド](docs/husic.txt)
- [hmckc（MMLコンパイラ）の説明](docs/hmckc.txt)
- [開発環境](docs/develop.md)・[技術資料](docs/husic_tech.md)
- [0.53のリリースノート](docs/release-0.53.md)・[0.52のリリースノート](docs/release-0.52.md)・[0.51のリリースノート](docs/release-0.51.md)・[0.50のリリースノート](docs/release-0.50.md)・[これまでの変更履歴](docs/changelog.txt)
- [HuSICの使用条件](src/husic/LICENSE.txt)（同内容を [HuSIC説明書](docs/husic.txt) にも記載）
