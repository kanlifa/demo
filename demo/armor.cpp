#include "armor.hpp"
#include <cmath>

namespace demo
{
Lightbar::Lightbar(const cv::RotatedRect &rect_r , int id):id(id)
{
    std::vector<cv::Point2f> corner(4);
    rect_r.points(&corner[0]);
    std::sort(corner.begin(),corner.end(),[](const cv::Point2f &a,const cv::Point2f &b)
    {
        return a.y < b.y;
    });

    center = rect_r.center;
    top = (corner[1]+corner[0])/2;
    bottom = (corner[2]+corner[3])/2;
    top2bottom = bottom - top;
    width = cv::norm(corner[0]-corner[1]);
    length = cv::norm(top2bottom);
    angle = std::atan2(top2bottom.y,top2bottom.x);
    angle_error = std::abs(angle - CV_PI/2);
    ratio = length/width;
    size = width*length;
}

Armor::Armor(const Lightbar &left,const Lightbar &right):left(left),right(right)
{
    center = (left.center +right.center)/2;

    corners.emplace_back(left.top);
    corners.emplace_back(right.top);
    corners.emplace_back(right.bottom);
    corners.emplace_back(left.bottom);

    auto left2right = right.center - left.center;
    auto armor_width = cv::norm(left2right);
    auto max_lightbar_length = std::max(left.length,right.length);
    auto min_lightbar_length = std::min(left.length,right.length);
    ratio = armor_width/max_lightbar_length;
    side_ratio = max_lightbar_length/min_lightbar_length;

    auto roll = std::atan2(left2right.y,left2right.x);
    roll_error_prime = std::abs(roll);
    auto left_roll_error = std::abs(left.angle - roll-CV_PI/2);
    auto right_roll_error = std::abs(right.angle - roll-CV_PI/2);
    roll_error = std::max(left_roll_error,right_roll_error);

    duplicated = false;
    confidence = 1;
    distance = 0;
}
cv::Mat Armor::get_roi(const cv::Mat &src,const Armor &armor)const
{
  // 延长灯条获得装甲板角点
  // 1.125 = 0.5 * armor_height / lightbar_length = 0.5 * 126mm / 56mm
  auto tl = armor.left.center - armor.left.top2bottom * 1.125;
  auto bl = armor.left.center + armor.left.top2bottom * 1.125;
  auto tr = armor.right.center - armor.right.top2bottom * 1.125;
  auto br = armor.right.center + armor.right.top2bottom * 1.125;

  auto roi_left = std::max<int>(std::min(tl.x, bl.x), 0);
  auto roi_top = std::max<int>(std::min(tl.y, tr.y), 0);
  auto roi_right = std::min<int>(std::max(tr.x, br.x), src.cols);
  auto roi_bottom = std::min<int>(std::max(bl.y, br.y), src.rows);
  auto roi_tl = cv::Point(roi_left, roi_top);
  auto roi_br = cv::Point(roi_right, roi_bottom);
  auto roi = cv::Rect(roi_tl, roi_br);

  return src(roi);
}
}