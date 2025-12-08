/*
 * Vision.h
 * 
 * Vision class for managing vision processing tasks.
 * 
 * This class provides functionality for performing various vision processing operations,
 * including fish-eye correction and buffer management.
 * 
 * Developers can instantiate objects of this class to handle vision-related tasks within their applications. 
 * 
 *  Author:             knavjeet@visteon.com
 *  Date:               15-02-2024
 */

#ifndef VISION_H_
#define VISION_H_

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <iostream>
#include <string>
#include <stdint.h>
#include <gui/SurfaceComposerClient.h>

#include "opencv2/opencv.hpp"
#include <CL/cl.h>

using namespace android;
using namespace std;

struct VisionBufferDesc{
  uint32_t bufferId;
  void* buffer;
};

/**
 * Vision class for handling vision processing tasks.
 * 
 * This class encapsulates functionality related to vision processing tasks,
 * including fish-eye correction and buffer management.
 * 
 * Developers can instantiate an object of this class to perform various vision
 * processing operations within their applications.
 */
class Vision {
public:
    Vision();
    ~Vision();

    /*
    * This method reads undistortion map and initializes openCL.
    */
    void visionInit();

    /*
    * Sets vision core params before initialising it.
    */
    static Vision *getInstance();

    /*
    * Create instance of the vision core and return. return already created instance in case it
    * is created before.
    */
    void setVisionParam(int width, int height);

    /*
    * This method checks if vision pass or fails during initialisation .
    */
    bool visionInitStatus(){
        return visionCLInitStatus;
    }

    /*
    * This method sets the permsission to write input buffer to GPU.
    */
    void setWriteAllowed(bool &allowWrite){
        writeAllowed = allowWrite;
    }

    /*
    * This method writes input camera buffer to GPU using CL write operation.
    */
    bool writeBufferToGPU(const VisionBufferDesc& cameraBuffer);    

    /*
    * This method process the uploaded data and read processed data from GPU using CL read operation.
    */
    VisionBufferDesc processNReadBufferFromGPU();

    /*
    * This method releases all the allocated buffers/instances.
    */
    bool visionRelease();

private:
    static Vision *mVision;

    // OpenCL declaration
    cl_int              error_code;
    cl_platform_id      platform_id = NULL;
    cl_uint             num_platform = 0;
    cl_device_id        device_id = 0;
    cl_uint             num_device = 0;
    cl_context          context_id = NULL;
    cl_command_queue    cmd_queue_id1 = NULL;
    cl_command_queue    cmd_queue_id2 = NULL;
    cl_program          program_id = NULL;
    cl_kernel           kernel_id = NULL;
    cl_mem              input_mem_obj = NULL;
    cl_mem              output_mem_obj = NULL;
    cl_mem              input_mapX = NULL;
    cl_mem              input_mapY = NULL;
    cl_mem              input_buffId_obj = NULL;
    cl_mem              output_buffId_obj = NULL;
    cl_int              visionBuffId = -1;

    // Image Dimensions.
    cl_int              frameWidth;
    cl_int              frameHeight;

    //Events
    // cl_event            write_event;
    cl_event            process_event = NULL;
    cl_event            read_event = NULL;

    // globalSize for cl processing
    const size_t        globalSize[2] = { 1280, 960 };

    bool                visionCLInitStatus = false;
    bool                writeAllowed = false;

    void*               undistortData = NULL;
    VisionBufferDesc    visionUndistortBuffer;

    std::mutex          mAccessLock;

    /*
    * This method initializes all required CL intity for vision processing module.
    */
    bool clInitialise();
};

#endif /*VISION_H_*/