"""疑似計測装置：温度の値を TCP で一定間隔に送り続けるサーバー

実機の代わりに使う。送る形式は 1 行 1 データの文字列:

    <センサー名>,<値>\\n      例: temp1,25.31

確認用に、次の「わざと起こす異常」を出せる:
  - spike   : 一定間隔で、しばらく高い値（しきい値超え）を送る
  - garbage : 一定間隔で、形式の崩れた行を送る
  - drop    : 一定間隔で、接続を切る（ブリッジの再接続の確認用）

ROS2 のノードではなく、ただの TCP サーバー（装置の代わり）として作っている。
`ros2 run fake_tcp_device fake_device --port 5000` で起動できる。
"""
from __future__ import annotations

import argparse
import math
import random
import socket
import time
from dataclasses import dataclass


@dataclass
class Scenario:
    sensor_id: str = 'temp1'
    base: float = 25.0          # 平常時の中心の値
    amplitude: float = 2.0      # ゆっくりした上下の幅
    period: float = 30.0        # ゆっくりした上下の周期 [秒]
    noise: float = 0.2          # ばらつき
    spike_every: float = 20.0   # 何秒ごとに高い値を出すか（0 で出さない）
    spike_length: float = 4.0   # 高い値を出し続ける秒数
    spike_value: float = 35.0   # 高い値
    garbage_every: float = 7.0  # 何秒ごとに崩れた行を送るか（0 で送らない）
    drop_every: float = 0.0     # 何秒ごとに接続を切るか（0 で切らない）


def value_at(t: float, s: Scenario, rng: random.Random | None = None) -> float:
    """経過時間 t [秒] での値を返す（テストしやすいよう、計算だけを分けている）"""
    if s.spike_every > 0 and (t % s.spike_every) >= s.spike_every - s.spike_length:
        base = s.spike_value
    else:
        base = s.base + s.amplitude * math.sin(2 * math.pi * t / s.period)
    noise = (rng or random).gauss(0.0, s.noise) if s.noise > 0 else 0.0
    return base + noise


def format_line(sensor_id: str, value: float) -> bytes:
    return f'{sensor_id},{value:.2f}\n'.encode('ascii')


GARBAGE_LINES = [b'temp1,abc\n', b'####\n', b'temp1\n', b',25.0\n', b'temp1,1e999\n']


def serve(host: str, port: int, rate_hz: float, s: Scenario, log=print) -> None:
    """1 台のクライアント（ブリッジ）に対して、値を送り続ける。切れたら次の接続を待つ。"""
    interval = 1.0 / rate_hz
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as srv:
        srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        srv.bind((host, port))
        srv.listen(1)
        log(f'[fake_device] {host}:{port} で接続を待っています')
        start = time.monotonic()
        g = 0
        while True:
            conn, addr = srv.accept()
            log(f'[fake_device] 接続: {addr[0]}:{addr[1]}')
            connected_at = time.monotonic()
            last_garbage = connected_at
            with conn:
                try:
                    while True:
                        now = time.monotonic()
                        t = now - start
                        if s.drop_every > 0 and now - connected_at >= s.drop_every:
                            log('[fake_device] わざと接続を切ります（drop）')
                            break
                        if s.garbage_every > 0 and now - last_garbage >= s.garbage_every:
                            conn.sendall(GARBAGE_LINES[g % len(GARBAGE_LINES)])
                            g += 1
                            last_garbage = now
                        conn.sendall(format_line(s.sensor_id, value_at(t, s)))
                        time.sleep(interval)
                except (BrokenPipeError, ConnectionResetError):
                    log('[fake_device] 相手が切断しました')


def main(argv=None) -> None:
    p = argparse.ArgumentParser(description='疑似計測装置（TCP サーバー）')
    p.add_argument('--host', default='127.0.0.1')
    p.add_argument('--port', type=int, default=5000)
    p.add_argument('--rate', type=float, default=5.0, help='1 秒あたりの送信回数')
    p.add_argument('--spike-every', type=float, default=20.0)
    p.add_argument('--garbage-every', type=float, default=7.0)
    p.add_argument('--drop-every', type=float, default=0.0)
    # ros2 launch から起動されたときに付く --ros-args 以降は無視する
    args, _ = p.parse_known_args(argv)
    s = Scenario(spike_every=args.spike_every, garbage_every=args.garbage_every,
                 drop_every=args.drop_every)
    try:
        serve(args.host, args.port, args.rate, s)
    except KeyboardInterrupt:
        pass


if __name__ == '__main__':
    main()
