#ifndef __TYPES__
#define __TYPES__


#include <opencv2/core.hpp>
#include <boost/archive/binary_oarchive.hpp>
#include <boost/archive/binary_iarchive.hpp>
#include <boost/iostreams/device/back_inserter.hpp>
#include <boost/iostreams/stream.hpp>

#include "defs.h"


namespace types
{
    template <class T>
    class Message
    {
    public:
        char tag[MSG_TAG_SIZE];
        uint32_t seq;
        double ts;
        uint32_t dataSize;
        T data;

        void printHeader()
        {
            printf("Message Header: %s \n", tag);
            printf("\tseq: %d, ts: %f, dataSize %d\n", seq, ts, dataSize);
        }

        void setHeader(std::string tag, uint32_t seq, double ts, uint32_t dataSize)
        {
            std::strcpy(this->tag, tag.c_str());
            this->seq = seq;
            this->ts = ts;
            this->dataSize = dataSize;
        }

    private:
        friend class boost::serialization::access;
        template <class Archieve>
        void serialize(Archieve &ar, const unsigned int version)
        {
            ar & tag;
            ar & seq;
            ar & ts;
            ar & dataSize;
            ar & data;
        }
    };
    
    
    class Detection
    {
        public:
            int class_id{0};
            float confidence{0.0};
            std::string className{};
            cv::Scalar color{};
            cv::Rect box{};

            // Serialization
            std::string serialize() const {
                std::stringstream ss;
                ss << class_id << ' ' << confidence << ' ' << className << ' ' 
                   << color[0] << ' ' << color[1] << ' ' << color[2] << ' ' << color[3] << ' ' 
                   << box.x << ' ' << box.y << ' ' << box.width << ' ' << box.height;
                
                return ss.str();
            }

            // Deserialization
            static Detection deserialize(const std::string& data) {
                std::stringstream ss(data);
                Detection obj;
                ss >> obj.class_id >> obj.confidence >> obj.className 
                   >> obj.color[0] >> obj.color[1] >> obj.color[2] >> obj.color[3] 
                   >> obj.box.x >> obj.box.y >> obj.box.width >> obj.box.height;

                return obj;
            }
    };
    
    class ObjectPose
    {
      public:
      float rx, ry, rz;
      float tx, ty, tz;
    };


    class DetectionResult
    {
        public:
            std::vector<Detection> detections;

            DetectionResult() {}
            DetectionResult(std::vector<Detection> detections) : detections(detections) {}
    };

}

#endif