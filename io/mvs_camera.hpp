#ifndef MVS_CAMERA_HPP
#define MVS_CAMERA_HPP

// 极简版海康工业相机类（单线程），思路参照真工程 io/hikrobot/hikrobot.cpp
// 用法：
//   MvsCamera camera(5000, 10);          // 曝光 5000 微秒，增益 10
//   cv::Mat frame;
//   while (camera.read(frame)) { ... }   // 和 cap >> frame 一个意思

#include <cstring>
#include <iostream>
#include <opencv2/opencv.hpp>

#include "MvCameraControl.h"  // MVS SDK 的头文件，在 /opt/MVS/include 下

class MvsCamera
{
public:
  MvsCamera(double exposure_us, double gain)
  {
    // 1. 枚举：问系统"接了几台海康 USB 相机？"
    MV_CC_DEVICE_INFO_LIST device_list;
    std::memset(&device_list, 0, sizeof(device_list));
    int ret = MV_CC_EnumDevices(MV_USB_DEVICE, &device_list);
    if (ret != MV_OK || device_list.nDeviceNum == 0) {
      std::cout << "没找到相机！检查 VMware 可移动设备是否已连接" << std::endl;
      return;
    }

    // 2. 拿第 0 台，创建句柄并打开（句柄 = 以后指挥这台相机的遥控器）
    MV_CC_CreateHandle(&handle_, device_list.pDeviceInfo[0]);
    ret = MV_CC_OpenDevice(handle_);
    if (ret != MV_OK) {
      std::cout << "打开相机失败，错误码 " << std::hex << ret << std::endl;
      MV_CC_DestroyHandle(handle_);
      handle_ = nullptr;
      return;
    }

    // 3. 参数：全部手动挡，说一不二
    MV_CC_SetEnumValue(handle_, "TriggerMode", 0);            // 自由采集（不等触发信号）
    MV_CC_SetEnumValue(handle_, "ExposureAuto", 0);           // 关自动曝光
    MV_CC_SetFloatValue(handle_, "ExposureTime", exposure_us);// 曝光，单位微秒
    MV_CC_SetEnumValue(handle_, "GainAuto", 0);               // 关自动增益
    MV_CC_SetFloatValue(handle_, "Gain", gain);

    // 4. 开闸放水
    ret = MV_CC_StartGrabbing(handle_);
    if (ret != MV_OK) {
      std::cout << "开始采集失败，错误码 " << std::hex << ret << std::endl;
      return;
    }
    ok_ = true;
  }

  bool is_open() const { return ok_; }

  // 取一帧，转成 BGR 彩图装进 bgr。成功返回 true。
  bool read(cv::Mat & bgr)
  {
    if (!ok_) return false;

    MV_FRAME_OUT raw;
    std::memset(&raw, 0, sizeof(raw));
    int ret = MV_CC_GetImageBuffer(handle_, &raw, 1000);  // 最多等 1000 毫秒
    if (ret != MV_OK) {
      std::cout << "取帧失败，错误码 " << std::hex << ret << std::endl;
      return false;
    }

    auto & info = raw.stFrameInfo;
    // 工业相机吐出的是传感器原始格式（多为 Bayer 马赛克），要解码成 BGR
    cv::Mat img(info.nHeight, info.nWidth, CV_8UC1, raw.pBufAddr);
    switch (info.enPixelType) {
      // 若画面红蓝颜色反了，把下面四个 2RGB 改成 2BGR（或反过来），现场一试便知
      case PixelType_Gvsp_BayerGR8: cv::cvtColor(img, bgr, cv::COLOR_BayerGR2RGB); break;
      case PixelType_Gvsp_BayerRG8: cv::cvtColor(img, bgr, cv::COLOR_BayerRG2RGB); break;
      case PixelType_Gvsp_BayerGB8: cv::cvtColor(img, bgr, cv::COLOR_BayerGB2RGB); break;
      case PixelType_Gvsp_BayerBG8: cv::cvtColor(img, bgr, cv::COLOR_BayerBG2RGB); break;
      case PixelType_Gvsp_Mono8:    cv::cvtColor(img, bgr, cv::COLOR_GRAY2BGR);    break;
      case PixelType_Gvsp_BGR8_Packed: {
        cv::Mat tmp(info.nHeight, info.nWidth, CV_8UC3, raw.pBufAddr);
        tmp.copyTo(bgr);
        break;
      }
      default:
        std::cout << "未处理的像素格式: " << std::hex << info.enPixelType << std::endl;
        img.copyTo(bgr);
        break;
    }

    MV_CC_FreeImageBuffer(handle_, &raw);  // 缓冲区借完要还
    return true;
  }

  // 析构函数：对象销毁时自动执行，把相机好好关掉还给系统
  ~MvsCamera()
  {
    if (handle_) {
      MV_CC_StopGrabbing(handle_);
      MV_CC_CloseDevice(handle_);
      MV_CC_DestroyHandle(handle_);
    }
  }

private:
  void * handle_ = nullptr;
  bool ok_ = false;
};

#endif  // MVS_CAMERA_HPP
