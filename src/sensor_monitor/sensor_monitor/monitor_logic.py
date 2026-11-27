"""監視の判断（ROS に依存しない部分。単体テストしやすいよう分けている）

状態は 2 つだけ:
  RUN  : ロボットを動かしてよい
  STOP : ロボットを止める

止める理由:
  - 温度がしきい値（threshold_high）以上になった
  - データが stale_timeout 秒以上届いていない
  - ブリッジが装置とつながっていない

しきい値の上下でばたつかないよう、止まったあとは「しきい値 − hysteresis」を
下回るまで再開しない（ヒステリシス）。
"""
from __future__ import annotations

from dataclasses import dataclass


RUN = 'RUN'
STOP = 'STOP'


@dataclass
class Decision:
    state: str
    reason: str


class MonitorLogic:
    def __init__(self, threshold_high: float = 30.0, hysteresis: float = 1.0,
                 stale_timeout: float = 2.0):
        if hysteresis < 0 or stale_timeout <= 0:
            raise ValueError('hysteresis は 0 以上、stale_timeout は 0 より大きく')
        self.threshold_high = threshold_high
        self.hysteresis = hysteresis
        self.stale_timeout = stale_timeout
        self._last_value: float | None = None
        self._last_time: float | None = None
        self._bridge_status = 'unknown'
        self._over = False  # しきい値超えで止まっている途中か

    def on_value(self, value: float, now: float) -> None:
        self._last_value = value
        self._last_time = now
        if value >= self.threshold_high:
            self._over = True
        elif value < self.threshold_high - self.hysteresis:
            self._over = False

    def on_bridge_status(self, status: str) -> None:
        self._bridge_status = status

    @property
    def last_value(self) -> float | None:
        return self._last_value

    def decide(self, now: float) -> Decision:
        if self._bridge_status not in ('connected', 'unknown'):
            return Decision(STOP, f'ブリッジの状態が {self._bridge_status}')
        if self._last_time is None:
            return Decision(STOP, 'まだデータが届いていない')
        if now - self._last_time > self.stale_timeout:
            return Decision(STOP, f'{now - self._last_time:.1f} 秒間データが届いていない')
        if self._over:
            return Decision(STOP, f'温度 {self._last_value:.2f} がしきい値 {self.threshold_high} 以上')
        return Decision(RUN, f'温度 {self._last_value:.2f} は正常')
