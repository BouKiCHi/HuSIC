# HuSIC 0.50

PCエンジン／TurboGrafx-16向けのMMLコンパイラと再生ドライバの更新です。

## 変更点

- E/Fトラックにノイズエンベロープを追加。MMLの `@N` で定義し、`@@n` で呼び出します。1音の途中でも波形とノイズを切り替えられます。
- PCE ROMのプレイヤーに6トラックの点灯と鍵盤を追加。左右で表示トラックを選び、SELECTで音量・パン・波形番号や診断値を確認できます。
- Windows用の `hmckc.exe` と `hmckc_j.exe` をMinGW-w64で更新しました。従来どおり32ビット x86 向けです。

## 最初に試す

Windows用ZIPを展開し、[READMEの手順](../README.md#windowsで最初のromを作る)で `tests/rom-keyboard/selector.mml` をビルドします。ZIPにはビルド済みのサンプル `selector.pce` も入っています。旧版のEXEだけを差し替えず、一式を同じ版に揃えてください。

プレイヤー付きのサンプルをエミュレーターで開き、RUNで再生します。右・左でトラックを選択、SELECTで詳細表示と鍵盤表示を切り替えます。

## 確認した範囲

- Windowsのクリーンなチェックアウトで、同梱バッチからPCE ROMを生成。
- Mednafenでサンプルを起動し、左右・SELECTで表示を切り替えても演奏が続くことを確認。
- 既存8サンプルは、同じFFmpeg/libgmeでHESを最大10秒ずつデコードし、基準版 `94c7f91` とPCMが一致。PCエンジン実機は未確認です。

[ノイズエンベロープ](noise-envelope.md)・[ROMプレイヤー](rom-keyboard-prototype.md)・[開発時の検証記録](release-0.50-candidate.md)・[使用条件](../src/husic/LICENSE.txt)
