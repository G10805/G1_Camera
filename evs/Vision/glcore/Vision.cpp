/*
 * Vision.cpp
 * 
 * Vision class for initializing and rendering RVC (Rear View Camera) 
 * view undistortion based on user input.
 * 
 * This class provides implementation for initializing and  rendering
 * the RVC view undistortion based on user  input. It  handles  tasks
 * related to setting up the view and displaying it according to  the
 * user's preferences or requirements.
 *  
 *  Author:             knavjeet@visteon.com
 *  Date:               15-02-2024
 */

#include "Vision.h"
#include "CLRemap.h"
#include "UndistortMap.h"
#include <android-base/logging.h>

// #define TIMER
// #define DUMP_RAW
#ifdef DUMP_RAW
  #define DUMP_FRAME_CNT 50  // Dumps DUMP_FRAME_CNTth frame
  int dump_cnt = 0;
#endif

#define MAX_SOURCE_SIZE (0x100000)

#define PRINT_ERROR_MSG(func, msg, err) \
        if ((err) != CL_SUCCESS) { \
            std::cerr << "Error in " << (func) << ": " << (msg) << " (Error code: " << (err) << ")" << std::endl; \
            ALOGE("VisionCore :: [%s] %s: %d", func, msg, err); \
            return false; \
        } \

#define YUV_CHANNEL 2

Vision* Vision::mVision = NULL;

/**
 * Constructor for the Vision class.
 * 
 * Initializes a new instance of the Vision class.
 */
Vision::Vision(){}

/**
 * Destructor for the Vision class.
 * 
 * Frees resources allocated by the Vision class instance, including OpenCL objects
 * and remapped data.
 * 
 * Note: This destructor assumes that relevant OpenCL objects have been properly
 * initialized and associated with their respective IDs before destruction.
 */
Vision::~Vision()
{
  delete mVision;
  mVision = nullptr;
}

/**
 * Create instance of the vision core.
 * 
 * Create instance of the vision core and return. return already created instance in case it 
 * is created before.
 * 
 * @param 0 Argument.
 * @return  Vision*.
 */
Vision *Vision::getInstance()
{
  if (NULL == mVision)
  {
    mVision = new (std::nothrow) Vision;
  }
  return mVision;
}

/**
 * Sets vision core params.
 * 
 * Sets vision core params before initialising it.
 * 
 * @param width The width of the camera frame.
 * @param height The height of the camera frame.
 */
void Vision::setVisionParam(int width, int height)
{
  frameWidth = width;
  frameHeight = height;
}

/**
 * Initializes vision core.
 * 
 * Initializes vision core by reading undistortion map and creating openCL device.
 * 
 * @param 0 Argument.
 * @return  void.
 */
void Vision::visionInit()
{
  // Initialise CL
  if(!clInitialise()) {
    ALOGE("VisionCore :: [%s] cl init FAILED", __func__);
    visionCLInitStatus = false;
  }else
    visionCLInitStatus = true;
}

/**
 * Initializes the CL based vision processing module.
 * 
 * This function initializes the vision processing module and returns true if successful,
 * otherwise returns false.
 * 
 * @return true if initialization is successful, false otherwise.
 */
