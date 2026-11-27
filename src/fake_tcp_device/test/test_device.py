import random

from fake_tcp_device.device import Scenario, format_line, value_at


def test_normal_value_stays_near_base():
    s = Scenario(spike_every=0, noise=0)
    for t in range(0, 60):
        v = value_at(t, s)
        assert s.base - s.amplitude <= v <= s.base + s.amplitude


def test_spike_appears_at_end_of_each_cycle():
    s = Scenario(spike_every=20, spike_length=4, spike_value=35, noise=0)
    assert value_at(10.0, s) < 30          # 平常
    assert value_at(17.0, s) == 35         # 16〜20 秒は高い値
    assert value_at(37.5, s) == 35         # 次の周期も同じ
    assert value_at(21.0, s) < 30          # 周期の頭で平常に戻る


def test_noise_is_reproducible_with_seed():
    s = Scenario(spike_every=0)
    a = value_at(3.0, s, random.Random(1))
    b = value_at(3.0, s, random.Random(1))
    assert a == b


def test_line_format():
    assert format_line('temp1', 25.314) == b'temp1,25.31\n'
