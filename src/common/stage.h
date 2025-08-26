#ifndef STAGE_H
#define STAGE_H

#include <opencv2/opencv.hpp>
#include <memory>  // Add this line to include the shared_ptr definition

#include "timer.h"


using namespace std;
using namespace cv;


class PipelineStage : public Timer
{
public:
    virtual ~PipelineStage() = default;
    virtual shared_ptr<Mat> process(shared_ptr<Mat> frame) = 0;
};

#endif // STAGE_H