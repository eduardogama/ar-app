#ifndef DECODER_H
#define DECODER_H


#include "common/inference.h"
#include "common/stage.h"
#include "server/mediadata.h"

extern "C" {
    #include <libavcodec/avcodec.h>
    #include <libavformat/avformat.h>
    #include <libswscale/swscale.h>
    #include <libavutil/imgutils.h>
}


class Decoder : public PipelineStage 
{
public:
    Decoder() 
        : ts(0), 
        seq(0), 
        serFrame(nullptr), 
        serFrameSize(0),
        // Initialize FFmpeg
        codec(nullptr),
        codec_ctx(nullptr),
        av_frame(nullptr),
        packet(nullptr),
        sws_ctx(nullptr),
        initialized(false)
    {
        this->initializeDecoder();
    }

    ~Decoder()
    {}

    void DeserializeEncodedFrame(uint8_t *data, uint32_t size, MediaData &mediaData)
    {
        const uint8_t* ptr = data;
        
        // Deserialize sequence number
        std::memcpy(&mediaData.seq, ptr, seqSize);
        ptr += seqSize;
        
        // Deserialize timestamp
        std::memcpy(&mediaData.ts, ptr, tsSize);
        ptr += tsSize;
        
        // Deserialize IP address
        uint32_t ipSize, frameDataSize;
        
        std::memcpy(&ipSize, ptr, sizeFieldSize);
        ptr += sizeFieldSize;
        
        std::memcpy(&frameDataSize, ptr, sizeFieldSize);
        ptr += sizeFieldSize;
        
        mediaData.ipAddr.reserve(ipSize);
        mediaData.ipAddr.assign(reinterpret_cast<const char*>(ptr), ipSize);
        ptr += ipSize;
        
        mediaData.encodedData.assign(ptr, ptr + frameDataSize);

    }

    Mat DecodeH264Frame(const vector<uint8_t>& encodedData)
    {

        if (encodedData.empty()) {
            cout << "[Decoder] Empty encoded data" << endl;
            return Mat();
        }

        return cv::imdecode(encodedData, cv::IMREAD_COLOR);
    }

    shared_ptr<Mat> process(shared_ptr<Mat> frame)
    {
        uint8_t *serData;
        uint32_t serDataSize;
        MediaData mediaData;
 
        DeserializeEncodedFrame(serData, serDataSize, mediaData);
 
        Mat decodedFrame = imdecode(mediaData.encodedData, cv::IMREAD_COLOR);

        return make_shared<Mat>(decodedFrame);
    }

private:
    bool initializeDecoder()
    {
        // Find H.264 decoder
        codec = avcodec_find_decoder(AV_CODEC_ID_H264);
        if (!codec) {
            cout << "[Decoder] H.264 codec not found" << endl;
            return false;
        }

        // Allocate codec context
        codec_ctx = avcodec_alloc_context3(codec);
        if (!codec_ctx) {
            cout << "[Decoder] Could not allocate codec context" << endl;
            return false;
        }

        // Open codec
        if (avcodec_open2(codec_ctx, codec, nullptr) < 0) {
            cout << "[Decoder] Could not open codec" << endl;
            avcodec_free_context(&codec_ctx);
            return false;
        }

        // Allocate frame
        av_frame = av_frame_alloc();
        if (!av_frame) {
            cout << "[Decoder] Could not allocate frame" << endl;
            avcodec_free_context(&codec_ctx);
            return false;
        }

        // Allocate packet
        packet = av_packet_alloc();
        if (!packet) {
            cout << "[Decoder] Could not allocate packet" << endl;
            av_frame_free(&av_frame);
            avcodec_free_context(&codec_ctx);
            return false;
        }

        return true;
    }

    double ts;
    uint32_t seq;
    uint8_t *serFrame;
    uint32_t serFrameSize;

    vector<uint8_t> deserializedFrame;

    // FFmpeg decoder components
    const AVCodec* codec;
    AVCodecContext* codec_ctx;
    AVFrame* av_frame;
    AVPacket* packet;
    SwsContext* sws_ctx;
    bool initialized;
    
};

#endif // DECODER_H