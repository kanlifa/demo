#ifndef DEMO_DETECTOR_HPP
#define DEMO_DETECTOR_HPP
#include <opencv2/opencv.hpp>
#include <vector>
#include "armor.hpp"
#include "classify.hpp"

namespace demo
{
class Detector
{
    public:
        Detector();
        std::list<Armor> detect(const cv::Mat &src , bool debug = false);
    
    private:
        double binary_threshold_;
        double max_lightbar_angle_error_,
               min_lightbar_ratio_,
               max_armor_ratio_,
               min_armor_ratio_,
               max_armor_side_ratio_,
               max_armor_roll_error_,
               min_lightbar_size,
               max_armor_roll_error_prime;

        modelmy::Classifier classify_er;
        bool is_lightbar(const Lightbar &lightbar);
        bool is_armor(const Armor &armor);

        Color get_color(const cv::Mat &src , const std::vector<cv::Point> &contours)const;

};
}

#endif