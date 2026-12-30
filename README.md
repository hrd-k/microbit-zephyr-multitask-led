# 実験！ micro:bitで楽しく学ぶ Zephyr RTOS ～2つの処理を同時に動かそう！～

はらけん工房の教材です。前回の[傾けると動くLED](https://note.com/haraken_works/n/ne268d0195608)の続編です。

micro:bit v2 の内蔵LEDとボタンAだけで、リアルタイムOSのマルチタスクを体験します。外付け部品は不要です。配布教材にHEXは含めません。

## 用意するもの
- micro:bit v2、データ通信対応USBケーブル
- Windows 11 x64、Docker Desktop (WSL 2)、VS Code、Dev Containers拡張機能
- 初回はネット接続と十分な空き容量

## 開発環境
ZIPを展開し、`.devcontainer` と README.md が直接入っている `microbit-zephyr-multitask-led` フォルダをVS Codeで開きます。Docker Desktopを起動し、Ctrl+Shift+P → Dev Containers: Reopen in Container。コンテナ内のターミナルで一行ずつ実行します。

```bash
west init -m https://github.com/nrfconnect/sdk-nrf --mr v2.6.1 -o=--depth=1 .zephyr-workspace
cd .zephyr-workspace
west update --narrow -o=--depth=1
python -m pip install -r zephyr/scripts/requirements.txt
west build -b bbc_microbit_v2 -d ../build ..
```

すでに取得済みなら初期化・更新を繰り返す必要はありません。前回の教材環境を再利用する場合は、新教材フォルダを前回の教材フォルダ内に置き、前回のコンテナ内の `.zephyr-workspace` から次を実行します。

```bash
west build -b bbc_microbit_v2 -d ../microbit-zephyr-multitask-led/build ../microbit-zephyr-multitask-led
```

ビルドが成功したら、今回の教材フォルダ内の `build\zephyr\zephyr.hex` を Windows の MICROBIT ドライブにコピーします。書き込みは元のプログラムを上書きします。実験用micro:bitを使ってください。

## 実験1：一つのループ
`src/main.c` の `USE_MULTITASK` を 0 にします。再ビルドして書き込みます。
中央行左端のLEDが500ms点灯・500ms消灯します。ボタンAを押している間、中央行右端が光る設計ですが、ボタンを確認するのは500msごとです。短い押下は見逃す場合があり、離しても次の確認まで点灯する場合があります。

## 実験2：二つの処理
`USE_MULTITASK` を 1 にして再ビルド・書き込みします。点滅を維持しながらAを押すと、右端が反応することを確かめます。
点滅担当は500msずつ休み、ボタン・表示担当は10msごとに処理を行います。表示は担当を一つにまとめ、左右のLEDを合成します。
※待機時間は設定値であり、実際の表示遅延の保証値ではありません。

## 実験3：点滅をゆっくり
`BLINK_MS` を 2000 にして、モード0と1をそれぞれ比較します。単一ループでは2秒ごとにしかボタンを確認しません。一方、モード1では点滅担当が休んでいる間もボタン担当が動けます。
同じ単一ループでも時刻を見ながら処理する非ブロッキング方式や割り込みを使えば改善できます。今回は二つの処理の役割を分けて理解するための実験です。



## 実機確認結果（micro:bit v2）

2026年12月30日、500msと2000ms、単一ループと2スレッドの計4種類を実機で確認しました。

- 単一ループ・500ms：左LEDは0.5秒間隔で点滅。Aボタンへの反応遅れ、短い押下の取りこぼしを確認。
- 2スレッド・500ms：点滅を維持しながら右LEDが素早く反応。今回の試行では素早い押下も取りこぼしなし。
- 単一ループ・2000ms：左LEDは2秒間隔で点滅。反応遅れと取りこぼしがさらに目立った。
- 2スレッド・2000ms：2秒間隔の点滅を維持しながら右LEDが素早く反応。今回の試行では取りこぼしなし。

これは手動操作による定性的な実機確認です。厳密な応答時間や最短検出可能パルス幅は測定していません。2スレッドでも十分に短い押下は10ms間隔の読み取りの間に入り、取りこぼす可能性があります。

## 参考
- [Zephyr Threads](https://docs.zephyrproject.org/latest/kernel/services/threads/index.html)
- [Zephyr Basic Threads Sample](https://docs.zephyrproject.org/latest/samples/basic/threads/README.html)
- [前回の教材](https://github.com/hrd-k/microbit-zephyr-tilt-led)
