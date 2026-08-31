#ifndef DEMO_CLASSIFY_HPP
#define DEMO_CLASSIFY_HPP

#include "armor.hpp"

namespace modelmy
{

struct Classifier
{
    cv::dnn::Net net_;

    Classifier();

    void classify(demo::Armor &armor);
};

}

#endif