bool Vision::clInitialise()
{  
  undistortData = (unsigned char*)malloc(frameWidth * frameHeight * YUV_CHANNEL); // processed image buffer
  if(undistortData == nullptr){
    ALOGE("VisionCore :: [%s]  Memory allocation for undistorted buffer failed", __func__);
    return false;
  }
  memset(undistortData, 0, frameWidth * frameHeight * YUV_CHANNEL);
  
  // Get platform ID
  error_code = clGetPlatformIDs (1, &platform_id, &num_platform);
  PRINT_ERROR_MSG(__func__, "get cl platform ID FAILED", error_code);
  
  // Get device ID
  error_code = clGetDeviceIDs (platform_id, CL_DEVICE_TYPE_GPU, 1, &device_id, &num_device);
  PRINT_ERROR_MSG(__func__, "get cl device ID FAILED", error_code);

  // Create context
  context_id = clCreateContext(NULL, 1, &device_id, NULL, NULL, &error_code);
  PRINT_ERROR_MSG(__func__, "create cl context FAILED", error_code);

  // Create & Build a program and then create corresponding kernel from the REMAP kernel source
  program_id = clCreateProgramWithSource(context_id, 1, (const char **)&kernelCode, NULL, &error_code);
  PRINT_ERROR_MSG(__func__, "create cl program FAILED", error_code);
  if (clBuildProgram (program_id, 1, &device_id, NULL, NULL, NULL) != CL_SUCCESS) {
    char error_log [1024 * 50];
    memset(&(error_log), 0, sizeof(error_log));
    clGetProgramBuildInfo (program_id, device_id, CL_PROGRAM_BUILD_LOG, sizeof (error_log) - 1, error_log, NULL);
    ALOGE("VisionCore :: [%s] build cl program FAILED, build log:%s", __func__, error_log);
    return false;
  }
  kernel_id = clCreateKernel (program_id, "remapUYVYImage", &error_code);
  PRINT_ERROR_MSG(__func__, "create cl kernel FAILED", error_code);

  // Create command queue
  cmd_queue_id1 = clCreateCommandQueue(context_id, device_id, 0, &error_code);
  PRINT_ERROR_MSG(__func__, "create cl command queue 1 FAILED", error_code);
  cmd_queue_id2 = clCreateCommandQueue(context_id, device_id, 0, &error_code);
  PRINT_ERROR_MSG(__func__, "create cl command queue 2 FAILED", error_code);

  // Allocate/Reserve buffers.
  input_mem_obj = clCreateBuffer (context_id, CL_MEM_READ_ONLY , frameWidth * frameHeight * YUV_CHANNEL, NULL, &error_code);
  PRINT_ERROR_MSG(__func__, "input cl buffer allocation FAILED", error_code);
  output_mem_obj = clCreateBuffer (context_id, CL_MEM_WRITE_ONLY, frameWidth * frameHeight * YUV_CHANNEL, NULL, &error_code);
  PRINT_ERROR_MSG(__func__, "output cl buffer allocation FAILED", error_code);
  input_mapX = clCreateBuffer (context_id, CL_MEM_READ_ONLY | CL_MEM_COPY_HOST_PTR, sizeof(float) * MAP_SIZE, mapX, &error_code);
  PRINT_ERROR_MSG(__func__, "mapX cl buffer allocation FAILED", error_code);
  input_mapY = clCreateBuffer (context_id, CL_MEM_READ_ONLY | CL_MEM_COPY_HOST_PTR, sizeof(float) * MAP_SIZE, mapY, &error_code);
  PRINT_ERROR_MSG(__func__, "mapY cl buffer allocation FAILED", error_code);
  input_buffId_obj = clCreateBuffer (context_id, CL_MEM_READ_ONLY, sizeof(cl_int), NULL, &error_code);
  PRINT_ERROR_MSG(__func__, "Input Buffer ID cl buffer allocation FAILED", error_code);
  output_buffId_obj  = clCreateBuffer (context_id, CL_MEM_WRITE_ONLY, sizeof(cl_int), NULL, &error_code);
  PRINT_ERROR_MSG(__func__, "Output Buffer ID cl buffer allocation FAILED", error_code);

  // Set kernel Arguments
  error_code = clSetKernelArg(kernel_id, 0, sizeof(cl_mem),  &input_mem_obj);
  PRINT_ERROR_MSG(__func__, "cl set kernel argument 0 FAILED", error_code);
  error_code = clSetKernelArg(kernel_id, 1, sizeof(cl_mem),  &output_mem_obj);
  PRINT_ERROR_MSG(__func__, "cl set kernel argument 1 FAILED", error_code);
  error_code = clSetKernelArg(kernel_id, 2, sizeof(cl_mem),  &input_mapX);
  PRINT_ERROR_MSG(__func__, "cl set kernel argument 2 FAILED", error_code);
  error_code = clSetKernelArg(kernel_id, 3, sizeof(cl_mem),  &input_mapY);
  PRINT_ERROR_MSG(__func__, "cl set kernel argument 3 FAILED", error_code);
  error_code = clSetKernelArg(kernel_id, 4, sizeof(int), &frameWidth);
  PRINT_ERROR_MSG(__func__, "cl set kernel argument 4 FAILED", error_code);
  error_code = clSetKernelArg(kernel_id, 5, sizeof(int), &frameHeight);
  PRINT_ERROR_MSG(__func__, "cl set kernel argument 5 FAILED", error_code);
  error_code = clSetKernelArg(kernel_id, 6, sizeof(cl_mem),  &input_buffId_obj);
  PRINT_ERROR_MSG(__func__, "cl set kernel argument 6 FAILED", error_code);
  error_code = clSetKernelArg(kernel_id, 7, sizeof(cl_mem),  &output_buffId_obj);
  PRINT_ERROR_MSG(__func__, "cl set kernel argument 7 FAILED", error_code);

  return true;
}

