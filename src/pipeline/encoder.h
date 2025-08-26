#include <opencv2/opencv.hpp>

#include <iostream>
#include <string>
#include <vector>
#include <fstream>

#include "common/stage.h"
#include "common/rtp_port.h"

extern "C" {
    #include <libavcodec/avcodec.h>
    #include <libavformat/avformat.h>
    #include <libswscale/swscale.h>
    #include <libavutil/opt.h>
    #include <libavutil/imgutils.h>
}


using namespace cv;
using namespace std;



class Encoder : public PipelineStage {
public:
    Encoder(shared_ptr<RtpPort> session, string ipAddress) 
    : session(session), 
      ipAddress(ipAddress), 
      encodingType(0), 
      isSendingEnabled(false), 
      ffmpegInitialized(false),
      iter(0)
    {        
        this->fps = 30; // Default FPS
        this->bit_rate = 4 * 1000 * 1000; // 4 Mbps

        this->serDataSize = 0;
        this->maxSerDataSize = 5 * 1000 * 1000;
        this->serData = new uint8_t[this->maxSerDataSize];
        memset(this->serData, 0, this->maxSerDataSize);

        // FFmpeg will be initialized lazily when first frame is processed
    }

    Encoder(int fps, int bit_rate) 
    : encodingType(0), 
      isSendingEnabled(false), 
      ffmpegInitialized(false),
      iter(0)
    {   
        this->fps = fps; // Default FPS
        this->bit_rate = bit_rate; // BitRate

        this->serDataSize = 0;
        this->maxSerDataSize = 5 * 1000 * 1000;
        this->serData = new uint8_t[this->maxSerDataSize];
        memset(this->serData, 0, this->maxSerDataSize);

        // FFmpeg will be initialized lazily when first frame is processed
    }

    ~Encoder()
    {
        if (packet) {
            av_packet_free(&packet);
        }
        if (av_frame) {
            av_frame_free(&av_frame);
        }
        if (sws_ctx) {
            sws_freeContext(sws_ctx);
        }
        if (codec_ctx) {
            avcodec_free_context(&codec_ctx);
        }
        if (serData) {
            delete[] serData;
        }
        if (logFile.is_open()) {
            logFile.close();
        }
    }

    bool initializeFFmpeg(int width, int height)
    {
        // Find H.264 encoder
        codec = const_cast<AVCodec*>(avcodec_find_encoder(AV_CODEC_ID_H264));
        if (!codec) {
            cout << "[Encoder] H.264 codec not found" << endl;
            return false;
        }

        // Allocate codec context
        codec_ctx               = avcodec_alloc_context3(codec);
        codec_ctx->bit_rate     = bit_rate; // 4 Mbps
        codec_ctx->width        = width;
        codec_ctx->height       = height;
        codec_ctx->time_base    = AVRational{1, fps};
        codec_ctx->framerate    = AVRational{fps, 1};
        codec_ctx->delay        = 0;        // https://bit.ly/2NlAtEl
        codec_ctx->gop_size     = 12;       // https://bit.ly/2NtOGit
        codec_ctx->max_b_frames = 0;        // https://bit.ly/3pIMUal
        codec_ctx->pix_fmt      = AV_PIX_FMT_YUV420P;

        // Create options dictionary for codec-specific settings
        av_opt_set(codec_ctx->priv_data, "preset", "ultrafast", 0);
        av_opt_set(codec_ctx->priv_data, "tune", "zerolatency", 0);
        
        // Open codec
        if (avcodec_open2(codec_ctx, codec, nullptr) < 0) {
            cout << "[Encoder] Could not open codec" << endl;
            avcodec_free_context(&codec_ctx);
            return false;
        }

        // Allocate frame
        av_frame = av_frame_alloc();
        if (!av_frame) {
            cout << "[Encoder] Could not allocate frame" << endl;
            avcodec_free_context(&codec_ctx);
            return false;
        }             

        av_frame->width  = codec_ctx->width;
        av_frame->height = codec_ctx->height;
        av_frame->format = codec_ctx->pix_fmt;

        if (av_frame_get_buffer(av_frame, 32) < 0) {
            cout << "[Encoder] Could not allocate frame data" << endl;
            av_frame_free(&av_frame);
            avcodec_free_context(&codec_ctx);
            return false;
        }
        
        // Allocate packet
        packet = av_packet_alloc();
        if (!packet) {
            cout << "[Encoder] Could not allocate packet" << endl;
            av_frame_free(&av_frame);
            avcodec_free_context(&codec_ctx);
            return false;
        }

        // Initialize SWS context for BGR to YUV420P conversion
        sws_ctx = sws_getContext(
            width, 
            height, 
            AV_PIX_FMT_BGR24,
            codec_ctx->width, 
            codec_ctx->height, 
            AV_PIX_FMT_YUV420P,
            SWS_BILINEAR, 
            nullptr, nullptr, nullptr
        );

        if (!sws_ctx) {
            cout << "[Encoder] Could not initialize SWS context" << endl;
            av_packet_free(&packet);
            av_frame_free(&av_frame);
            avcodec_free_context(&codec_ctx);
            
            return false;
        }

        return true;
    }

