#include <iostream>
#include "detector.hpp"
#include "solver.hpp"
#include "mvs_camera.hpp"

void draw_armor(cv::Mat &src, const std::list<demo::Armor> &armors);

int main()
{
    // 一、开相机:先找海康工业相机,没接就自动退回 USB 摄像头
    MvsCamera mvs(10000, 10);  // 曝光 5000 微秒、增益 10,打灯条太亮/太暗就改这两个数
    cv::VideoCapture cap;
    bool use_mvs = mvs.is_open();
    if (use_mvs) {
        std::cout << "使用海康工业相机" << std::endl;
    } else {
        std::cout << "没找到工业相机,退回 USB 摄像头 cap(1)" << std::endl;
        cap.open(0);
        if (!cap.isOpened()) {
            std::cout << "cap(1) 也打不开!" << std::endl;
            return -1;
        }
    }

    cv::Mat frame;
    demo::Detector detector;
    cali::Solver solver;

    while (true) {
        bool ok = use_mvs ? mvs.read(frame) : cap.read(frame);
        if (!ok || frame.empty()) {
            std::cout << "取帧失败" << std::endl;
            break;
        }

        auto armors = detector.detect(frame, true);

        for (auto &armor : armors) {
            solver.solve(armor);
            std::cout << "识别:" << demo::ARMOR_NAMES[armor.name]
                      << " 置信度:" << armor.confidence
                      << "  距离:" << armor.distance << " m"
                      << "  xyz=(" << armor.xyz_in_camera[0] << ", "
                      << armor.xyz_in_camera[1] << ", "
                      << armor.xyz_in_camera[2] << ")" << std::endl;
        }

        draw_armor(frame, armors);
        cv::imshow("live", frame);
        std::cout << "width:" << frame.cols << " height:" << frame.rows << std::endl;
        if (cv::waitKey(1) == 'q') break;
    }
}

void draw_armor(cv::Mat &src, const std::list<demo::Armor> &armors)
{
    for (const auto &armor : armors) {
        for (int i = 0; i < 4; i++) {
            cv::line(src, armor.corners[i], armor.corners[(i + 1) % 4], cv::Scalar(0, 255, 0), 1);
        }
        cv::line(src, armor.corners[0], armor.corners[2], cv::Scalar(0, 255, 0), 1);
        cv::line(src, armor.corners[1], armor.corners[3], cv::Scalar(0, 255, 0), 1);

        cv::circle(src, armor.center, 3, cv::Scalar(255, 255, 255), -1);
        cv::putText(src, demo::color_name[armor.color], armor.corners[1] + cv::Point2f(0, -10),
                    cv::FONT_HERSHEY_SIMPLEX, 2, cv::Scalar(0, 255, 0), 3);
        cv::putText(src, demo::ARMOR_NAMES[armor.name], armor.corners[1] + cv::Point2f(0, -60),
                    cv::FONT_HERSHEY_SIMPLEX, 2, cv::Scalar(0, 255, 0), 3);
        // cv::format:像 printf 一样拼字符串,%.2f = 保留两位小数
        cv::putText(src, cv::format("%.2fm", armor.distance), armor.corners[3] + cv::Point2f(0, 40),
                    cv::FONT_HERSHEY_SIMPLEX, 2, cv::Scalar(0, 255, 255), 3);
    }
}
