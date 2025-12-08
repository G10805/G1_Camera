/******************************************************************************
 *                      Copyright Statement
 *              CONFIDENTIAL VISTEON CORPORATION
 *
 *  This is an unpublished work of authorship, which contains trade secrets,
 *  created in 2017. Visteon Corporation owns all rights to this work and
 *  intends to maintain it in confuiDataIdence to preserve its trade secret status.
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
 *  Module:             main.cpp
 *  Description:        This file contains implementation for
 *                      main Entry
 *  Project Scope:      SmartCore
 *
 *  Author:             chethan TC
 *  Compiler/Assembler:
 *  Target Hardware:
 *  Date:               06-03-2023
 *
 ******************************************************************************
 *  History:
 ******************************************************************************
 *  06-03-2023     v0.01   psenthi7      Initial version
 ******************************************************************************/

#include <unistd.h>
#include <stdio.h>
#include <stdint.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <string>
#include <math.h>
#include <sstream>
#include <fstream>
#include <string>
#include <iostream>
#include <iomanip>
#include "tinyxml2.h"
#include "Window.hpp"
#include "SystemRVCAnim.hpp"

#include "fps.hpp"
Fps_counter fps;
using namespace std;
using namespace tinyxml2;
std::thread mUpdateThreads;
SystemRVCAnim *SysObj = NULL;
RvcOverLay *rvcoverlayOBJ = RvcOverLay::getInstance();
void DrawonScreen();

int main(int argc, char *argv[])
{

  ALOGD("DEBUG_Opengl process starts");
  cout << "rvc starts" << endl;
  Fps_counter fps;

  SysObj->initWindow();

  DrawonScreen();

  RvcWindow *windowPtr = RvcWindow::getInstance();
  ALOGD("DEBUG_Opengl process starts");
}

void DrawonScreen()
{

  while (1)
  {
    cout << "rvc process loop started" << endl;
    sleep(3);

    rvcoverlayOBJ->setTyreAngle(-400.00);
    rvcoverlayOBJ->renderFrames();
    sleep(3);
    cout << "curve angle -400" << endl;
    fps.update();
    std::cout << "FPS is: " << fps.get() << std::endl;

    sleep(3);

    rvcoverlayOBJ->setTyreAngle(400.00);
    rvcoverlayOBJ->renderFrames();
    cout << "curve angle +400" << endl;
    sleep(3);
  }

  /*
  rvcoverlayOBJ->setZoneDetectRange(70);
   rvcoverlayOBJ->renderFrames();
 cout<<"ZONE DETECTION AT 70"<<endl;
  sleep(4);

  rvcoverlayOBJ->setZoneDetectRange(100);
   rvcoverlayOBJ->renderFrames();
 cout<<"ZONE DETECTION AT 1000"<<endl;
  sleep(4);

   rvcoverlayOBJ->setZoneDetectRange(0);
   rvcoverlayOBJ->renderFrames();
    sleep(4);
   */
}
