
/******************************************************************************
 *                      Copyright Statement
 *              CONFIDENTIAL VISTEON CORPORATION
 *
 *  This is an unpublished work of authorship, which contains trade secrets,
 *  created in 2017. Visteon Corporation owns all rights to this work and
 *  intends to maintain it in confidence to preserve its trade secret status.
 *  Visteon Corporation reserves the right, under the copyright laws of the
 *  United States or those of any other country that may have jurisdiction,
 *  to protect this work as an unpublished work, in the event of an inadvertent
 *  or deliberate unauthorized publication. Visteon Corporation also reserves
 *  its rights under all copyright laws to protect this work as a published
 *  work, when appropriate. Those having access to this work may not copy it,
 *  use it, modify it or disclose the information contained in it without the
 *  written authorization of Visteon Corporation.
 *
 ******************************************************************************
 *
 *
 *
 *  Author:             chethan TC-->ctc@visteon.com
 *  Compiler/Assembler:
 *  Target Hardware:
 *  Date:               06-06-2023
 *
 ******************************************************************************/



#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <sched.h>
#include <sys/resource.h>

#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>

#include <utils/Timers.h>
#include <GLES3/gl3.h>
#include <GLES3/gl32.h>
#include <GLES3/gl3ext.h>


#include <android/log.h>
#include <myvertices_v1.h>
#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES/gl.h>
#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>
#include <gui/ISurfaceComposer.h>
#include <gui/Surface.h>
#include <gui/SurfaceComposerClient.h>
#include <ui/GraphicBuffer.h>
#include <ui/GraphicBufferAllocator.h>
#include <ui/GraphicBufferMapper.h>
#include <cutils/properties.h>
#include <binder/IServiceManager.h>
#include "pdcRender.h"
#include <thread>
#include "pdczone.h"
#include <rear2sensorvertex.h>
std::thread mthread1;
using namespace std;

pdczone *pdczone::OBJzone = NULL;

pdczone::pdczone()
{
}

/**
 * \fn Copy Constructor
 * \brief
 *  The user of this class is intended to construct in the either of
 *  the ways stated above in this file.
 */
pdczone::pdczone(const pdczone &)
{
}

/**
 * \fn SystemRVCAnim operator
 * \brief
 *  The user of this class should not use assignment operator.
 */
pdczone &pdczone::operator=(const pdczone &)
{
  pdczone *ppdczone = NULL;
  return *ppdczone;
}
/**
 * \fn ~SystemRVCAnim
 * \brief
 *  Destructor
 */
pdczone::~pdczone()
{
  OBJzone = NULL;
  
}

/**
 * @fn getInstance
 * @brief
 *  This method returns an instance of SystemRVCAnim.
 * @return An instance of SystemRVCAnim
 */

