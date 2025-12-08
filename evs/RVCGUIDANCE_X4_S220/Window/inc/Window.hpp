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
 *  Author:             chethan TC--ctc@visteon.com
 ******************************************************************************/
#ifndef __RVC_WINDOW_H__
#define __RVC_WINDOW_H__
/******************************************************************************
 *                                 System Includes                            *
 ******************************************************************************/
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <iostream>
#include <GLES2/gl2.h>
#include <EGL/egl.h>
// #include "EGL/eglext_REL.h"
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>
#include <GLES3/gl3.h>
#include <GLES3/gl3ext.h>
#include <thread>

#include <EGL/egl.h>
#include <GLES/gl.h>
#include <gui/ISurfaceComposer.h>
#include <gui/Surface.h>
#include <gui/SurfaceComposerClient.h>
#include <android/native_window.h>

class RvcWindow
{
public:
    void eglInit(int displayId, int size);
    static RvcWindow *getInstance();
    void swapBuffers();
    void ClearColor();
    void ClearColorwithAlpha();

  //  bool initialize();
    bool initialize(/*ANativeWindow*/EGLNativeWindowType window);
    void hideWindows();
    void clearGuidance();
protected:
private:
    RvcWindow();
    virtual ~RvcWindow();
    static RvcWindow *pRvcWindowInstance;

protected:
    GLuint textureID;

public:
protected:
};

#endif //__RVC_WINDOW_H__
