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
 *  Module:           Window.cpp
 *  Description:      this file contains implementaion of RVCguidance overlay surface/window
 *
 *  Project Scope:
 *
 *  Author:           chethan TC--ctc@visteon.com
 *  Compiler/Assembler:
 *  Target Hardware:
 *  Date:
 *
 ******************************************************************************
 *  History:
 ******************************************************************************
 *  06-03-2023     v0.01         Initial version
 ******************************************************************************/

/******************************************************************************
 *                                 System Includes                            *
 ******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <iostream>

#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES/gl.h>
#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>
#include <GLES3/gl3.h>
#include <GLES3/gl32.h>
#include <GLES3/gl3ext.h>
#include <ui/GraphicBuffer.h>
#include <ui/GraphicBufferAllocator.h>
#include <ui/GraphicBufferMapper.h>
#include <cutils/properties.h>
#include <binder/IServiceManager.h>
#include <thread>
#include <mutex>
#include <gui/SurfaceComposerClient.h>
#include <gui/ISurfaceComposer.h>
#include "Window.hpp"
#include "SystemRVCAnim.hpp"
/******************************************************************************
 *                                 Project Includes                           *
 ******************************************************************************/

/******************************************************************************
 *                                 Namespace Declarations                     *
 ******************************************************************************/
using namespace std;
/******************************************************************************
 *                                 Macro Definitions                          *
 ******************************************************************************/

using namespace android;

using android::GraphicBuffer;
using android::GraphicBufferAllocator;
using android::GraphicBufferMapper;
using android::sp;
using Transaction = SurfaceComposerClient::Transaction;
using ::android::sp;
using ::android::Surface;
using ::android::SurfaceComposerClient;
using ::android::SurfaceControl;

sp<SurfaceComposerClient> mFlingers;
sp<SurfaceControl> mFlingerSurfaceControls;
sp<Surface> mFlingerSurfaces;

extern NativeWindowType createNativeWindow(void);

NativeWindowType native_window;
EGLDisplay mDisplay;
EGLSurface mSurfaces;
EGLContext mContexts;
EGLint width;
EGLint height;
GLfloat ratio;
// std::thread mUpdateThreads;
/******************************************************************************
 *                                 Enumeration Declaration                    *
 ******************************************************************************/
/******************************************************************************
 *                                 Type Declaration                           *
 ******************************************************************************/
/******************************************************************************
 *                                  Implementation                            *
 ******************************************************************************/

// EGLNativeWindowTypeREL psNativeWindow;

static const char *getEGLError(void)
{
    switch (eglGetError())
    {
    case EGL_SUCCESS:
        return "EGL_SUCCESS";
    case EGL_NOT_INITIALIZED:
        return "EGL_NOT_INITIALIZED";
    case EGL_BAD_ACCESS:
        return "EGL_BAD_ACCESS";
    case EGL_BAD_ALLOC:
        return "EGL_BAD_ALLOC";
    case EGL_BAD_ATTRIBUTE:
        return "EGL_BAD_ATTRIBUTE";
    case EGL_BAD_CONTEXT:
        return "EGL_BAD_CONTEXT";
    case EGL_BAD_CONFIG:
        return "EGL_BAD_CONFIG";
    case EGL_BAD_CURRENT_SURFACE:
        return "EGL_BAD_CURRENT_SURFACE";
    case EGL_BAD_DISPLAY:
        return "EGL_BAD_DISPLAY";
    case EGL_BAD_SURFACE:
        return "EGL_BAD_SURFACE";
    case EGL_BAD_MATCH:
        return "EGL_BAD_MATCH";
    case EGL_BAD_PARAMETER:
        return "EGL_BAD_PARAMETER";
    case EGL_BAD_NATIVE_PIXMAP:
        return "EGL_BAD_NATIVE_PIXMAP";
    case EGL_BAD_NATIVE_WINDOW:
        return "EGL_BAD_NATIVE_WINDOW";
    case EGL_CONTEXT_LOST:
        return "EGL_CONTEXT_LOST";
    default:
        return "Unknown error";
    }
}
RvcWindow *RvcWindow::pRvcWindowInstance = NULL;

