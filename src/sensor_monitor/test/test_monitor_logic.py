import pytest

from sensor_monitor.monitor_logic import RUN, STOP, MonitorLogic


def make():
    m = MonitorLogic(threshold_high=30.0, hysteresis=1.0, stale_timeout=2.0)
    m.on_bridge_status('connected')
    return m


def test_stops_before_first_data():
    assert make().decide(now=0.0).state == STOP


def test_runs_with_normal_value():
    m = make()
    m.on_value(25.0, now=0.0)
    assert m.decide(now=0.1).state == RUN


def test_stops_at_threshold_and_uses_hysteresis():
    m = make()
    m.on_value(30.0, now=0.0)
    assert m.decide(now=0.1).state == STOP          # しきい値ちょうどで停止
    m.on_value(29.5, now=0.2)
    assert m.decide(now=0.3).state == STOP          # 29.0 以上はまだ再開しない
    m.on_value(28.9, now=0.4)
    assert m.decide(now=0.5).state == RUN           # 29.0 未満で再開


def test_stops_when_data_is_stale():
    m = make()
    m.on_value(25.0, now=0.0)
    assert m.decide(now=1.9).state == RUN
    d = m.decide(now=2.5)
    assert d.state == STOP and '届いていない' in d.reason


def test_stops_when_bridge_is_disconnected():
    m = make()
    m.on_value(25.0, now=0.0)
    m.on_bridge_status('disconnected')
    assert m.decide(now=0.1).state == STOP
    m.on_bridge_status('connected')
    assert m.decide(now=0.2).state == RUN


def test_rejects_bad_settings():
    with pytest.raises(ValueError):
        MonitorLogic(hysteresis=-1)
    with pytest.raises(ValueError):
        MonitorLogic(stale_timeout=0)
