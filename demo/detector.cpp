#include "detector.hpp"

#include <iostream>

namespace demo
{
Detector::Detector()
:binary_threshold_(170),
max_lightbar_angle_error_(0.4),
min_lightbar_ratio_(1.5),
max_armor_ratio_(3),
min_armor_ratio_(1),
max_armor_side_ratio_(2),
max_armor_roll_error_(0.4),
min_lightbar_size(200),
max_armor_roll_error_prime(0.8)
{
}

std::list<Armor> Detector::detect(const cv::Mat &src , bool debug)
{
    cv::Mat src_gray,src_bin;
    cv::cvtColor(src,src_gray,cv::COLOR_BGR2GRAY);
    cv::threshold(src_gray,src_bin,binary_threshold_,255,cv::THRESH_BINARY);

    cv::imshow("src二极化",src_bin);
    
    std::vector<std::vector<cv::Point>> contours;
    std::vector<cv::Vec4i> hierarchy;
    cv::findContours(src_bin,contours,hierarchy,cv::RETR_EXTERNAL,cv::CHAIN_APPROX_SIMPLE);

    std::size_t lightbar_id = 0;
    std::list<Lightbar> lightbars;
    for(const auto &contour:contours)
    {
        auto rect_r = cv::minAreaRect(contour);
        auto lightbar = Lightbar(rect_r,lightbar_id);

        if(is_lightbar(lightbar))
        {
            lightbar.color = get_color(src,contour);
            lightbars.emplace_back(lightbar);
            lightbar_id++;

        }
    }
    lightbars.sort([](const Lightbar &a,const Lightbar &b){return a.center.x < b.center.x;});

    std::list<Armor> armors;
    for(auto left = lightbars.begin();left != lightbars.end();left++)
    {
        for(auto right = std::next(left);right != lightbars.end();right++)
        {
            if(left->color !=right->color) continue;
            auto armor = Armor(*left,*right);

            if(is_armor(armor))
            {
                armor.pattern = armor.get_roi(src,armor);
                classify_er.classify(armor);
                armor.color = left->color;
                armors.emplace_back(armor);
                if (debug){
                    std::cout << "[pair " << left->id << "+" << right->id << "] ratio=" << armor.ratio
                    << " side_ratio=" << armor.side_ratio
                    << " roll_error=" << armor.roll_error
                    << (is_armor(armor) ? "  PASS" : "  fail") << std::endl;        
                    }
            }
            
        }
    }
    if(debug){
        std::cout << "筛选前" << armors.size() << "个装甲板" << std::endl;
    }

    for(auto armor1 = armors.begin();armor1 != armors.end();armor1++)
    {
        for(auto armor2 = std::next(armor1);armor2 != armors.end();armor2++)
        {
            if(armor1->left.id != armor2->left.id && armor1->left.id != armor2->right.id &&
               armor1->right.id != armor2->left.id && armor1->right.id != armor2->right.id)
                continue;
            if (armor1->left.id == armor2->left.id || armor1->right.id == armor2->right.id) 
            {
                auto area1 = armor1->pattern.rows * armor1->pattern.cols;
                auto area2 = armor2->pattern.rows * armor2->pattern.cols;
                if (area1 > area2) armor1->duplicated = true;
                else armor2->duplicated = true;
            }
            if(armor1->right.id == armor2->left.id || armor1->left.id == armor2->right.id)
            {
                if(armor1->confidence > armor2->confidence) armor2->duplicated = true;
                else armor1->duplicated = true;
            }
        }
    }
    for(auto &armor:armors)
    {
        if(armor.name == ArmorName::not_armor) armor.duplicated = true;
    }

    armors.remove_if([&](const Armor & a) { return a.duplicated; });

    if(debug){
        std::cout << "筛选后" << armors.size() << "个装甲板" << std::endl;
    }

    return armors;
}




bool Detector::is_lightbar(const Lightbar &lightbar)
{
    auto size_ok =  lightbar.size > min_lightbar_size;
    auto angle_ok = lightbar.angle_error < max_lightbar_angle_error_;
    auto ratio_ok = lightbar.ratio > min_lightbar_ratio_;
    return size_ok && angle_ok && ratio_ok;
}
bool Detector::is_armor(const Armor &armor)
{
    auto ratio_ok = armor.ratio > min_armor_ratio_ && armor.ratio < max_armor_ratio_;
    auto side_ratio_ok = armor.side_ratio < max_armor_side_ratio_;
    auto roll_error_ok = armor.roll_error < max_armor_roll_error_;
    auto roll_error_prime_ok = armor.roll_error_prime <max_armor_roll_error_prime;
    return ratio_ok && side_ratio_ok && roll_error_ok && roll_error_prime_ok;
}
Color Detector::get_color(const cv::Mat &src , const std::vector<cv::Point> &contours)const
{
    int red_count = 0,blue_count = 0;
    for(const auto &point:contours)
    {
        red_count += src.at<cv::Vec3b>(point)[2];
        blue_count += src.at<cv::Vec3b>(point)[0];
    }
    return red_count > blue_count ? Color::red : Color::blue;
}
}