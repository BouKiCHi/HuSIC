# ピーク時の波形転送を短縮

直前の [PCMタイマー短縮版](pcm-idle-timing.md) と比較した。
6音同時で最も重いVBlank割り込みを命令アドレスで集計すると、32点の
波形を送る `_snd_chg` が最大だった。直前版のピーク155,302サイクル中、
同ルーチン内の命令は44,838サイクル（呼び出し先の命令は別集計）。
この譜面では、6トラックの初回波形転送が集中したフレームだった。

Cの汎用pokeと16ビットのカウンターを毎回通さず、8ビットの添字で32点を
PSGへ直接送る。チャンネル選択、書く値と順序、波形転送前後の音量操作は
変更しない。ソースCと配布側のアセンブリを両方更新した。
PCMと並行する場合は転送が早まるとPCM割り込みとの順序に影響したため、
XPCMデータを含むコンパイル結果では従来経路をそのまま使う。
hmckcが出力するXPCM記述子テーブルの直後に曲テーブルがあるので、
両方のバンク・アドレスが同じ（記述子なし）ビルドだけ高速化する。

## 結果

- 6音同時（120/180/240 BPM）のHESピークは **155,302 → 108,568サイクル**
  （約30%減）。180 BPMの10秒合計は約0.28%減。主な効果は初回ピーク。
- 曲中で波形を頻繁に交互切り替えする `wave-change` ではピークが
  63,558 → 47,980、VBlank合計が5,562,100 → 5,242,751（約5.7%減）。
- 13ケースすべてで、PSGレジスターへの書き込み順と値は直前版と一致。
  4/5ビットPCMとLFOの3ケースでは音声データも完全一致した。
  残り10ケースではPCMに差があるため、ビット一致を要求する比較は
  失敗扱いのまま。音が同じと断定するものではない。
- 鍵盤デモと波形切り替えROMをMednafen 1.32.1で起動・再生し、
  波形切り替えROMはSELECT詳細画面で波形0/1の交互切り替えも確認。
  4/5ビットPCMのPCE ROMは前回動作確認した版のROMとバイト一致した。
  実機は未確認。

[比較CSV](vblank-wave-upload.csv) /
[6音ピーク・前](vblank-six-tracks-base.csv) /
[6音ピーク・後](vblank-six-tracks-new.csv)

## 命令単位の計測を再現

```sh
HUSIC_REFERENCE=9fceb44e44fe86b943c7a711239dc9d13a01d4f9 \
HUSIC_FIXTURE=six-tracks HUSIC_DIAGNOSTICS=/tmp/husic-detail \
bash tests/driver-perf/compare.sh /tmp/husic-summary.csv
python3 tests/driver-perf/summarize-pc.py \
  /tmp/husic-detail/base-six-tracks.sym /tmp/husic-detail/base-six-tracks.pc
```

後者はアセンブラが出したバンクとルーチン入口を基準に集計する。
`new-six-tracks` に置き換えると候補側を表示する。
命令単位フックは一時コピーのGMEだけに入れ、ROMを改変しない。
