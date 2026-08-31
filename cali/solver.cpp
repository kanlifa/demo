#include "solver.hpp"

namespace cali
{


Solver::Solver()
{
    // 跑 calibrate 标定你的相机,把打印出的 9+5 个数字抄进来替换,距离才是真的。
    // cx cy 先按"画面宽高的一半"填:1280x720 就是 640,360(不知道分辨率就先跑一次看打印)
    double fx = 1715.481277702687, fy = 1697.749802891184;
    double cx = 868.7838046901271, cy = 453.1110869348073;
    camera_matrix_ = (cv::Mat_<double>(3, 3) << fx, 0, cx,
                                                0, fy, cy,
                                                0, 0, 1);
//    distort_coeffs_ = cv::Mat::zeros(1, 5, CV_64F);  // 畸变先全 0(假装镜头完美)
    distort_coeffs_ = (cv::Mat_<double>(1, 5) << 
    -0.03016190398140982, -0.1089246094167119, -0.005817002335058682, 0.01932168828384485, 0.2025797427175825);  // 占位畸变(假装镜头完美)
}

void Solver::solve(demo::Armor &armor) const
{
    cv::Vec3d rvec, tvec;
    cv::solvePnP(SMALL_ARMOR_POINTS, armor.corners, camera_matrix_, distort_coeffs_,
                 rvec, tvec, false, cv::SOLVEPNP_IPPE);

    // tvec = 相机坐标系里装甲板中心的位置:x 朝右、y 朝下、z 顺镜头朝前,单位米
    armor.xyz_in_camera = tvec;
    armor.distance = cv::norm(tvec);  // 三个数平方和开根号 = 直线距离
}
}
