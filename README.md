# Silver 日本語化プロジェクト

アクション RPG「Silver」（シルヴァー、1999年）を日本語で遊べるようにする、非公式のファンメイド日本語化プロジェクトです。
Steam で販売されている版（THQ Nordic）に対応しています。
開発元・販売元とは関係ありません。

- サイト（作品の紹介・入れ方）: https://higesho.github.io/silver-ja/
- ダウンロード: [リリース](https://github.com/higesho/silver-ja/releases)

## 作品一覧

| 作品 | 状態 | ダウンロード |
|---|---|---|
| Silver | 公開中 | [Silver_JP.zip](https://github.com/higesho/silver-ja/releases/tag/silver-v1.0) |

入れ方と外し方は、サイトをご覧ください。
パッチは、ゲームのファイルを書き換えません。配布物には原作のプログラムやデータは入っていません。

## ソース

`src/` は日本語化 DLL（ゲームのフォルダに置く `winmm.dll`）のソースです。
Visual Studio 2022 の `build.bat` でビルドします。
フックには [MinHook](https://github.com/TsudaKageyu/minhook) を使うので、`src/minhook/` に置いてからビルドしてください。

DLL はゲームの中の位置を固定値で持たず、起動時に `sigs.h` の並びを探して決めます。

## ご意見・誤訳の報告

誤訳や不自然な訳に気づいたら、Issues で教えてください。

## クレジット・権利

- Silver は THQ Nordic ほかの作品です。ゲームの画像・文章の権利は原作の権利者にあります。
- 日本語の文字は、コーポレート・やわ明朝 ver3（LOGOTYPE.JP）と BIZ UD明朝（SIL Open Font License 1.1）、東雲フォント 12 ドット（古川泰之 / efont、パブリックドメイン）です。
- フックには MinHook（BSD 2-Clause License）を使っています。
