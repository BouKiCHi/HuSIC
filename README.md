# HuSIC

HuSICは、PCエンジン／TurboGrafx-16向けのMMLコンパイラと再生ドライバです。MMLで書いた曲を、HES形式の音楽ファイルや、プレイヤー付きのPCE ROMに変換できます。

## 0.50の主な変更

**HuSIC 0.50** の Windows 用ZIPは [GitHub Releases](https://github.com/BouKiCHi/HuSIC/releases) から入手できます。

- **ノイズエンベロープ**：E/Fトラックで、1音の途中でも波形とノイズを切り替えられます。`@N` で定義し、`@@n` で呼び出します。
- **ROMプレイヤー**：6トラックの演奏状態と、選んだトラックの鍵盤を表示します。左右でトラックを選び、SELECTで音量・パン・波形番号などの詳細を表示できます。

## Windowsで最初のROMを作る

Windows用ZIPを展開するか、リポジトリ一式を取得します。MMLからPCE ROMを作るだけなら、同梱の `hmckc.exe` と `pceas.exe` を使うので、HuCを別途ビルドする必要はありません。旧版にEXEだけを上書きせず、`hescode` なども同じ版のものを使ってください。

リポジトリまたはZIPを展開したフォルダの直下から、コマンドプロンプトで次を実行します。

```bat
cd tests\rom-keyboard
..\..\songs\make_pce.bat selector.mml
```

生成された `selector.pce` をPCエンジンエミュレーターで開きます。**RUN** で再生、**左右** で表示トラックを切り替え、**SELECT** で鍵盤と詳細表示を切り替えます。Eトラックを選ぶと、2回目のGの途中でノイズに変わる様子を音と画面で確認できます。

HESを作る場合は、同じフォルダで `..\..\songs\make_hes.bat selector.mml` を実行します。鍵盤と詳細画面が付くのはPCE ROMです。

## ドキュメント

- [ノイズエンベロープの書き方](docs/noise-envelope.md)
- [ROMプレイヤーの操作と詳細表示](docs/rom-keyboard-prototype.md)
- [HuSICのMMLコマンド](docs/husic.txt)
- [hmckc（MMLコンパイラ）の説明](docs/hmckc.txt)
- [開発環境](docs/develop.md)・[技術資料](docs/husic_tech.md)
- [0.50のリリースノート](docs/release-0.50.md)・[これまでの変更履歴](docs/changelog.txt)
- [HuSICの使用条件](src/husic/LICENSE.txt)（同内容を [HuSIC説明書](docs/husic.txt) にも記載）
