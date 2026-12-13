# HuSIC 0.50 候補

この文書は `fix/noise-envelope` の候補版ノートです。正式リリースとタグ付けはまだ行っていません。比較基準は `master` の [`94c7f91`](https://github.com/BouKiCHi/HuSIC/commit/94c7f916c0df631e77a129cd632c56117886f764) です。

## 変更点

- E/F トラックにノイズエンベロープを追加しました。[MML の書き方と動作例](noise-envelope.md)を参照してください。定義は `@N`、呼び出しは `@@n` です。
- ノイズエンベロープ用の内部命令 `$E5` を既存のジャンプ表から分離し、`$E6` 以降の割り当てを変更しないようにしました。
- ノイズエンベロープを定義していない曲では、新しい処理は再生ドライバに組み込まれません。

## Linux で試す

GCC、Make、Git、Python 3、libgme 対応の FFmpeg を用意します。Linux で次の方法を確認しました。WSL でも同じコマンドを試せます。FFmpeg に `libgme` が表示されなければ、そのビルドでは HES のデコードができません。

```bash
ffmpeg -hide_banner -demuxers | grep libgme
bash tests/noise-envelope/check.sh
```

比較スクリプトはリポジトリ直下から実行します。基準版と作業中のソースを一時ディレクトリでビルドするため、比較基準のコミットが手元の Git 履歴に必要です。浅いクローンで基準が見つからない場合は、通常のクローンを使ってください。

検証用 MML を自分で HES と WAV にする場合も、リポジトリ直下から実行します。古い HuC 一式のビルドではなく、必要な `pceas` だけをネイティブで作るので、従来の `-m32` 用開発ライブラリは不要です。

```bash
make hmckc
mkdir -p src/huc/bin
make -C src/huc/src/mkit/as pceas CFLAGS='-O2 -fcommon' LDFLAGS=''
cp src/huc/bin/pceas bin/
cd tests/noise-envelope
sh ../../songs/make_hes.sh switch_e.mml
ffmpeg -f libgme -i switch_e.hes -t 1 -c:a pcm_s16le switch_e.wav
```

## Windows で試す

候補ブランチの `bin/hmckc.exe`（英語メッセージ版）と `bin/hmckc_j.exe`（日本語メッセージ版）を更新しました。従来と同じ32ビット x86 の Windows コンソール実行ファイルです。`bin/pceas.exe` は変更していません。

動作確認ではブランチ一式を使ってください。新しい `.exe` だけを旧版に上書きしても、旧版の `hescode/main.s` に新コマンドの再生処理が入っていません。Windows のコマンドプロンプトで、リポジトリ直下から次を実行すると、既存のバッチでサンプルの HES と PCE を作れます。

```bat
cd tests\noise-envelope
..\..\songs\make_hes.bat switch_e.mml
..\..\songs\make_pce.bat switch_e.mml
```

配布用コンパイラは Linux 上の MinGW-w64 GCC 14.2.0 でクロスビルドしました。以下は Debian の `-posix` 付き GCC を使う場合のコマンドです。

```bash
make -C src/hmckc/src clean EXESFX=.exe
make -C src/hmckc/src install CC=i686-w64-mingw32-gcc-posix EXESFX=.exe \
    CFLAGS='-O2 --input-charset=utf-8 --exec-charset=cp932' \
    LDFLAGS='-s -static-libgcc'
```

## 検証結果

- **既存曲**：`test01`～`test05`、`test02_5b`、`fmlfo`、`sample_panenv` の8曲。両版から HES を生成し、同じ FFmpeg/libgme で最大10秒ずつデコードした PCM がバイト単位で一致しました。HES ファイルそのものの一致や、すべての曲・ループの互換性を保証するものではありません。
- **新機能**：E/F の両方で波形からノイズへ切り替わり、波形へ戻ることを PCM の周波数成分で確認しました。エンベロープのループと、非対応トラック・未定義番号・範囲外の値・空のループを拒否することも確認しました。
- **PCE**：サンプルから ROM を生成できることまで確認しました。ROM の起動・再生は未確認です。

## 正式リリース前に残っていること

- [x] Windows 向けのコンパイラ2種を MinGW-w64 でビルドし、Linux 上の [wibo 1.2.0](https://github.com/decompals/wibo/releases/tag/1.2.0) で実行。新機能で HES/PCE を生成し、Windows バイナリで生成した既存8曲の HES も基準の PCM と一致しました。
- [ ] 実際の Windows で `.bat` を実行し、既存曲と新機能の HES/PCE が生成できることを確認する。
- [ ] 生成した HES を別のプレーヤーでも確認し、PCE ROM の起動と切り替えをエミュレーターまたは実機で確認する。
- [ ] 確認後に版番号・変更履歴を更新し、配布物を確定してからタグを付ける。
