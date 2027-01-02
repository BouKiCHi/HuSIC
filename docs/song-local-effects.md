# 曲別の音色・エンベロープ

複数のMMLをまとめる際、各曲の音色番号をそのまま使用できる独立モードです。
従来の `-u` は全曲の定義を共有します。`-u -s` はMMLごとに定義を独立させます。

```bat
make_pce.bat first.mml second.mml
make_hes.bat first.mml second.mml
```

`make_pce.bat` と `make_hes.bat` は1曲なら従来どおり、2曲以上なら独立モードになります。定義を共有したい場合は `make_pce_share.bat` / `make_hes_share.bat` を使います（従来の `make_pce_multi.bat` / `make_hes_multi.bat` も共有モードの互換用バッチとして残しています）。

出力は先頭のMMLと同名の `.pce` / `.hes` です。コンパイラのみを実行する場合は `hmckc -i -u -s first.mml second.mml` とします。

- 波形、音色・音量・ピッチ・ノート・パン・ノイズエンベロープ、LFO、XPCMの定義を曲単位で保持します。共通定義を使う場合は各MMLから `#INCLUDE` してください。
- 選曲時に音色バンクを切り替えます。MML中の番号を振り直す必要はありません。
- 独立モードはA〜FのHuSIC用トラックと自動バンク割り当てを使用します。`NB` や `#SETBANK` による手動配置は自動割り当てに置き換わります。
- 曲ごとの音色データは最大7KBです。ROM消費量は共有モードより増加し、曲数上限は演奏・音色・PCMのバンク使用量に依存します。
- XPCMサンプルは1ファイル8KB以内です。4ビットと5ビットPCMが混在する複数曲は独立モードではコンパイルできません（PCMを使わない曲は混在可能）。
- 従来の単曲コンパイルおよび `-u` の共有モードは変更していません。

## 回帰テスト

Windowsでは `python tests/song-local/test_build_modes.py` をリポジトリ直下で実行すると、単曲・複数曲・共有モード、バンク切り替え、PCMの形式チェック、既存ROM保持を自動検証できます。

`tests/song-local` で以下を実行します。

```bat
..\..\songs\make_pce.bat square.mml saw.mml
..\..\songs\make_pce.bat low.mml high.mml
..\..\songs\make_hes.bat square.mml saw.mml
..\..\songs\make_hes.bat low.mml high.mml
```

- `square.pce` と `test-isolated.lua`：同じ0番の波形・音量・ノイズを持つ2曲について、選曲を往復してPSG書き込みと鍵盤表示を確認します。
- `low.pce` と `test-local-pcm.lua`：同じ0番のPCMが別サンプルになること、停止・再開でPCM位置が保持されることを確認します。
- HESはマルチトラック対応のHESプレイヤーで1曲目・2曲目を切り替え、曲ごとの音色やPCMが異なることを確認します。
- `low.pd4` と `high.pd4` はテスト専用の一定値PCMデータです。

- 全エフェクトの比較: `fxa.mml` と `fxb.mml` では波形、トーン・音量・ピッチ・ノート・パン・ノイズエンベロープとLFOを使用しています。独立モードのROMを `fx-local.pce` として保存後、それぞれ単曲で `fxa.pce`、`fxb.pce` を生成し、`compare_effects.py <test_rom.py> <MesenCore.dll>` でPSGレジスタ状態を120フレームずつ比較できます。
