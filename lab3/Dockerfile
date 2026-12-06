FROM ros:jazzy-ros-base

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    python3-colcon-common-extensions \
    ros-jazzy-behaviortree-cpp \
    ros-jazzy-smacc2 \
    ros-jazzy-ros2-control \
    ros-jazzy-joint-state-broadcaster \
    ros-jazzy-robot-state-publisher \
    python3-matplotlib \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /ros2_ws
RUN apt-get update && apt-get install -y --no-install-recommends \
    libboost-thread-dev \
    && rm -rf /var/lib/apt/lists/*
COPY entrypoint.sh /entrypoint.sh
RUN sed -i 's/\r$//' /entrypoint.sh && chmod +x /entrypoint.sh
ENTRYPOINT ["/entrypoint.sh"]
CMD ["bash"]
