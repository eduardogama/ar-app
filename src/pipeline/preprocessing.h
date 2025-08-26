#include <opencv2/opencv.hpp>
#include <iostream>
#include <vector>

#include "common/stage.h"


using namespace cv;
using namespace std;


class Preprocessing : public PipelineStage
{
public:
    Preprocessing() = default;
    Preprocessing(
        int FRAME_WIDTH, 
        int FRAME_HEIGHT
    ) : FRAME_WIDTH(FRAME_WIDTH), FRAME_HEIGHT(FRAME_HEIGHT) {}

    shared_ptr<Mat> process(shared_ptr<Mat> frame)
    {
        resize(
            *frame, 
            *frame, 
            Size(FRAME_WIDTH, FRAME_HEIGHT), 
            INTER_LINEAR
        );
        // cvtColor(*frame, *frame, COLOR_BGR2GRAY);

        return frame;
    }


private:    
    int FRAME_WIDTH;
    int FRAME_HEIGHT;
};