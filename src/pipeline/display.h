#include <opencv2/opencv.hpp>

#include <iostream>
#include <vector>



using namespace cv;
using namespace std;


class Display : public PipelineStage
{
public:
    Display() 
    {}

    ~Display() 
    {}

    shared_ptr<Mat> process(shared_ptr<Mat> frame)
    {
        imshow("Display", *frame);

        if (waitKey(1) == 'q') {
            return nullptr;
        }

        return frame;
    }

private:
    int iter;

};