int g_nScreenWidth = 1280;
int g_nScreenHeight = 720;

RvcWindow::RvcWindow()
{
}

RvcWindow::~RvcWindow()
{
}

RvcWindow *RvcWindow::getInstance()
{
    if (NULL == pRvcWindowInstance)
    {
        pRvcWindowInstance = new (std::nothrow) RvcWindow;
    }
    return pRvcWindowInstance;
}
void RvcWindow::ClearColor()
{
    glClearColor(0.0, 0.0, 0.0, 0.0);

    swapBuffers();
    ALOGD("RVCGuidance window Clearcolor called");
}

void RvcWindow::ClearColorwithAlpha()
{

    glClearColor(0.0, 0.0, 0.0, 1.0);
    swapBuffers();
    ALOGD("RVCGuidance window clearalphacolor");
}

void RvcWindow::swapBuffers()
{

    eglSwapBuffers(mDisplay, mSurfaces);

    ALOGD("RVCGuidance Render swapBuffers called");
}
bool RvcWindow::initialize(/*ANativeWindow*/ EGLNativeWindowType window)
{

    const EGLint attribs[] = {
                EGL_BUFFER_SIZE,    32,
                EGL_RED_SIZE, 8,
                EGL_GREEN_SIZE, 8,
                EGL_BLUE_SIZE, 8,
                EGL_ALPHA_SIZE, 8,
                EGL_STENCIL_SIZE,   EGL_DONT_CARE,
                EGL_SAMPLE_BUFFERS, 1,
                EGL_SAMPLES,        4,
                EGL_SURFACE_TYPE,   EGL_WINDOW_BIT,
                EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
                EGL_NONE};
    EGLint format;

    ALOGE("Initializing context");

    if ((mDisplay = eglGetDisplay(EGL_DEFAULT_DISPLAY)) == EGL_NO_DISPLAY)
    {
        ALOGE("eglGetDisplay() returned error %s", getEGLError());
        return false;
    }
    if (!eglInitialize(mDisplay, 0, 0))
    {
        ALOGE("eglInitialize() returned error %s", getEGLError());
        return false;
    }
    // Pick the default configuration
    EGLConfig egl_config = {0};
    EGLint numConfigs = -1;
    if (!eglChooseConfig(mDisplay, attribs, &egl_config, 1, &numConfigs))
    {
        ALOGE("eglChooseConfig() returned error %s", getEGLError());

        return false;
    }

    /* if (!eglGetConfigAttrib(mDisplay, mContexts, EGL_NATIVE_VISUAL_ID, &format)) {
         ALOGE("eglGetConfigAttrib() returned error %s", getEGLError());

         return false;
     }*/

    // ANativeWindow_setBuffersGeometry(window, 0, 0, format);

    if (!(mSurfaces = eglCreateWindowSurface(mDisplay, egl_config, window, 0)))
    {
        ALOGE("eglCreateWindowSurface() returned error %s", getEGLError());

        return false;
    }
    const EGLint context_attribs[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
    if (!(mContexts = eglCreateContext(mDisplay, egl_config, EGL_NO_CONTEXT, context_attribs)))
    {
        ALOGE("eglCreateContext() returned error %s", getEGLError());

        return false;
    }

    if (!eglMakeCurrent(mDisplay, mSurfaces, mSurfaces, mContexts))
    {
        ALOGE("eglMakeCurrent() returned error %s", getEGLError());

        return false;
    }

    if (!eglQuerySurface(mDisplay, mSurfaces, EGL_WIDTH, &g_nScreenWidth) ||
        !eglQuerySurface(mDisplay, mSurfaces, EGL_HEIGHT, &g_nScreenHeight))
    {
        ALOGE("eglQuerySurface() returned error %s", getEGLError());

        return false;
    }

    return true;
}
void RvcWindow::clearguidancewindow(){

    eglMakeCurrent(mDisplay,EGL_NO_SURFACE,EGL_NO_SURFACE, EGL_NO_CONTEXT );
    eglDestroySurface(mDisplay, mSurfaces); 
    eglDestroyContext(mDisplay, mContexts); 
    eglTerminate(mDisplay);
    ALOGD("RVCGuidance clearguidancewindow");
}
/*
bool RvcWindow::initialize()
{

    status_t err;
    mFlingers = new SurfaceComposerClient();
    if (mFlingers == nullptr)
    {
        ALOGD("RVCGuidance SurfaceComposerClient couldn't be allocated");
        return false;
    }
    err = mFlingers->initCheck();
    if (err != NO_ERROR)
    {
        ALOGD("RVCGuidance SurfaceComposerClient::initCheck error: %#x", err);
        return false;
    }

    ALOGD("RVCGuidance screen width==%d screen height=%d", g_nScreenWidth, g_nScreenHeight);
    native_window = createNativeWindow();
    // eglGetDisplay obtains the EGL display connection for the native display native_display.
    mDisplay = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (mDisplay == EGL_NO_DISPLAY)
    {
        ALOGD("RVCGuidance Failed to get egl display");
        return false;
    }
    EGLint major = 3;
    EGLint minor = 0;
    if (!eglInitialize(mDisplay, &major, &minor))
    {
        ALOGD("RVCGuidance Failed to initialize EGL: %s", getEGLError());
        return false;
    }
    const EGLint config_attribs[] = {
        // Tag                  Value
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8,
        EGL_BLUE_SIZE, 8,
        EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 0,
        EGL_NONE};
    // Pick the default configuration
    EGLConfig egl_config = {0};
    EGLint numConfigs = -1;
    eglChooseConfig(mDisplay, config_attribs, &egl_config, 1, &numConfigs);
    if (numConfigs != 1)
    {
        ALOGD("RVCGuidance Didn't find a suitable format for our display window");
        return false;
    }
    // Create the EGL render target surface
    mSurfaces = eglCreateWindowSurface(mDisplay, egl_config, native_window, nullptr);
    if (mSurfaces == EGL_NO_SURFACE)
    {
        ALOGD("RVCGuidance gelCreateWindowSurface failed.");
        return false;
    }
    // Create the EGL context
    // NOTE:  Our shader is  written to require version 3

    const EGLint context_attribs[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
    mContexts = eglCreateContext(mDisplay, egl_config, EGL_NO_CONTEXT, context_attribs);
    if (mContexts == EGL_NO_CONTEXT)
    {
        // cout("Failed to create OpenGL ES Context: %s", getEGLError());
        ALOGD("RVCGuidance Failed to create OpenGL ES Context: %s", getEGLError());
        return false;
    }
    // Activate our render target for drawing
    if (!eglMakeCurrent(mDisplay, mSurfaces, mSurfaces, mContexts))
    {
        // cout("Failed to make the OpenGL ES Context current: %s", getEGLError());

        ALOGD("RVCGuidance Failed to make the OpenGL ES Context curren: %s", getEGLError());
        return false;
    }

    return true;
}



void RvcWindow::hideWindows()
{
    if (mFlingerSurfaceControls != nullptr)
    {
        SurfaceComposerClient::Transaction{}
            .hide(mFlingerSurfaceControls)
            .apply();
    }
}

NativeWindowType createNativeWindow()
{
    NativeWindowType ret = nullptr;

    mFlingers = android::sp<android::SurfaceComposerClient>{new android::SurfaceComposerClient()};
    mFlingerSurfaceControls = mFlingers->createSurface(android::String8("egl-intro"),
                                                       850, 566, PIXEL_FORMAT_RGBA_8888, 0);
    SurfaceComposerClient::Transaction{}
        .setLayer(mFlingerSurfaceControls, 0x7ffffffd)
        //.setLayerStack(mFlingerSurfaceControls, 0)
        .setPosition(mFlingerSurfaceControls, 200, 140)
        .setAlpha(mFlingerSurfaceControls, 1.0)
        .apply();
    if (mFlingerSurfaceControls == nullptr || !mFlingerSurfaceControls->isValid())
    {
        ALOGD("RVCGuidance Failed to create SurfaceControl");
    }
    ret = mFlingerSurfaceControls->getSurface().get();

    ALOGD("RVCGuidance createNativeWindow");
    return ret;
}
*/
