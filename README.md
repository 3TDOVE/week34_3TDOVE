# <center><front face="宋体" size=8 color=red >ROS2相机节点作业</front></center>
## 1.基本信息
- 相机型号：海康
- 采集接口与依赖：海康 MVS SDK(Linux x86_64)
- 启动方式： ros2 run camera_publisher camera_node
- 发布话题与QoS：/camera/image_raw,rclcpp::SensorDataQoS()
- 时间戳来源：ROS2系统时间(this->now())
## 2.运行代码
- 新建一个终端
进入文件夹：`cd ~/ros2_cam_ws`
清除缓存：`rm -rf build install log`
加载：`source /opt/ros/jazzy/setup.bash`
编译：`colcon build`
准备工具：`source install/setup.bash`
运行：`ros2 run camera_publisher camera_node`

- 新建另一个终端
准备工具：`source /opt/ros/jazzy/setup.bash`
打开相机显示：`rviz2`
打开图片：`Add->By topic->/camera/image_raw->Image`