/**
 * Write the camera buffer to GPU.
 * 
 * This function uploads the fish-eye distorted frame buffer
 * to the GPU.
 * 
 * @param cameraBuffer camera distorted buffer.
 * @return true if CL write is successful, false otherwise.
 */
bool Vision::writeBufferToGPU(const VisionBufferDesc& cameraBuffer)
{
  if(writeAllowed){
#ifdef DUMP_RAW
    if(dump_cnt % DUMP_FRAME_CNT == 0){
      char dump_filename[50];
      sprintf(dump_filename, "/data/vendor/evs/yuv_input_image_%d.raw", dump_cnt);
      FILE* dumpFile = fopen(dump_filename, "wb");
      fwrite(cameraBuffer.buffer, sizeof(unsigned char), frameWidth * frameHeight * YUV_CHANNEL, dumpFile);
      fclose(dumpFile);
      ALOGI("VisionCore :: [%s] undistorted image dumped to: %s", __func__, dump_filename);
    }
#endif

#ifdef TIMER
    std::chrono::steady_clock::time_point t1 = std::chrono::steady_clock::now();
#endif

    if((error_code = clEnqueueWriteBuffer(cmd_queue_id1, input_mem_obj, CL_TRUE, 0, frameWidth * frameHeight * YUV_CHANNEL, cameraBuffer.buffer, 0, NULL, NULL /*&write_event*/))!= CL_SUCCESS) {
      ALOGE("VisionCore :: [%s]  ERROR while clEnqueueWriteBuffer 1: %d", __func__, error_code);
      return false;
    }
  
    if((error_code = clEnqueueWriteBuffer(cmd_queue_id1, input_buffId_obj, CL_TRUE, 0, sizeof(cl_int), &cameraBuffer.bufferId, 0, NULL, NULL)) != CL_SUCCESS) {
      ALOGE("VisionCore :: [%s]  ERROR while clEnqueueWriteBuffer 2: %d", __func__, error_code);
      return false;
    }

#ifdef TIMER
    std::chrono::steady_clock::time_point t2 = std::chrono::steady_clock::now();
    int d1 = std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count();
    ALOGD("VisionCore :: [%s] Time taken to write buffer to GPU: %d", __func__, d1);
#endif
  }
  return true;
}

/**
 * Process uploaded buffer to GPU and read it back to HOST.
 * 
 * This function applies fish-eye correction processing to the input data
 * and reads the processed data.
 * 
 * @return vision undistorted buffer desc.
 */
