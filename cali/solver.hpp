#ifndef DEMO_SOLVER_HPP
#define DEMO_SOLVER_HPP
#include <opencv2/opencv.hpp>
#include "armor.hpp"

namespace cali
{
class Solver
{
    public:
        Solver();
        // 引用传参:算出的位置直接写回 armor 本体(和 classify 同一套路)
        void solve(demo::Armor &armor) const;

    private:

        // —— 真实尺寸表(单位:米)——第 10.3 讲的"参照标准",拿卷尺量你自己的板子核对!
        const float LIGHTBAR_LENGTH = 56e-3;     // 灯条长 56mm
        const float SMALL_ARMOR_WIDTH = 135e-3;  // 左右灯条中心距 135mm

        // 四角真实坐标,以装甲板中心为原点,x 垂直板面、y 横向朝左、z 纵向朝上
        // 顺序必须和 Armor 构造函数里 corners 的顺序一字不差:左上、右上、右下、左下
        const std::vector<cv::Point3f> SMALL_ARMOR_POINTS{
        {0,  SMALL_ARMOR_WIDTH / 2,  LIGHTBAR_LENGTH / 2},
        {0, -SMALL_ARMOR_WIDTH / 2,  LIGHTBAR_LENGTH / 2},
        {0, -SMALL_ARMOR_WIDTH / 2, -LIGHTBAR_LENGTH / 2},
        {0,  SMALL_ARMOR_WIDTH / 2, -LIGHTBAR_LENGTH / 2}};

        cv::Mat camera_matrix_;   // 内参:放大倍率 fx/fy + 光心 cx/cy
        cv::Mat distort_coeffs_;  // 畸变:镜头的"哈哈镜档案"
};
}

#endif
