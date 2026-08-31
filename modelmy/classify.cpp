#include "classify.hpp"

namespace modelmy
{
    Classifier::Classifier()
    {
        net_ = cv::dnn::readNetFromONNX("./modelmy/tiny_resnet.onnx");
    }

    void Classifier::classify(demo::Armor &armor)
    {
        if(armor.pattern.empty())
        {
            armor.name = demo::ArmorName::not_armor;
            return;
        }
        cv::Mat gray;
        cv::cvtColor(armor.pattern,gray,cv::COLOR_BGR2GRAY);

        auto input = cv::Mat(32,32,CV_8UC1,cv::Scalar(0));
        auto x_ratio = 32.0/gray.cols;
        auto y_ratio = 32.0/gray.rows;
        auto end_ratio = std::min(x_ratio,y_ratio);
        auto h = static_cast<int>(gray.rows*end_ratio);
        auto w = static_cast<int>(gray.cols*end_ratio);

        if(h == 0 || w == 0)
        {
            armor.name = demo::ArmorName::not_armor;
            return;
        }
        auto roi = cv::Rect(0,0,w,h);
        cv::resize(gray,input(roi),{w,h});

        auto blob = cv::dnn::blobFromImage(input, 1.0 / 255.0, cv::Size(), cv::Scalar());
        net_.setInput(blob);
        cv::Mat outputs = net_.forward();

        float max = *std::max_element(outputs.begin<float>(), outputs.end<float>());
        cv::exp(outputs - max, outputs);
        float sum = cv::sum(outputs)[0];
        outputs /= sum;

        double confidence;
        cv::Point label_point;
        cv::minMaxLoc(outputs.reshape(1, 1), nullptr, &confidence, nullptr, &label_point);
        int label_id = label_point.x;

        armor.confidence = confidence;
        armor.name = static_cast<demo::ArmorName>(label_id);
    }

}
