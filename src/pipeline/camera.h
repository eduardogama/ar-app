#include <opencv2/opencv.hpp>
#include <iostream>

#include "common/utils.h"
#include "common/stage.h"


using namespace cv;
using namespace std;



class Camera : public PipelineStage
{
public:
    Camera(
        int FRAME_WIDTH = 1080, 
        int FRAME_HEIGHT = 720, 
        string filename = "output_1080p.mp4"
    ) : FRAME_WIDTH(FRAME_WIDTH), FRAME_HEIGHT(FRAME_HEIGHT)
    {
        cap = VideoCapture(filename, CAP_ANY);
        if (!cap.isOpened()) {
            cerr << "Error opeshared_ptr<Mat> framening camera." << endl;
            exit( EXIT_FAILURE );
        }

        cap.set(CAP_PROP_FRAME_WIDTH, FRAME_WIDTH);
        cap.set(CAP_PROP_FRAME_HEIGHT, FRAME_HEIGHT);
    }

    shared_ptr<Mat> process(shared_ptr<Mat> frame) 
    {
        cap >> *frame;
        
        adjust(); 
        return frame;
    }

private:
    VideoCapture cap;
    int FRAME_WIDTH;
    int FRAME_HEIGHT;

};