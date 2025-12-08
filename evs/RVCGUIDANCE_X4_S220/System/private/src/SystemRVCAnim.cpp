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
 *  Module:             SystemRVCAnim.cpp
 *  Description:        This file contains API Calls Implementation
 *
 *  Project Scope:
 *
 *  Author:              chethan TC--ctc@visteon.com
 *  Compiler/Assembler:
 *  Target Hardware:
 *  Date:
 *
 ******************************************************************************
 *  History:
 ******************************************************************************
 *  06-03-2023     v0.01        Initial version
 ******************************************************************************/

/******************************************************************************
 *                                 System Includes                            *
 ******************************************************************************/

#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <iostream>
#include "SystemRVCAnim.hpp"
#include "Window.hpp"
#include <sstream>
#include <fstream>
#include <string.h>
#include <string>
#include "BaseRender.hpp"
#include "RvcOverlay.hpp"
using namespace std;

SystemRVCAnim *SystemRVCAnim::OBJSystemRVCAnim = NULL;
int vehicleVariant = 0;

SystemRVCAnim::SystemRVCAnim()
{
}

/**
 * \fn Copy Constructor
 * \brief
 *  The user of this class is intended to construct in the either of
 *  the ways stated above in this file.
 */
SystemRVCAnim::SystemRVCAnim(const SystemRVCAnim &)
{
}

/**
 * \fn SystemRVCAnim operator
 * \brief
 *  The user of this class should not use assignment operator.
 */
SystemRVCAnim &SystemRVCAnim::operator=(const SystemRVCAnim &)
{
    SystemRVCAnim *pSystemRVCAnim = NULL;
    return *pSystemRVCAnim;
}
/**
 * \fn ~SystemRVCAnim
 * \brief
 *  Destructor
 */
SystemRVCAnim::~SystemRVCAnim()
{
    OBJSystemRVCAnim = NULL;
}

/**
 * @fn getInstance
 * @brief
 *  This method returns an instance of SystemRVCAnim.
 * @return An instance of SystemRVCAnim
 */

SystemRVCAnim *SystemRVCAnim::getInstance()
{
    if (NULL == OBJSystemRVCAnim)
    {
        OBJSystemRVCAnim = new (std::nothrow) SystemRVCAnim;
    }
    return OBJSystemRVCAnim;
}

/**
 * \fn initWindow
 * \brief
 *  Initialize the native window to display the Rvc overlay or Animationon on plane1.
 */
void SystemRVCAnim::initWindow(EGLNativeWindowType window, int var)
{
    ALOGD("RVCGuidance SystemRVCAnim::initWindow --> START");

    vehicleVariant = var;
    RvcOverLay *rvcoverlayOBJ = RvcOverLay::getInstance();

    RvcWindow *windowPtr = RvcWindow::getInstance();

    if (NULL != windowPtr)
    {

        windowPtr->initialize(window);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        ALOGD("RVCGuidance SystemRVCAnim::initWindow --> END  ");
    }
	rvcoverlayOBJ->init();
    rvcoverlayOBJ->initOverlayWindow();
    rvcoverlayOBJ->initconfigfile(vehicleVariant);
    rvcoverlayOBJ->renderFrames();
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void SystemRVCAnim::SetSteeringAngle(float SteeringAngle)
{
    RvcOverLay *rvcoverlayOBJ = RvcOverLay::getInstance();
    ALOGD("RVCGuidance SystemRVCAnim::SetSteeringAngle %f", SteeringAngle);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if(vehicleVariant==VAR_S220 || vehicleVariant==VAR_S240){
        rvcoverlayOBJ->setTyreAngle(SteeringAngle);
    }else if(vehicleVariant==VAR_W502_RVC || vehicleVariant==VAR_W502_FVC){
        rvcoverlayOBJ->setTyreAngleW502(SteeringAngle);
    }else if(vehicleVariant==VAR_S237){
	rvcoverlayOBJ->setTyreAngleS237(SteeringAngle);
    }else if(vehicleVariant==VAR_W618){
	    rvcoverlayOBJ->setTyreAngleW618(SteeringAngle);
    } else {
	rvcoverlayOBJ->setTyreAngle(SteeringAngle);
    }
    rvcoverlayOBJ->renderFrames();
    usleep(200000);
    
}

void SystemRVCAnim::Testangle()
{
    RvcOverLay *rvcoverlayOBJ = RvcOverLay::getInstance();
    while (1)
    {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        cout << "rvc process loop started" << endl;
        sleep(2);

        rvcoverlayOBJ->setTyreAngle(-400.00);
        rvcoverlayOBJ->renderFrames();
        sleep(2);
        cout << "curve angle -400" << endl;
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        sleep(1);

        rvcoverlayOBJ->setTyreAngle(400.00);
        rvcoverlayOBJ->renderFrames();
        cout << "curve angle +400" << endl;
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        sleep(1);
    }
}
void SystemRVCAnim::ClearGuidanceResource(){
   RvcOverLay *rvcoverlayOBJ = RvcOverLay::getInstance();
   RvcWindow *windowPtr = RvcWindow::getInstance();
   rvcoverlayOBJ->deleteResourse();
   windowPtr->clearGuidance();
   ALOGD("ClearGuidanceResource egl resource");
}


/* end of file =============================================================*/
