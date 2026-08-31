#ifndef DEMO_ARMOR_HPP
#define DEMO_ARMOR_HPP
#include <opencv2/opencv.hpp>
#include <string>
#include <vector>

namespace demo
{
enum Color {red,blue};
const std::vector<std::string> color_name = {"red","blue"};

enum ArmorName
{
  one,
  two,
  three,
  four,
  five,
  sentry,
  outpost,
  base,
  not_armor
};
const std::vector<std::string> ARMOR_NAMES = {"one",    "two",     "three", "four",     "five",
                                              "sentry", "outpost", "base",  "not_armor"};

struct Lightbar
{
    double width,length,angle,angle_error,ratio,size;
    cv::Point2f center,top,bottom,top2bottom;
    Color color;
    int id;

    Lightbar(const cv::RotatedRect &rect_r , int id);
};

struct Armor
{
    Lightbar left,right;
    Color color;
    ArmorName name;
    cv::Point2f center;
    std::vector<cv::Point2f> corners;
    double ratio,side_ratio,roll_error,roll_error_prime;
    bool duplicated;
    double confidence;
    cv::Mat pattern;
    cv::Vec3d xyz_in_camera;  // solver 填:相机坐标系位置(x右 y下 z前,米)
    double distance;          // solver 填:直线距离(米)

    cv::Mat get_roi(const cv::Mat &src,const Armor &armor)const;

    Armor(const Lightbar &left,const Lightbar &right);
};
}

#endif