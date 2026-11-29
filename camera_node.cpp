#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <MvCameraControl.h> // 引入海康头文件
#include <thread>
#include <chrono>

using namespace std::chrono_literals;

class CameraNode : public rclcpp::Node
{
public:
    CameraNode() : Node("camera_publisher_node"), handle_(nullptr)
    {
        //1.创建发布者
        publisher_ = this->create_publisher<sensor_msgs::msg::Image>("camera/image_raw", rclcpp::SensorDataQoS());
        
        RCLCPP_INFO(this->get_logger(), "正在初始化海康相机...");

        //2.初始化相机
        if (init_camera()) {
            RCLCPP_INFO(this->get_logger(), "相机初始化成功，开始取流！");
        //3.开启后台线程
            grab_thread_ = std::thread(&CameraNode::grab_loop, this);
        } else {
            RCLCPP_ERROR(this->get_logger(), "相机初始化失败，请检查连接！");
        }
    }

    //析构函数
    ~CameraNode()
    {
        if (handle_) {
            MV_CC_StopGrabbing(handle_);   // 停止取流
            MV_CC_CloseDevice(handle_);    // 关闭设备
            MV_CC_DestroyHandle(handle_);  // 销毁句柄
            RCLCPP_INFO(this->get_logger(), "相机资源已释放。");
        }
        if (grab_thread_.joinable()) {
            grab_thread_.join();
        }
    }

private:
    bool init_camera()
    {
        MV_CC_DEVICE_INFO_LIST stDeviceList;
        memset(&stDeviceList, 0, sizeof(MV_CC_DEVICE_INFO_LIST));

        //1.枚举设备 
        int nRet = MV_CC_EnumDevices(MV_USB_DEVICE, &stDeviceList);
        if (nRet != MV_OK || stDeviceList.nDeviceNum == 0) {
            return false;
        }

        //2.创建句柄并打开设备 
        nRet = MV_CC_CreateHandle(&handle_, stDeviceList.pDeviceInfo[0]);
        if (nRet != MV_OK) return false;

        nRet = MV_CC_OpenDevice(handle_);
        if (nRet != MV_OK) return false;

        //3.开始连续取流
        nRet = MV_CC_StartGrabbing(handle_);
        if (nRet != MV_OK) return false;

        return true;
    }

    //取图循环
void grab_loop()
{
    //改成新版 SDK 的 MV_FRAME_OUT 结构体
    MV_FRAME_OUT stImageInfo = {0};
    
    while (rclcpp::ok()) //ROS 运行，一直循环
    {
        //A.主动向相机取图（超时 1000ms）
        int nRet = MV_CC_GetImageBuffer(handle_, &stImageInfo, 1000);
        
        if (nRet == MV_OK)
        {
            //B.构建ROS 2图像消息
            auto image_msg = std::make_unique<sensor_msgs::msg::Image>();
            image_msg->header.stamp = this->now();
            image_msg->header.frame_id = "camera_link";
            
            //填充宽高和格式
            image_msg->width = stImageInfo.stFrameInfo.nExtendWidth;
            image_msg->height = stImageInfo.stFrameInfo.nExtendHeight;
            
            image_msg->encoding = "bgr8"; 
            //彩色图 3 个通道，每行字节数 =宽 *3
            image_msg->step = image_msg->width * 3; 

            //C.把相机内存的数据拷贝到ROS 2的vector里
            image_msg->data.resize(image_msg->step * image_msg->height);
            memcpy(image_msg->data.data(), stImageInfo.pBufAddr, image_msg->data.size());

            //D.发布
            publisher_->publish(std::move(image_msg));

            //E.释放
            MV_CC_FreeImageBuffer(handle_, &stImageInfo);
        }
        else
        {
            RCLCPP_WARN(this->get_logger(), "获取图像失败或超时!");
            std::this_thread::sleep_for(100ms);
        }
    }
}

    void *handle_; //海康相机的句柄
    rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr publisher_;
    std::thread grab_thread_;
};

int main(int argc, char ** argv)
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<CameraNode>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}

/*
#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <chrono>
#include <vector>
#include <MvCameraControl.h>

using namespace std::chrono_literals;
class CameraNode : public rclcpp::Node
{
public:
    CameraNode() : Node("camera_publisher_node")
    {
    publisher_ = this->create_publisher<sensor_msgs::msg::Image>("camera/image_raw", 10);

    timer_ = this->create_wall_timer(33ms, std::bind(&CameraNode::timer_callback, this));
    
    RCLCPP_INFO(this->get_logger(), "相机节点已启动！");
    }
private:

    void timer_callback()
    {
        auto image_msg = std::make_unique<sensor_msgs::msg::Image>();

        image_msg->header.stamp = this->now();
        image_msg->header.frame_id = "camera_link";

        int width = 640;
        int height = 480;
        image_msg->width = width;
        image_msg->height = height;
        image_msg->encoding = "rgb8";
        image_msg->is_bigendian = false;
        image_msg->step = width * 3;

        image_msg->data.resize(width * height * 3);

        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                int index = (y * width + x) * 3;
                image_msg->data[index] = 0;
                image_msg->data[index + 1] = 0;
                image_msg->data[index + 2] = x % 256;
            }
        }

        publisher_->publish(std::move(image_msg));
    }

    rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr publisher_;
    rclcpp::TimerBase::SharedPtr timer_;
};

int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<CameraNode>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}
*/