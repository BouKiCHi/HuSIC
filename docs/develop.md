# HuSIC開発環境構築

MMLからHES/PCEを作るだけなら、同梱のEXEを使えるため開発環境は不要です。[README](../README.md#windowsで最初のromを作る) のWindows向け手順を参照してください。

## Windows（MSVC）でhmckcをビルド

0.51の同梱 `hmckc.exe` / `hmckc_j.exe` はVisual StudioのMSVCで32ビット x86 向けにビルドしています。C++によるデスクトップ開発ワークロード（MSVC x86/x64ビルドツール）が必要です。アセンブラやドライバを再ビルドする手順ではありません。

リポジトリ直下から **x86 Native Tools Command Prompt for VS** で次を実行します。

```bat
cd src\hmckc\src
cl /nologo /O2 /MT /std:c11 /D_CRT_SECURE_NO_WARNINGS /source-charset:utf-8 /execution-charset:.932 /c datamake.c file.c mckc.c strings.c
cl /nologo /O2 /MT /std:c11 /DENGLISH /source-charset:.932 /execution-charset:.932 /c /Fo:version_e.obj version.c
link /nologo /SUBSYSTEM:CONSOLE /OUT:hmckc.exe datamake.obj file.obj mckc.obj strings.obj version_e.obj
cl /nologo /O2 /MT /std:c11 /source-charset:.932 /execution-charset:.932 /c /Fo:version_j.obj version.c
link /nologo /SUBSYSTEM:CONSOLE /OUT:hmckc_j.exe datamake.obj file.obj mckc.obj strings.obj version_j.obj
```

`version.c` はCP932、それ以外のコンパイラのソースはUTF-8としてコンパイルします。`/MT` はCランタイムを静的リンクする指定です。手順を実行した作業フォルダに2つのEXEが生成されます。正常にビルドできたことを確認し、旧版を退避してから `bin` にコピーします。

差分の検証には、変更前のWindows用コンパイラ（0.50など）を用意し、リポジトリ直下で次を実行します（テストにはPython 3が必要です）。

```bat
python tests\mml-macro\test_macros.py bin\hmckc.exe C:\path\to\old\hmckc.exe
```

日本語版を確認する場合は両方を `hmckc_j.exe` に置き換えます。

## 従来のMSYS2 / MinGW向け手順

0.50の同梱EXEはLinux上のMinGW-w64でクロスビルドしています。以下は従来のWindows / MSYS2環境での開発手順です。

## MSYS2をインストール

[MSYS2公式サイト](http://www.msys2.org/)
より実行ファイルをダウンロード、手順に従って最新の環境にする。
開発環境が32bit OSであればi686を、64bit OSであればx86_64を選ぶ。

### MSYS環境のアップデートと開発ツールのインストール

MSYS2 MSYSを起動し、

```shell
pacman -Syu
```

MSYS環境そのものをアップデート、完了後にウインドウを閉じる。

再び、MSYS2 MSYSを起動し、

```shell
pacman -Su
```

でその他のソフトウェアを変更。
exitなどでウインドウを閉じる。

MSYS2 MinGW32を起動し、

```shell
pacman -S make
pacman -S mingw-w64-i686-gcc
で、開発ツール一式をインストールする
```

### 開発ツールのパスを通す

「環境変数を編集」より、Pathに

```shell
C:\msys64\mingw32\bin
C:\msys64\usr\bin
```

を追加する。優先順位を上にするように、順番は...\mingw32\...の方が上になるようにする。

## HuCの作成

プロジェクトルートで

```shell
make huc
```

を実行する

## ソースコードのコンパイル

プロジェクトルートで

```shell
make husic
```

を実行する
