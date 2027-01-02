# HuSIC 0.53

PCエンジン／TurboGrafx-16向けのMMLコンパイラと再生ドライバの更新です。

## PCE ROMプレイヤー

- 曲名と曲番号を一覧表示。MMLの `#TITLE` がなければファイル名を表示します（半角ASCII最大24文字）。
- 方向キーで選曲し、IまたはRUNで再生します。
- 再生中はRUNで一時停止・再開、Iで先頭から再生、IIで選曲画面に戻ります。
- 0.52の9オクターブ鍵盤、6トラック同時表示と詳細画面は引き続き利用できます。

## 複数曲の音色を独立

複数のMMLをまとめる際、波形・音色・音量・ピッチ・ノート・パン・ノイズエンベロープ、LFO、XPCMの定義を曲ごとに独立させられます。別々に作ったMMLの音色番号を振り直す必要はありません。

Windowsのバッチは、1曲なら従来どおり、複数曲を指定した場合は独立モードで出力します。

```bat
make_pce.bat first.mml second.mml
make_hes.bat first.mml second.mml
```

定義を共有する場合は `make_pce_share.bat` / `make_hes_share.bat` を使います。従来の `make_pce_multi.bat` / `make_hes_multi.bat` も共有モードとして残しています。コンパイラでは `-u -s` が独立、`-u` が共有モードです。

独立モードはROM容量が増えます。各曲の音色データは7KB以内、XPCMサンプルは1ファイル8KB以内で、4ビットPCMと5ビットPCMを使用する曲は同じファイルに混在できません。手動のバンク指定は自動割り当てに置き換わります。詳しくは [曲別の音色・エンベロープ](song-local-effects.md) を参照してください。

## 確認した範囲

- Mesen 2.2.1で選曲、再生操作、独立した波形・音色・エンベロープ、PCMの切り替えを確認。
- 2曲について、6トラック分のPSGレジスター状態が単曲ビルドと120フレーム一致。
- Game Music Emuで既存12種類のHESの20秒間のPCM出力が0.52と完全一致。
- Windows用のPCE/HESビルド回帰テスト、英語版・日本語版hmckcのMMLマクロ回帰テスト（各21件）に合格。
- 長い演奏データのバンク切り替え、4/5ビットPCMの形式チェックとエラー時の既存ROM保持を確認。

実機での動作は未確認です。

## 試すには

Windows用ZIPのルートからコマンドプロンプトで実行します。

```bat
cd tests\song-local
..\..\songs\make_pce.bat square.mml saw.mml
..\..\songs\make_hes.bat square.mml saw.mml
```

生成された `square.pce` をエミュレーターで、`square.hes` を複数曲対応のHESプレイヤーで開きます。

[ROMプレイヤーの使い方](rom-keyboard-prototype.md)・[0.52のリリースノート](release-0.52.md)・[変更履歴](changelog.txt)・[使用条件](../src/husic/LICENSE.txt)