    bool EncodeFrameH264(shared_ptr<Mat> &frame, vector<uint8_t> &encoded_frame)
    {
        av_packet_unref(packet);

        const uint8_t* src_data[4] = { 
            frame->data, 
            nullptr, nullptr, nullptr 
        };
        
        int src_linesize[4] = { 
            static_cast<int>(frame->step[0]), 
            0, 0, 0 
        };

        sws_scale(
            sws_ctx,
            src_data, 
            src_linesize, 
            0, 
            frame->rows,
            av_frame->data, 
            av_frame->linesize
        );
        
        // Set frame properties
        static int64_t pts = 0;
        av_frame->pts = pts++;

        // Send frame to encoder
        int ret = avcodec_send_frame(codec_ctx, av_frame);
        if (ret < 0) {
            cout << "[Encoder] Error sending frame to encoder" << endl;
            return false;
        }
        
        // Receive encoded packet
        ret = avcodec_receive_packet(codec_ctx, packet);
        if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF) {
            return false;
        } else if (ret < 0) {
            cout << "[Encoder] Error receiving packet from encoder" << endl;
            return false;
        }

        // Copy encoded data to output vector
        encoded_frame.assign(packet->data, packet->data + packet->size);

        if (encoded_frame.empty()) {
            cout << "[Encoder] Empty encoded frame" << endl;
            return false;
        }
        
        return true;
    }

    bool SerializeFrame(vector<uint8_t> &encodedFrame)
    {
        uint32_t seq = iter++;
        uint32_t seqSize = sizeof(seq);
        
        double ts = getNow();
        uint32_t tsSize = sizeof(ts);

        uint32_t ipSize = ipAddress.size();
        uint32_t ipSizeSize = sizeof(ipSize);

        uint32_t dataSize = encodedFrame.size();
        uint32_t dataSizeSize = sizeof(dataSize);
        
        this->serDataSize = seqSize + tsSize + ipSizeSize + dataSizeSize + ipSize + dataSize;

        int offset = 0;
        memcpy(this->serData + offset, &seq, seqSize);
        offset += seqSize;

        memcpy(this->serData + offset, &ts, tsSize);
        offset += tsSize;

        memcpy(this->serData + offset, &ipSize, ipSizeSize);
        offset += ipSizeSize;

        memcpy(this->serData + offset, &dataSize, dataSizeSize);
        offset += dataSizeSize;

        memcpy(this->serData + offset, ipAddress.data(), ipSize);
        offset += ipSize;

        memcpy(this->serData + offset, encodedFrame.data(), dataSize);

        cout << "[Encoder] Serialized frame: seq(" << seq 
             << "), ts(" << ts 
             << "), ip(" << ipAddress 
             << "), size(" << dataSize 
             << "), total size(" << this->serDataSize 
             << ")" << endl;

        if (dataSize > 0){
            return true;
        } else {
            return false;
        }
        
    }

    shared_ptr<Mat> process(shared_ptr<Mat> frame)
    {
        // Initialize FFmpeg if not already done
        if (!ffmpegInitialized) {
            if (initializeFFmpeg(frame->cols, frame->rows)) {
                ffmpegInitialized = true;
            } else {
                cout << "[Encoder] Failed to initialize FFmpeg" << endl;
                return frame;
            }
        }
        
        vector<uint8_t> encodedFrame;
        
        // EncodeFrameJPEG(encodedFrame, frame);
        EncodeFrameH264(frame, encodedFrame);
        
        bool sending = SerializeFrame(encodedFrame);

        if (!sending) {
            return frame;
        }

        // Send the serialized data over the RTP session
        if (session) {
            session->send(this->serData, this->serDataSize);
        }
        
        return frame;
    }

    shared_ptr<Mat> process(shared_ptr<Mat> &frame, vector<uint8_t> &encodedFrame)
    {   
        // Initialize FFmpeg if not already done
        if (!ffmpegInitialized) {
            if (initializeFFmpeg(frame->cols, frame->rows)) {
                ffmpegInitialized = true;
            } else {
                cout << "[Encoder] Failed to initialize FFmpeg" << endl;
                return frame;
            }
        }

        // EncodeFrameJPEG(encodedFrame, frame);
        EncodeFrameH264(frame, encodedFrame);
        
        return frame;
    }

    

private:
    AVCodec* codec = nullptr;
    AVCodecContext* codec_ctx = nullptr;
    AVFrame* av_frame = nullptr;
    AVPacket* packet = nullptr;
    SwsContext* sws_ctx = nullptr;
    
    Mat yuv_frame;

    uint32_t iter;
    string ipAddress;

    int encodingType;
    bool isSendingEnabled;
    bool ffmpegInitialized;

    int fps, bit_rate;


    uint32_t maxSerDataSize;
    uint32_t serDataSize;
    uint8_t* serData;

    shared_ptr<RtpPort> session;
    
    ofstream logFile;
    void openLogFile(string filename) {
        logFile.open(filename, ios::out | ios::app);
        if (!logFile.is_open()) {
            cerr << "Failed to open log file: " << filename << endl;
        }
    }
    void logFrameSize(size_t size) {
        if (logFile.is_open()) {
            logFile << size << endl;
        }
    }
    void closeLogFile() {
        if (logFile.is_open()) {
            logFile.close();
        }
    }
};
