#!/usr/bin/env python3
"""Перевірка звичайних вузлів через справжні теми та сервіс ROS 2."""
import json
import math
import os
from pathlib import Path
import signal
import subprocess
import time

import rclpy
from rclpy.qos import QoSProfile, DurabilityPolicy
from std_msgs.msg import Bool, Float32, Float64MultiArray
from std_srvs.srv import Trigger

RESULTS = Path('/ros2_ws/results/runtime')
RESULTS.mkdir(parents=True, exist_ok=True)
namespace = f'/lab4_runtime_{os.getpid()}'
processes = []
passed = []
rclpy.init()
probe = rclpy.create_node('verification_probe', namespace=namespace)

def start(executable):
    stream = (RESULTS / f'{executable}.log').open('w')
    process = subprocess.Popen(
        ['ros2', 'run', 'lab4_testing', executable, '--ros-args', '-r',
         f'__ns:={namespace}'], stdout=stream, stderr=subprocess.STDOUT,
        start_new_session=True)
    processes.append((process, stream))

def wait_for(ready, timeout=8.0):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        rclpy.spin_once(probe, timeout_sec=0.02)
        if ready():
            return
    raise AssertionError('Timed out waiting for ROS data')

def check(name):
    passed.append(name)
    print(f'[PASS] {name}', flush=True)

try:
    arrays = []
    input_pub = probe.create_publisher(Float64MultiArray, 'raw_data', 10)
    output_sub = probe.create_subscription(
        Float64MultiArray, 'filtered_data', lambda msg: arrays.append(list(msg.data)), 10)
    start('filter_node')
    wait_for(lambda: input_pub.get_subscription_count() > 0 and
             output_sub.get_publisher_count() > 0)
    input_pub.publish(Float64MultiArray(data=[0.0, 4.0, 4.0, 4.0]))
    wait_for(lambda: bool(arrays))
    expected = [0.0, 1.0, 1.75, 2.3125]
    assert len(arrays[-1]) == len(expected)
    assert all(math.isclose(a, b, abs_tol=1e-10) for a, b in zip(arrays[-1], expected))
    check('Filter: [0, 4, 4, 4] -> [0, 1, 1.75, 2.3125]')

    stops = []
    voltage_pub = probe.create_publisher(Float32, 'battery_voltage', 10)
    latched_qos = QoSProfile(depth=1, durability=DurabilityPolicy.TRANSIENT_LOCAL)
    stop_sub = probe.create_subscription(
        Bool, 'emergency_stop', lambda msg: stops.append(msg.data), latched_qos)
    reset_client = probe.create_client(Trigger, 'reset_fault')
    feed_voltage = 12.4
    sends = [0]

    def feed():
        voltage_pub.publish(Float32(data=feed_voltage))
        sends[0] += 1

    feed_timer = probe.create_timer(0.2, feed)
    start('battery_monitor')
    wait_for(lambda: voltage_pub.get_subscription_count() > 0 and
             reset_client.service_is_ready())

    def reset():
        future = reset_client.call_async(Trigger.Request())
        wait_for(future.done)
        return future.result()

    wait_for(lambda: sends[0] >= 3)
    assert reset().success
    wait_for(lambda: bool(stops) and stops[-1] is False)
    check('Battery 12.4 V: GREEN, emergency_stop=false')

    feed_timer.cancel()
    stops.clear()
    voltage_pub.publish(Float32(data=9.8))
    wait_for(lambda: bool(stops) and stops[-1] is True)
    check('Battery 9.8 V: UNDER_VOLTAGE, emergency_stop=true')

    feed_voltage = 12.0
    before = sends[0]
    feed_timer.reset()
    wait_for(lambda: sends[0] >= before + 3)
    assert reset().success
    wait_for(lambda: stops[-1] is False)
    check('Fresh 12.0 V + reset_fault: success=true, emergency_stop=false')

    feed_timer.cancel()
    stops.clear()
    wait_for(lambda: bool(stops) and stops[-1] is True, timeout=5.0)
    assert not reset().success
    check('Watchdog: SENSOR_TIMEOUT after 3 missing ticks; stale reset rejected')

    battery_log = (RESULTS / 'battery_monitor.log').read_text()
    assert 'LED=GREEN' in battery_log and 'LED=RED' in battery_log
    assert 'UNDER_VOLTAGE' in battery_log and 'SENSOR_TIMEOUT' in battery_log
    (RESULTS / 'summary.json').write_text(json.dumps({'passed': passed}, indent=2))
    print(f'ALL PASS: {len(passed)} runtime scenarios', flush=True)
finally:
    for process, stream in reversed(processes):
        if process.poll() is None:
            os.killpg(process.pid, signal.SIGINT)
            try:
                process.wait(timeout=5)
            except subprocess.TimeoutExpired:
                os.killpg(process.pid, signal.SIGKILL)
                process.wait()
        stream.close()
    probe.destroy_node()
    rclpy.shutdown()
