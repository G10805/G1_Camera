#include "DVREmbMetaDataClient.hpp"
#include <opencv2/opencv.hpp>

#define TAG "DVR_METADATA"

#define ALOG(level, tag, ...) __android_log_print(level, tag, __VA_ARGS__)

using namespace cv;

#ifdef DEBUG_ON
void utilWriteRGB(const char* fileName, uint8_t* bgr, int width, int height)
{
        FILE* file = fopen(fileName, "a+");
        if (!file) {
                printf("Failed to open BMP file: %s\n", fileName);
                exit(EXIT_FAILURE);
        }

        uint32_t headers[13];
        int extraBytes = 4 - ((width * 3) % 4);  // row padding
        if (extraBytes == 4) extraBytes = 0;

        int paddedSize = ((width * 3) + extraBytes) * height;
        headers[0] = paddedSize + 54;           // bfSize
        headers[1] = 0;                         // bfReserved
        headers[2] = 54;                        // bfOffBits
        headers[3] = 40;                        // biSize
        headers[4] = width;
        headers[5] = height;

        headers[7] = 0;                         // biCompression
        headers[8] = paddedSize;                // biSizeImage
        headers[9] = 0;                         // biXPelsPerMeter
        headers[10] = 0;                        // biYPelsPerMeter
        headers[11] = 0;                        // biClrUsed
        headers[12] = 0;                        // biClrImportant
        printf("before fwrite \n");
        fwrite("BM", 1, 2, file);
        printf("after fwrite \n");
        fwrite(headers, 4, 13, file);
        //  Write RGB pixel data
        uint8_t padding[3] = {0, 0, 0};
        for (int y = 0; y < height; y++) {

                fwrite(bgr + (width * 3 * y), 3, width, file);  // Write row data
                fwrite(padding, 1, extraBytes, file);           // Write padding
        }
        fclose(file);
}
#endif

DVREmbMetaDataClient::DVREmbMetaDataClient() {};
void DVREmbMetaDataClient::put_text_onFrame_wrapper(unsigned char *cameraFeed ,unsigned char *outData,std::string dvrMetaData)
{
	if(cameraFeed != NULL)
	{
        char date_str[100];
        struct timeval tv;
        struct tm *tm_info;
        Mat rawImage(720, 1920, CV_8UC3,const_cast<unsigned char *> (cameraFeed));

        gettimeofday(&tv, NULL);
        tm_info = localtime(&tv.tv_sec);
        strftime(date_str, sizeof(date_str), "%d/%m/%Y %I:%M:%S %p", tm_info);
        std::string space_str =" ";
        std::string combineVhalData = date_str +space_str+dvrMetaData;

        if(!combineVhalData.empty()){
        cv::putText(rawImage, combineVhalData, cv::Point(65,34),
                FONT_HERSHEY_SIMPLEX, 1, Scalar(103, 103, 103), 2);
        }

        int tileWidth = rawImage.cols / 2;
        int tileHeight = rawImage.rows / 2;
        std::vector<cv::Point> textPositions = {
            cv::Point(10, 350),        // Front:  top-left tile
            cv::Point(970, 350),       // Rear:   top-right tile
            cv::Point(10, 710),        // Left:   bottom-left tile
            cv::Point(970, 710)        // Right:  bottom-right tile
        };
        std::vector<std::string> texts = {
        "Front",
        "Rear",
        "Left",
        "Right"
        };

        for (size_t i = 0; i < texts.size(); ++i) {
            putText(rawImage, texts[i], textPositions[i], FONT_HERSHEY_SIMPLEX, 1, Scalar(190, 190, 190), 2);
        }
        if (outData) {
#ifdef DEBUG_ON
        ALOG(ANDROID_LOG_INFO, TAG, "outData is good");
#endif
        size_t bytes = static_cast<size_t>(rawImage.total() * rawImage.elemSize());
        std::memcpy(outData,rawImage.data, bytes);
        }
	
	}
    else
        return;
}