VisionBufferDesc Vision::processNReadBufferFromGPU()
{
#ifdef TIMER
  std::chrono::steady_clock::time_point t1 = std::chrono::steady_clock::now();
#endif

  if((error_code = clEnqueueNDRangeKernel(cmd_queue_id2, kernel_id, 2, NULL, globalSize, NULL, 0, NULL, &process_event)) != CL_SUCCESS) {
    ALOGE("VisionCore :: [%s] ERROR while clEnqueueNDRangeKernel: %d", __func__, error_code);
	 visionUndistortBuffer = {(uint32_t)0, nullptr};
	 return visionUndistortBuffer;
	 
  }
  clWaitForEvents(1, &process_event);
  clReleaseEvent(process_event);

  if ((error_code = clEnqueueReadBuffer(cmd_queue_id2, output_mem_obj, CL_TRUE, 0, frameWidth * frameHeight * YUV_CHANNEL, undistortData, 0, NULL, &read_event)) != CL_SUCCESS) {
    ALOGE("VisionCore :: [%s] ERROR while clEnqueueReadBuffer 2: %d", __func__, error_code);
	visionUndistortBuffer = {(uint32_t)0, nullptr};
	 return visionUndistortBuffer;
  }
  clWaitForEvents(1, &read_event);
  clReleaseEvent(read_event);

  if ((error_code = clEnqueueReadBuffer(cmd_queue_id2, output_buffId_obj, CL_TRUE, 0, sizeof(cl_int), &visionBuffId, 0, NULL, NULL)) != CL_SUCCESS) {
    ALOGE("VisionCore :: [%s] ERROR while clEnqueueReadBuffer 1: %d", __func__, error_code);
	visionUndistortBuffer = {(uint32_t)0, nullptr};
	 return visionUndistortBuffer;
  }
  
  {
  std::lock_guard<std::mutex> lock(mAccessLock);
  visionUndistortBuffer = {(uint32_t)visionBuffId, undistortData};
  }

#ifdef TIMER
  std::chrono::steady_clock::time_point t2 = std::chrono::steady_clock::now();
  int d1 = std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count();
  ALOGD("VisionCore :: [%s] Time taken to process and read buffer from GPU: %d", __func__, d1);
#endif

#ifdef DUMP_RAW
  if(dump_cnt % DUMP_FRAME_CNT == 0){
    char dump_filename[50];
    sprintf(dump_filename, "/data/vendor/evs/yuv_undistort_image_%d.raw", dump_cnt);
    FILE* dumpFile = fopen(dump_filename, "wb");
    fwrite(visionUndistortBuffer.buffer, sizeof(unsigned char), frameWidth * frameHeight * YUV_CHANNEL, dumpFile);
    fclose(dumpFile);
    ALOGI("VisionCore :: [%s] undistorted image dumped to: %s", __func__, dump_filename);
  }
  dump_cnt++;
#endif

  return visionUndistortBuffer;
}

/**
* Releases all the buffer/instances.
*
* This function releases all the allocated buffers and the instances
* created while initialising OpenCL.
*
* @return true if successful.
*/
bool Vision::visionRelease()
{
  ALOGD("VisionCore :: [%s] Vision RELEASE", __func__);

  // Release all the events
  if(read_event != NULL){
    clReleaseEvent(read_event);
    read_event = NULL;
  }
  if(process_event != NULL){
    clReleaseEvent(process_event);
    process_event = NULL;
  }

  // Release Allocated buffers
  if(output_buffId_obj != NULL){
    clReleaseMemObject(output_buffId_obj);
    output_buffId_obj = NULL;
  }
  if(input_buffId_obj != NULL){
    clReleaseMemObject(input_buffId_obj);
    input_buffId_obj = NULL;
  }
  if(input_mapY != NULL){
    clReleaseMemObject(input_mapY);
    input_mapY = NULL;
  }
  if(input_mapX != NULL){
    clReleaseMemObject(input_mapX);
    input_mapX = NULL;
  }
  if(output_mem_obj != NULL){
    clReleaseMemObject(output_mem_obj);
    output_mem_obj = NULL;
  }
  if(input_mem_obj != NULL){
    clReleaseMemObject(input_mem_obj);
    input_mem_obj = NULL;
  }

  if(cmd_queue_id2 != NULL){
    clReleaseCommandQueue(cmd_queue_id2);
    cmd_queue_id2 = NULL;
  }
  if(cmd_queue_id1 != NULL){
    clReleaseCommandQueue(cmd_queue_id1);
    cmd_queue_id1 = NULL;
  }
 
  if(kernel_id != NULL){
    clReleaseKernel(kernel_id);
    kernel_id = NULL;
  }
 
  if(program_id != NULL){
    clReleaseProgram(program_id);
    program_id = NULL;
  }
 
  if(context_id != NULL){
    clReleaseContext(context_id);
    context_id = NULL;
  }
 
  if(device_id != NULL){
    clReleaseDevice(device_id);
    device_id = NULL;
  }
 
  if (undistortData != nullptr) {
    std::free(undistortData);
    undistortData = nullptr;
  }
 
#ifdef DUMP_RAW
  dump_cnt = 0;
#endif
 
  return true;
}
