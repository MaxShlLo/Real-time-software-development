#!/bin/bash
set -e -o pipefail
cd /ros2_ws
source /opt/ros/jazzy/setup.bash
mkdir -p results
export CMAKE_BUILD_PARALLEL_LEVEL="${CMAKE_BUILD_PARALLEL_LEVEL:-2}"
colcon build --symlink-install --parallel-workers 2 --cmake-args -DBUILD_TESTING=ON 2>&1 | tee results/build.log
source install/setup.bash
test_status=0
colcon test --packages-select lab4_testing --event-handlers console_direct+ --return-code-on-test-failure 2>&1 | tee results/tests.log || test_status=$?
colcon test-result --verbose 2>&1 | tee results/test-result.log
exit "$test_status"