pdczone *pdczone::getInstance()
{
  if (NULL == OBJzone)
  {
    OBJzone = new (std::nothrow) pdczone;
  }
  return OBJzone;
}
void pdczone::releaseresource(){

  ALOGD("Opengl releaseresource");
  pdcRender *pdcobj = pdcRender::getInstance();
  pdcobj->deletepdc();

}
void pdczone::pdcwindowinit(/*ANativeWindow*/ EGLNativeWindowType window,string PDC_varient)
{

  pdcRender *pdcobj = pdcRender::getInstance();

  pdcobj->initialize(window,PDC_varient);

  ALOGD("Opengl screen pdcwindowinit initlized");
}
/* void pdczone::pdclibtest()
{
  
pdcRender *pdcobj = pdcRender::getInstance();
  ALOGD("DEBUG_Opengl screen service started VstGlScreen");

  while (1)
  {

   pdcobj->pdcSensor(sensor_RLH, 30);
    pdcobj->pdcSensor(sensor_RMLH, 78);
    pdcobj->pdcSensor(sensor_RMRH, 35);
    pdcobj->pdcSensor(sensor_RRH, 81);
    pdcobj->pdcSensor(sensor_FLH, 65);
    pdcobj->pdcSensor(sensor_FRH, 99);

    pdcobj->renderFrame();

    sleep(1);

    pdcobj->pdcSensor(sensor_RLH, 75);
    pdcobj->pdcSensor(sensor_RMLH, 60);
    pdcobj->pdcSensor(sensor_RMRH, 50);
    pdcobj->pdcSensor(sensor_RRH, 40);
    pdcobj->pdcSensor(sensor_FLH, 29);
    pdcobj->pdcSensor(sensor_FRH, 100);

    pdcobj->renderFrame();

    sleep(1);
    
       pdcobj->pdcSensor(sensor_RLH,1);
       pdcobj->pdcSensor(sensor_RMLH,6);
       pdcobj->pdcSensor(sensor_RMRH,3);
       pdcobj->pdcSensor(sensor_RRH,4);
       pdcobj->pdcSensor(sensor_FLH,2);
       pdcobj->pdcSensor(sensor_FRH,1);
       pdcobj->renderFrame();
       sleep(1);

       pdcobj->pdcSensor(sensor_RLH,2);
       pdcobj->pdcSensor(sensor_RMLH,4);
       pdcobj->pdcSensor(sensor_RMRH,6);
       pdcobj->pdcSensor(sensor_RRH,1);
       pdcobj->pdcSensor(sensor_FLH,3);
       pdcobj->pdcSensor(sensor_FRH,5);
       pdcobj->renderFrame();
       sleep(1);
    
  }
  
} */




void pdczone::Draw4RearsensorPDC(int senState1, int senState2, int senState3, int senState4){
   
      
   
        pdcRender *pdcobj = pdcRender::getInstance();   
        pdcobj->pdcSensor(sensor_RLH,senState1);
        pdcobj->pdcSensor(sensor_RMLH,senState2);
        pdcobj->pdcSensor(sensor_RMRH,senState3);
        pdcobj->pdcSensor(sensor_RRH,senState4);

       pdcobj->renderFrame();
       usleep(300000);


}
/*
void pdczone::Draw3RearsensorPDC(int senState1, int senState2, int senState3){


}
*/

void pdczone::Draw2RearsensorPDC(int senState1, int senState2,int pdcrearfault,int pdcfrontfault){
pdcRender *pdcobj = pdcRender::getInstance();
        pdcobj->pdcSensor(sensor2_RLH,senState1);
        pdcobj->pdcSensor(sensor2_RRH,senState2);
        pdcobj->renderFrame2sensor(pdcrearfault);
        usleep(150000);
}

void pdczone::Draw4RearS_2Fronts(int senState1, int senState2, int senState3, int senState4, int FsenState1, int FsenState2){
  pdcRender *pdcobj = pdcRender::getInstance();
        pdcobj->pdcSensor(sensor_RLH,senState1);
        pdcobj->pdcSensor(sensor_RMLH,senState2);
        pdcobj->pdcSensor(sensor_RMRH,senState3);
        pdcobj->pdcSensor(sensor_RRH,senState4);
        pdcobj->pdcSensor(sensor_FLH,FsenState1);
        pdcobj->pdcSensor(sensor_FRH,FsenState2);

       pdcobj->renderFrame();
       usleep(300000);
  
  }
/*
  void pdczone::Draw3RearS_2Fronts(int senState1, int senState2, int senState3, int FsenState1, int FsenState2){
  
  
  }
*/
void pdczone::Draw2RearS_2Fronts(int senState1, int senState2, int FsenState1, int FsenState2,int pdcrearfault,int pdcfrontfault){
  pdcRender *pdcobj = pdcRender::getInstance();
        pdcobj->pdcSensor(sensor2_RLH,senState1);
        pdcobj->pdcSensor(sensor2_RRH,senState2);
        pdcobj->pdcSensor(sensor_FLH,FsenState1);
        pdcobj->pdcSensor(sensor_FRH,FsenState2);

       pdcobj->renderFrame2sensor(pdcrearfault);
       usleep(300000);
  }


