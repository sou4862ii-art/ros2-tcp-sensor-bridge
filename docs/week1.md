# 1週目の手順：環境づくりと ROS 2 の基本

目標：Codespaces で ROS 2 を動かし、亀を動かし、この作品を一度動かすところまで。
目安の時間：合計 6〜8 時間（平日の夜 2〜3 回と、週末 1 日）。

---

## 1日目：リポジトリを作って Codespaces を立ち上げる（1〜2時間）

### 1. GitHub にリポジトリを作る

1. GitHub の右上「＋」→「New repository」
2. Repository name に `ros2-tcp-sensor-bridge`、**Public** を選ぶ
3. 「Add a README」などのチェックは**すべて外して**「Create repository」

### 2. 手元から push する

zip を `D:\AI支援開発\wd_ros2-tcp-sensor-bridge\` の下に展開し、
`D:\AI支援開発\wd_ros2-tcp-sensor-bridge\ros2-tcp-sensor-bridge\README.md` という配置になっていることを確かめます（二重フォルダに注意）。

VS Code でその `ros2-tcp-sensor-bridge` フォルダを開き、ターミナルで：

```powershell
git init
git config user.name "sou4862ii-art"
git config user.email "285367716+sou4862ii-art@users.noreply.github.com"
git add .
git status          # .devcontainer/ .github/ docs/ src/ README.md などが並ぶことを確認
git commit -m "ROS 2 の TCP センサーブリッジ（最初の版）"
git branch -M main
git remote add origin https://github.com/sou4862ii-art/ros2-tcp-sensor-bridge.git
git push -u origin main
```

push のあと「Actions」タブで CI が緑になるか見ます（10 分ほどかかります）。

### 3. Codespace を作る

1. リポジトリの画面で「Code」→「Codespaces」タブ→「Create codespace on main」
2. ブラウザに VS Code と同じ画面が開き、準備が始まります。**初回は 10〜15 分ほど**かかります（ROS 2 の入った環境を組み立てるため）
3. 準備が終わると、下の端末に「準備完了」と出ます

### 4. 止め方・消し方を先に覚える（大事）

- **使い終わったら止める**：github.com/codespaces を開き、該当の Codespace の「…」→「Stop codespace」。止めないと無料の時間を使い続けます（何もしなくても 30 分で自動停止します）
- **作品が完成したら消す**：同じ「…」→「Delete」。止めていても保存領域の無料枠は使うので、もう使わない Codespace は消します（コードは GitHub に push してあれば消えません）

---

## 2日目：亀を動かす（1〜2時間）

### 1. デスクトップ画面を開く

1. 下のパネルの「ポート」タブを開き、6080 番（デスクトップ画面）の地球儀のアイコンを押す
2. ブラウザの新しいタブで「Connect」を押し、パスワード `vscode` を入れる
3. 黒いデスクトップ画面が出れば成功です。ROS 2 の画面はここに表示されます

### 2. 亀を出して、動かす

端末を 2 つ開き（端末の右上の「＋」）、それぞれで：

```bash
# 端末1：亀のシミュレーターを起動（デスクトップ画面に亀が出る）
ros2 run turtlesim turtlesim_node
```

```bash
# 端末2：キーボードで亀を動かす（矢印キー。この端末をクリックしてから押す）
ros2 run turtlesim turtle_teleop_key
```

### 3. 中で何が起きているかを見る

もう 1 つ端末を開いて：

```bash
ros2 node list                      # 動いているノードの一覧
ros2 topic list                     # やりとりされているトピックの一覧
ros2 topic echo /turtle1/cmd_vel    # キーを押すと、速度の指令が流れるのが見える
ros2 topic info /turtle1/cmd_vel    # 誰が送って、誰が受けているか
rqt_graph                           # ノードとトピックのつながりを図で見る（デスクトップ画面に出る）
```

ここで分かってほしいのは 1 点だけです：**ノード（プログラム）どうしは、トピック（名前の付いた通り道）にメッセージを流してやりとりする**。キー操作のノードが `/turtle1/cmd_vel` に速度を流し、亀のノードがそれを受けて動いています。

端末で `Ctrl+C` を押すと止まります。

---

## 3〜4日目：公式チュートリアル（3〜4時間）

ROS 2 公式の初級チュートリアル（docs.ros.org の Jazzy の「Tutorials」→「Beginner: CLI tools」「Beginner: Client libraries」）から、次の順に進めます。英語ですが、ブラウザの翻訳で十分読めます。コマンドはそのまま Codespace の端末で動きます。

| 順番 | チュートリアル | 分かること |
|---|---|---|
| 1 | Understanding nodes | ノード |
| 2 | Understanding topics | トピック（送る・受ける） |
| 3 | Understanding services | サービス（頼んで答えをもらう） |
| 4 | Understanding parameters | パラメーター（設定値） |
| 5 | Using colcon to build packages | ビルドの仕方 |
| 6 | Writing a simple publisher and subscriber (C++) | C++ で送る側と受ける側を書く |
| 7 | Writing a simple publisher and subscriber (Python) | Python で同じものを書く |

6 と 7 は、自分で打ち込んでビルドするのが一番身につきます。分からないところは、Codespace の中のコードを貼って Claude に聞いてください。

チュートリアルで作るものは、この作品とは別のフォルダ（例：`~/tutorial_ws`）で作ると、作品のリポジトリが散らかりません。

---

## 5日目（週末）：この作品を動かして読む（2〜3時間）

### 1. ビルドとテスト

```bash
cd /workspaces/ros2-tcp-sensor-bridge
colcon build
source install/setup.bash
colcon test && colcon test-result --verbose    # 16 件すべて通ることを確認
```

### 2. 全体を動かす

```bash
ros2 launch sensor_monitor demo.launch.py drop_every:=15
```

デスクトップ画面で、亀が円を描いて動きます。端末のログで次を確かめてください。

- 20 秒ごとに温度が 35℃ になり「停止: 温度 … がしきい値 30.0 以上」→ 亀が止まる → 下がると「運転再開」
- 7 秒ごとに「形式の崩れた行を読み飛ばしました」→ それでも止まらずに動き続ける
- 15 秒ごとに「わざと接続を切ります」→「切断されました」→ 亀が止まる → 1 秒後に「接続しました」→ 再開

### 3. コードを読む順番

1. `src/sensor_monitor/launch/demo.launch.py` … 何が起動されるか
2. `src/fake_tcp_device/fake_tcp_device/device.py` … 装置が何を送るか
3. `src/tcp_sensor_bridge/src/line_parser.cpp` … 受けた文字をどう切り出すか（組込みでおなじみの処理）
4. `src/tcp_sensor_bridge/src/bridge_node.cpp` … 接続・再接続と、トピックへの発行
5. `src/sensor_monitor/sensor_monitor/monitor_node.py` と `monitor_logic.py` … 判断と亀への指令

### 4. 1つだけ自分で変えてみる

たとえば `config/params.yaml` の `threshold_high` を 27.0 にして、もう一度 launch すると、止まる回数が増えるはずです。ビルドし直さずに動きが変わることを確かめてください。

---

## 1週目が終わったら

次の 2 つができれば十分です。

- ノード・トピック・パラメーター・launch が何か、自分の言葉で説明できる
- この作品をビルドして動かし、ログで何が起きているか追える

2週目は、この作品に自分で機能を足します（例：センサーを 2 つに増やす、独自のメッセージ型を作る、停止した回数を数えるサービスを作る）。何を足すかは、1週目が終わったところで一緒に決めましょう。
