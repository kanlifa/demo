// 相机标定程序:算出你这台相机的 camera_matrix 和 distort_coeffs
// 用法:准备一块 9x6 棋盘格(内角点 8x5),用尺子量一格实际边长,改下面 SQUARE
//      运行后对着棋盘按 空格 采集(找到角点画面会画彩线),采 15~20 张按 c 出结果
#include <iostream>
#include <vector>
#include <opencv2/opencv.hpp>

#include "mvs_camera.hpp"

int main()
{
    const cv::Size board(7, 7);    // 内角点数量:9x6 格的棋盘是 8x5 个内角点
    const double SQUARE = 0.018;   // ⚠ 一格实际边长(米)!用你尺子量出来的数替换

    // 开相机:老规矩,工业相机优先,退回 USB
    MvsCamera mvs(20000, 10);
    cv::VideoCapture cap;
    bool use_mvs = mvs.is_open();
    if (!use_mvs) {
        std::cout << "没找到工业相机,退回 USB 摄像头 cap(1)" << std::endl;
        cap.open(1);
        if (!cap.isOpened()) {
            std::cout << "cap(1) 也打不开!" << std::endl;
            return -1;
        }
    }

    // 棋盘的"真实坐标表":z 全是 0——棋盘也是平面,和装甲板表 x 全 0 同一个道理
    std::vector<cv::Point3f> one_board;
    for (int r = 0; r < board.height; r++)
        for (int c = 0; c < board.width; c++)
            one_board.push_back({(float)(c * SQUARE), (float)(r * SQUARE), 0.0f});

    std::vector<std::vector<cv::Point3f>> obj_points;  // 每张采集图配一份真实表
    std::vector<std::vector<cv::Point2f>> img_points;  // 每张采集图的角点像素

    cv::Mat frame, gray,small;
    
    while (true) {
        bool ok = use_mvs ? mvs.read(frame) : cap.read(frame);
        if (!ok || frame.empty()) break;

        cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
        cv::resize(gray,small,{},0.5,0.5);
        std::vector<cv::Point2f> corners;
        bool found = cv::findChessboardCorners(small, board, corners);  // 自动找内角点
        for(auto &c:corners)
        {
            c*=2;
        }
        cv::drawChessboardCorners(gray, board, corners, found);       // 找到就画出来给你看

        cv::putText(frame, cv::format("captured:%d  space=save c=calib q=quit", (int)img_points.size()),
                    {20, 40}, cv::FONT_HERSHEY_SIMPLEX, 1,
                    found ? cv::Scalar(0, 255, 0) : cv::Scalar(0, 0, 255), 2);
        cv::imshow("calibrate", frame);

        int key = cv::waitKey(1);
        if (key == 'q') break;

        if (key == ' ' && found) {
            // 角点位置再精修到亚像素级(标定要的就是准)
            cv::cornerSubPix(gray, corners, {11, 11}, {-1, -1},
                             cv::TermCriteria(cv::TermCriteria::EPS + cv::TermCriteria::COUNT, 30, 0.001));
            img_points.push_back(corners);
            obj_points.push_back(one_board);
            std::cout << "已采集 " << img_points.size() << " 张(各角度/远近/边角都要拍到)" << std::endl;
        }

        if (key == 'c') {
            if (img_points.size() < 10) {
                std::cout << "至少采 10 张再按 c,现在只有 " << img_points.size() << " 张" << std::endl;
                continue;
            }
            cv::Mat K, D;
            std::vector<cv::Mat> rvecs, tvecs;
            // 反向 PnP:什么样的内参+畸变,才能解释这几十张照片里棋盘的样子
            double err = cv::calibrateCamera(obj_points, img_points, gray.size(), K, D, rvecs, tvecs);
            std::cout << "重投影误差:" << err << " 像素(小于 1 算合格,大了就重拍)" << std::endl;
            std::cout << "camera_matrix =\n" << K << std::endl;
            std::cout << "distort_coeffs =\n" << D << std::endl;
            std::cout << "自检:fx≈fy?  cx≈画面宽一半(" << gray.cols / 2 << ")?  cy≈高一半(" << gray.rows / 2 << ")?" << std::endl;
            std::cout << "合格就把这些数字抄进 solver.cpp 替换占位内参!" << std::endl;
        }
    }
}
