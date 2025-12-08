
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
// #include <EGLUtils.h>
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
#include "pdczone.h"

int main()
{

   pdcRender *pdcobj = pdcRender::getInstance();

   pdczone *pdczoneobj = pdczone::getInstance();

   ALOGD("DEBUG_Opengl screen service started VstGlScreen");
   pdcobj->initialize();

   for (;;)
   {

      pdcobj->pdcSensor(sensor_RLH, 30);
      pdcobj->pdcSensor(sensor_RMLH, 78);
      pdcobj->pdcSensor(sensor_RMRH, 35);
      pdcobj->pdcSensor(sensor_RRH, 81);

      pdcobj->renderFrame();
      sleep(3);

      pdcobj->pdcSensor(sensor_RLH, 100);
      pdcobj->pdcSensor(sensor_RMLH, 58);
      pdcobj->pdcSensor(sensor_RMRH, 108);
      pdcobj->pdcSensor(sensor_RRH, 30);

      pdcobj->renderFrame();
      sleep(3);

      pdcobj->pdcSensor(sensor_RLH, 75);
      pdcobj->pdcSensor(sensor_RMLH, 102);
      pdcobj->pdcSensor(sensor_RMRH, 55);
      pdcobj->pdcSensor(sensor_RRH, 110);

      pdcobj->renderFrame();
      sleep(2);
   }
}