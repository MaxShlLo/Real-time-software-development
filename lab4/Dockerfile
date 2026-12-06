FROM ros:jazzy-ros-base

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential python3-colcon-common-extensions libgmock-dev libboost-dev \
    ros-jazzy-ament-cmake-gtest ros-jazzy-ament-cmake-gmock ros-jazzy-rtest \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /ros2_ws
COPY entrypoint.sh /entrypoint.sh
RUN sed -i 's/\r$//' /entrypoint.sh && chmod +x /entrypoint.sh
ENTRYPOINT ["/entrypoint.sh"]
CMD ["bash"]
