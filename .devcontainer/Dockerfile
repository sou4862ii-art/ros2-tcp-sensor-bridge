# ROS 2 Jazzy（デスクトップ版：turtlesim や rqt などの画面付きツール入り）
FROM osrf/ros:jazzy-desktop

RUN apt-get update \
 && apt-get install -y --no-install-recommends \
      python3-pytest python3-colcon-common-extensions git \
 && rm -rf /var/lib/apt/lists/*
