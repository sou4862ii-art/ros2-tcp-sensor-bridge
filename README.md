# ros2-tcp-sensor-bridge

[![CI](https://github.com/sou4862ii-art/ros2-tcp-sensor-bridge/actions/workflows/ci.yml/badge.svg)](https://github.com/sou4862ii-art/ros2-tcp-sensor-bridge/actions/workflows/ci.yml)

TCP で計測データを送ってくる装置を ROS 2 につなぎ、値に応じてロボットを止める仕組みです（ROS 2 Jazzy、C++ と Python）。

実機の代わりに、疑似計測装置（TCP サーバー）と、ROS 2 標準のシミュレーター turtlesim の亀を使います。温度がしきい値を超えたり、通信が切れたりすると亀が止まり、戻ると動き出します。

```
[疑似計測装置] --TCP--> [ブリッジノード] --トピック--> [監視ノード] --速度指令--> [turtlesim の亀]
 fake_tcp_device         tcp_sensor_bridge             sensor_monitor
 Python                  C++                           Python
                                │
                                └──トピック--> [移動平均ノード] --> sensor/temperature_avg
                                                sensor_filter
                                                C++
```

## できること

| 部品 | 内容 |
|---|---|
| 疑似計測装置（`fake_tcp_device`） | 温度の値を TCP で一定間隔に送る。確認用に、高い値・形式の崩れた行・接続の切断をわざと起こせる |
| ブリッジノード（`tcp_sensor_bridge`） | TCP で受けた行を `sensor_msgs/Temperature` に変換して `sensor/temperature` に流す。接続の状態を `bridge/status` に出す |
| 移動平均ノード（`sensor_filter`） | 温度の直近 N 件の平均を `sensor/temperature_avg` に流す。通信が途切れたら、たまった値を捨ててやり直す |
| 監視ノード（`sensor_monitor`） | 温度と接続の状態から、亀を動かすか止めるかを 10Hz で判断し、`turtle1/cmd_vel` に速度を送る。理由を `monitor/state` に出す |

## 実機の通信を想定した作り

組込み機器の通信で実際に起こることを、ブリッジ側で吸収するようにしています。

- **接続できない・途中で切れる**：待ち時間を 1 秒 → 2 秒 → … と延ばしながら再接続し、つながったら元に戻す
- **データが途絶える**：一定時間届かなければ状態を `stale` にし、監視側は亀を止める
- **形式の崩れた行**（`temp1,abc`、`####` など）：読み飛ばして件数を数え、ノードは止めない
- **TCP の区切り**：1 回の受信で行が途中で切れても、複数行がまとめて届いても、正しく 1 行ずつ取り出す。改行の来ない長いデータは一定の長さで捨てる
- **途切れる前の古い値**：移動平均では、通信が途切れたらたまった値を捨て、つながった後の値だけで平均し直す
- **しきい値付近のばたつき**：止まったあとは「しきい値 − 1.0」を下回るまで再開しない（ヒステリシス）

## 動かし方（GitHub Codespaces）

PC に何も入れずに、ブラウザだけで動かせます。

1. このリポジトリの画面で「Code」→「Codespaces」→「Create codespace on main」
2. 準備が終わったら、端末で次を実行

```bash
colcon build
source install/setup.bash
ros2 launch sensor_monitor demo.launch.py
```

3. 「ポート」タブの 6080 番（デスクトップ画面）をブラウザで開き、パスワード `vscode` で入ると、亀が動く画面が見られます

画面なしで動かす場合は `use_turtlesim:=false`、15 秒ごとに接続を切らせる場合は `drop_every:=15` を付けます。

### 動いている様子を見る

```bash
ros2 topic echo /sensor/temperature   # 温度
ros2 topic echo /sensor/temperature_avg   # 温度の移動平均
ros2 topic echo /bridge/status        # 接続の状態
ros2 topic echo /monitor/state        # 動かすか止めるかと、その理由
rqt_graph                             # ノードのつながり（デスクトップ画面に表示）
```

## 設定

`src/sensor_monitor/config/params.yaml` で、ビルドし直さずに変えられます。

| ノード | 設定 | 初期値 | 意味 |
|---|---|---|---|
| tcp_sensor_bridge | `host` / `port` | 127.0.0.1 / 5000 | 装置の接続先 |
| | `reconnect_interval` / `max_reconnect_interval` | 1.0 / 8.0 | 再接続の待ち時間の最初と上限 [秒] |
| | `stale_timeout` | 2.0 | この秒数データが来なければ `stale` |
| moving_average | `window_size` | 5 | 平均するデータの件数（1〜1000） |
| sensor_monitor | `threshold_high` | 30.0 | この温度以上で停止 |
| | `hysteresis` | 1.0 | 停止後、しきい値 − この値 未満で再開 |
| | `stale_timeout` | 2.0 | この秒数データが来なければ停止 |

## テスト

```bash
colcon test && colcon test-result --verbose
```

ROS に依存しない部分（受信データの切り出しと解釈、移動平均の計算、監視の判断、疑似装置の値）を分けて書き、単体テストしています。C++ は GoogleTest、Python は pytest です。push するたびに GitHub Actions でビルドとテストを実行します。

## 構成

```
src/
├── fake_tcp_device/      疑似計測装置（Python）
├── tcp_sensor_bridge/    ブリッジノード（C++）
│   ├── include/…/line_parser.hpp   受信データの切り出しと解釈
│   ├── src/bridge_node.cpp         TCP の接続・再接続と、トピックへの発行
│   └── test/                       GoogleTest
├── sensor_filter/        移動平均ノード（C++）
│   ├── include/…/moving_average.hpp   平均の計算
│   ├── src/moving_average_node.cpp    温度の受信と、平均の発行
│   └── test/                          GoogleTest
└── sensor_monitor/       監視ノード（Python）と、全体の launch・設定
    ├── sensor_monitor/monitor_logic.py   判断の部分
    ├── sensor_monitor/monitor_node.py    ROS 2 のノード
    ├── launch/demo.launch.py
    └── config/params.yaml
```

## ライセンス

MIT License
