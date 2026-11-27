#!/usr/bin/env bash
# Codespace を作った直後に 1 回だけ実行される準備
set -e
sudo apt-get update
rosdep update
rosdep install --from-paths src --ignore-src -y
# 端末を開くたびに ROS 2 と、このワークスペースを使えるようにする
WS="$(pwd)"
if ! grep -q '/opt/ros/jazzy/setup.bash' ~/.bashrc; then
  echo 'source /opt/ros/jazzy/setup.bash' >> ~/.bashrc
  echo "[ -f \"$WS/install/setup.bash\" ] && source \"$WS/install/setup.bash\"" >> ~/.bashrc
fi
echo "準備完了。端末を開き直してから colcon build を実行してください。"
