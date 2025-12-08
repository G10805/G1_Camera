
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
#include <string.h>
#include <sys/resource.h>
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>
#include <GLES3/gl3.h>
#include <GLES3/gl32.h>
#include <GLES3/gl3ext.h>
#include <android/log.h>
#include "myvertices_v1.h"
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
#include "front2sensorvertex.h"
#include <thread>
#include <rear2sensorvertex.h>
using namespace android;
using namespace std;
extern "C" EGLAPI const char *eglQueryStringImplementationANDROID(EGLDisplay dpy, EGLint name);

using android::GraphicBuffer;
using android::GraphicBufferAllocator;
using android::GraphicBufferMapper;

using Transaction = SurfaceComposerClient::Transaction;
NativeWindowType createNativeWindows(void);

using ::android::sp;
using ::android::Surface;
using ::android::SurfaceComposerClient;
using ::android::SurfaceControl;

sp<SurfaceComposerClient> mFlingerss;
sp<SurfaceControl> mFlingerSurfaceControlss;
sp<Surface> mFlingerSurfacess;

EGLDisplay mDisplays;
EGLSurface mSurfacess;
EGLContext mContextss;
int widths, heights;

void rear_all_grey();

void front_red_zone(int zone);

void front_yellow_zone(int zone);

void front_green_zone(int zone);

int SCREEN_HEIGHTs = 710; // 1080;
int SCREEN_WIDTHs = 500;
int SCREEN_ys;
int SCREEN_xs;

GLuint simpleTriangleProgram;
GLuint vPosition, texcoord;
GLuint textures[5];

GLuint gProgram;
GLuint gvPositionHandle;
GLuint aColor;
GLuint vertexShader;
GLuint fragmentShader;
GLuint program;

int i = 0;

const float texcoords[] = {
    0.0f, 0.0f,
    0.0f, 1.0f,
    1.0f, 0.0f,
    1.0f, 1.0f};

#define METADATA_SCALE(x) (static_cast<EGLint>(x * EGL_METADATA_SCALING_EXT))

#define LOGI(...) ((void)__android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__))
#define LOGD(...) ((void)__android_log_print(ANDROID_LOG_DEBUG, LOG_TAG, __VA_ARGS__))
#define LOGW(...) ((void)__android_log_print(ANDROID_LOG_WARN, LOG_TAG, __VA_ARGS__))
#define LOGE(...) ((void)__android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__))

static void checkEglError(const char *op, EGLBoolean returnVal = EGL_TRUE)
{
    if (returnVal != EGL_TRUE)
    {
        fprintf(stderr, "%s() returned %d\n", op, returnVal);
    }

    for (EGLint error = eglGetError(); error != EGL_SUCCESS; error = eglGetError())
    {
       
    }
}

#if 0
 static void checkGlError(const char* op) {
    for (GLint error = glGetError(); error; error
            = glGetError()) {
        fprintf(stderr, "after %s() glError (0x%x)\n", op, error);
    }
 }
#endif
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
pdcRender *pdcRender::OBJpdc = NULL;

pdcRender::pdcRender()
{
}

pdcRender::pdcRender(const pdcRender &)
{
}

/**
 * \fn pdcRender operator
 * \brief
 *  The user of this class should not use assignment operator.
 */
pdcRender &pdcRender::operator=(const pdcRender &)
{
    pdcRender *ppdcRender = NULL;
    return *ppdcRender;
}
/**
 * \fn ~pdcRender
 * \brief
 *  Destructor
 */
pdcRender::~pdcRender()
{
   
    OBJpdc = NULL;
    
    
}

/**
 * @fn getInstance
 * @brief
 *  This method returns an instance of SystemRVCAnim.
 * @return An instance of SystemRVCAnim
 */

pdcRender *pdcRender::getInstance()
{
    if (NULL == OBJpdc)
    {
        OBJpdc = new (std::nothrow) pdcRender;
    }
    return OBJpdc;
}

/* [loadShader] */
GLuint loadShader(GLenum shaderType, const char *shaderSource)
{
    GLuint shader = glCreateShader(shaderType);
    if (shader)
    {
        glShaderSource(shader, 1, &shaderSource, NULL);
        glCompileShader(shader);

        GLint compiled = 0;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);

        if (!compiled)
        {
            GLint infoLen = 0;
            glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infoLen);

            if (infoLen)
            {
                char *buf = (char *)malloc(infoLen);

                if (buf)
                {
                    glGetShaderInfoLog(shader, infoLen, NULL, buf);
                    LOGE("Could not Compile Shader %d:\n%s\n", shaderType, buf);
                    free(buf);
                }

                glDeleteShader(shader);
                shader = 0;
            }
        }
    }

    return shader;
}
/* [loadShader] */

/* [createProgram] */
GLuint createProgram(const char *vertexSource, const char *fragmentSource)
{
     vertexShader = loadShader(GL_VERTEX_SHADER, vertexSource);
    if (!vertexShader)
    {
        return 0;
    }

     fragmentShader = loadShader(GL_FRAGMENT_SHADER, fragmentSource);
    if (!fragmentShader)
    {
        return 0;
    }

    program = glCreateProgram();

    if (program)
    {
        glAttachShader(program, vertexShader);
        glAttachShader(program, fragmentShader);

        glLinkProgram(program);
        GLint linkStatus = GL_FALSE;

        glGetProgramiv(program, GL_LINK_STATUS, &linkStatus);

        if (linkStatus != GL_TRUE)
        {
            GLint bufLength = 0;

            glGetProgramiv(program, GL_INFO_LOG_LENGTH, &bufLength);

            if (bufLength)
            {
                char *buf = (char *)malloc(bufLength);

                if (buf)
                {
                    glGetProgramInfoLog(program, bufLength, NULL, buf);
                    LOGE("Could not link program:\n%s\n", buf);
                    free(buf);
                }
            }
            glDeleteProgram(program);
            program = 0;
        }
    }
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    return program;
}

void pdcRender::deletepdc(){

    ALOGD("pdcRender destory");
    glDeleteShader(fragmentShader);
    glDeleteShader(vertexShader);
    glDeleteProgram(program);
    glDeleteProgram(simpleTriangleProgram);
    
    eglMakeCurrent(mDisplays,EGL_NO_SURFACE,EGL_NO_SURFACE, EGL_NO_CONTEXT );
    eglDestroySurface(mDisplays,mSurfacess); 
    eglDestroyContext(mDisplays,mContextss); 
    eglTerminate(mDisplays);

}
bool pdcRender::setupGraphics()
{
    simpleTriangleProgram = createProgram(glVertexShader, glFragmentShader);

    if (!simpleTriangleProgram)
    {
        LOGE("Could not create program");
        return false;
    }

    aColor = glGetAttribLocation(simpleTriangleProgram, "aColor");

    vPosition = glGetAttribLocation(simpleTriangleProgram, "vPosition");
    glEnableVertexAttribArray(vPosition);

    texcoord = glGetAttribLocation(simpleTriangleProgram, "texcoord");
    glEnableVertexAttribArray(texcoord);

    textures[0] = glGetUniformLocation(simpleTriangleProgram, "texture");

   // glViewport(0, 0, 500, 710);

    return true;
}

void pdcRender::load_png(int rvcpdcvarients)
{
    glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 1);
    //glGenTextures(1, textures);
    //glBindTexture(GL_TEXTURE_2D, textures[0]);
   // string carpath; 
   glViewport(0, 0, 500, 710);
    switch(rvcpdcvarients)
    {
    case 3:
	case 0:
      carImageView.reset(createTextureFromPng("/vendor/etc/car.png"));
    break;
    case 4:
      carImageView.reset(createTextureFromPng("/vendor/etc/punch_car.png"));
    break;
    case 1:
    case 5:
      carImageView.reset(createTextureFromPng("/vendor/etc/tiago_car.png"));
    break;
    case 2:
    case 6:
      carImageView.reset(createTextureFromPng("/vendor/etc/tigor_car.png"));
    break;
    
    default:
	  carImageView.reset(createTextureFromPng("/vendor/etc/car.png"));
    break;
        
    }
   
    //PNG png1("/system/etc/car.png");
    //ALOGD("Image: alpha:%d width:%dpx height%dpx", png1.has_alpha(), png1.get_width(), png1.get_height());
    // PNG png1("car_x4.png");
    /*glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, png1.has_alpha() ? GL_RGBA : GL_RGB,
                 png1.get_width(), png1.get_height(),
                 0, png1.has_alpha() ? GL_RGBA : GL_RGB,
                 GL_UNSIGNED_BYTE, png1.get_data());

    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);*/
    //ALOGD("After Image: alpha:%d width:%dpx height%dpx", png1.has_alpha(), png1.get_width(), png1.get_height());
    ALOGD("Load Car Image");
}

void rear_all_grey()
{
    glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
    glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone1);
    glEnableVertexAttribArray(vPosition);
    glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, greyColour);
    glEnableVertexAttribArray(aColor);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 26);

    glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2);
    glEnableVertexAttribArray(vPosition);
    glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, greyColour);
    glEnableVertexAttribArray(aColor);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 26);

    glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone3);
    glEnableVertexAttribArray(vPosition);
    glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, greyColour);
    glEnableVertexAttribArray(aColor);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 26);

    glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
    glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone4);
    glEnableVertexAttribArray(vPosition);
    glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, greyColour);
    glEnableVertexAttribArray(aColor);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 26);

    glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
    glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone5);
    glEnableVertexAttribArray(vPosition);
    glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, greyColour);
    glEnableVertexAttribArray(aColor);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 26);

    glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
    glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone6);
    glEnableVertexAttribArray(vPosition);
    glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, greyColour);
    glEnableVertexAttribArray(aColor);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 26);
}

void pdcRender::zone_RLH(int zone)
{
    switch (zone)
    {
    case 1:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone6_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone5_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone4_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone3_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone1_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);
        break;

    case 2:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone6_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone5_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone4_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone3_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        break;

    case 3:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone6_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone5_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone4_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone3_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);
        break;

    case 4:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone6_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone5_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone4_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);
        break;

    case 5:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone6_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone5_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);
        break;

    case 6:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone6_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);
        break;
    }
}

void pdcRender::zone_RMLH(int zone)
{
    switch (zone)
    {
    case 1:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone6_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone5_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone4_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone3_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone1_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        break;

    case 2:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone6_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone5_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone4_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone3_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        break;

    case 3:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone6_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone5_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone4_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone3_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);
        break;

    case 4:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone6_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone5_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone4_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);
        break;

    case 5:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone6_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone5_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);
        break;

    case 6:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone6_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);
        break;
    }
}
void pdcRender::zone_RMRH(int zone)
{

    switch (zone)
    {

    case 1:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone6_3);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone5_3);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone4_3);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone3_3);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2_3);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone1_3);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        break;

    case 2:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone6_3);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone5_3);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone4_3);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone3_3);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2_3);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        break;

    case 3:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone6_3);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone5_3);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone4_3);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone3_3);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);
        break;

    case 4:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone6_3);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone5_3);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone4_3);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);
        break;

    case 5:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone6_3);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone5_3);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);
        break;

    case 6:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone6_3);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);
        break;
    }
}
void pdcRender::zone_RRH(int zone)
{
    switch (zone)
    {
    case 1:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone6_4);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone5_4);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone4_4);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone3_4);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2_4);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone1_4);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        break;

    case 2:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone6_4);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone5_4);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone4_4);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone3_4);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2_4);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        break;

    case 3:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone6_4);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone5_4);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone4_4);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone3_4);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);
        break;

    case 4:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone6_4);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone5_4);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone4_4);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);
        break;

    case 5:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone6_4);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone5_4);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);
        break;

    case 6:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone6_4);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);
        break;
    }
}

void pdcRender::zone_FLH(int zone)
{

 switch (zone)
    {
    case 1:

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone1_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone2_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone3_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone4_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone5_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone6_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        break;

    case 2:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone2_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone3_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone4_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone5_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone6_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        break;

    case 3:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone3_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone4_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone5_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone6_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        break;

    case 4:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone4_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone5_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone6_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        break;

    case 5:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone5_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone6_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
        break;

    case 6:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone6_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
        break;
    }

     
}

void pdcRender::zone_FRH(int zone)
{

   switch (zone)
    {
    case 1:

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone1_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone2_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone3_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone4_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone5_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone6_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        break;

    case 2:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone2_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone3_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone4_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone5_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone6_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        break;

    case 3:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone3_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone4_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone5_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone6_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        break;

    case 4:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone4_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone5_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone6_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        break;

    case 5:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone5_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone6_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
        break;

    case 6:
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, front2S_zone6_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
        break;
    }
}
void pdcRender::zone_2SRLH(int zone){

    glViewport(100, 0, 300, 710);
    switch (zone)
    {
    case 1:
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R1_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
        
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R2_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
    
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R3_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
    
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R4_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
        
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R5_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R6_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
        
        break;
        
     case 2:

        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R2_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
    
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R3_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
    
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R4_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
        
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R5_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R6_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
        
        break;

    case 3:
       
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R3_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
    
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R4_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
        
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R5_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R6_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
        
        break;

    case 4:
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R4_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
        
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R5_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R6_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
        
        break;

    case 5:
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R5_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R6_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
        
        break;

    case 6:
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R6_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
        
        break;
        
        default:
        
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R1_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, greyColour);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
        
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R2_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, greyColour);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
    
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R3_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, greyColour);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
    
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R4_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, greyColour);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
        
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R5_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, greyColour);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R6_1);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, greyColour);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
        
        break;
        
    }

}
void pdcRender::zone_2SRH(int zone){

  glViewport(100, 0, 300, 710);
    
  switch (zone)
    {
    case 1:
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R1_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
        
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R2_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
    
    
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R3_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
    
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R4_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
    
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R5_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
        
       
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R6_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);    
        
        break;
        
 
     case 2:
       
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R2_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
    
    
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R3_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
    
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R4_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
    
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R5_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
        
       
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R6_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16); 
         
        break;

    case 3:
        
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R3_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
    
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R4_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
    
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R5_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
     
        
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R6_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
        
        break;

    case 4:
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R4_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors1);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
    
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R5_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
       
        
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R6_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
        
        break;

    case 5:
      
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R5_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
       
        
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R6_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
        
        break;
        
    case 6:
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R6_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, triangleColors2);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
        
        break;
        
        default:
         glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R1_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, greyColour);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
        
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R2_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, greyColour);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
    
    
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R3_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, greyColour);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
    
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R4_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, greyColour);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
    
    
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R5_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, greyColour);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
        
       
        glUniform1i(glGetUniformLocation(simpleTriangleProgram, "u_ApplyTexture"), 0);
        glVertexAttribPointer(vPosition, 2, GL_FLOAT, GL_FALSE, 0, zone2R6_2);
        glEnableVertexAttribArray(vPosition);
        glVertexAttribPointer(aColor, 4, GL_FLOAT, GL_FALSE, 0, greyColour);
        glEnableVertexAttribArray(aColor);
        glEnable(GL_MULTISAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 16);
        
        break;
       
      }


}

int pdcRender::getZone(int pdcSensState)
{
    ALOGD("set Rearzone state");
    // Get Zone Details -- Rear
    if (pdcSensState <= ZONE1)
    { // Red Zone 1
        return Z1;
    }
    else if (pdcSensState <= ZONE2)
    { // Red Zone 2
        return Z2;
    }
    else if (pdcSensState <= ZONE4)
    { // Yellow Zone
        if (pdcSensState <= ZONE3)
        {
            return Z3;
        }
        else
        {
            return Z4;
        }
    }
    else
    { // Green Zone
        if (pdcSensState <= ZONE5)
        {
            return Z5;
        }
        else
        {
            return Z6;
        }
    }
}

int pdcRender::getFrontZone(int pdcSensState)

{
    ALOGD("set pdc front zone");
    // Get Zone Details -- Rear
    if (pdcSensState <= FZONE1)
    { // Red Zone 1
        return Z1;
    }
    else if (pdcSensState <= FZONE2)
    { // Red Zone 2
        return Z2;
    }
    else if (pdcSensState <= FZONE4)
    { // Yellow Zone
        if (pdcSensState <= FZONE3)
        {
            return Z3;
        }
        else
        {
            return Z4;
        }
    }
    else
    { // Green Zone
        if (pdcSensState <= FZONE5)
        {
            return Z5;
        }
        else
        {
            return Z6;
        }
    }
}

void pdcRender::pdcSensor(int sensor, int senState)
{
    ALOGD("set PDCsensor state");

    switch (sensor)
    {

    case sensor_RLH:
        zoneRL = senState;
        PDcHuVisualZoneRearLHSensState = senState;
        // zone_RLH(zone);
        break;
    case sensor_RMLH:
        zoneRML = senState;
        PDcHuVisualZoneRearMidLHSensState = senState;
        // zone_RMLH(zone);
        break;
    case sensor_RMRH:
        zoneRMR = senState;
        PDcHuVisualZoneRearMidRHSensState = senState;
        // zone_RMRH(zone);
        break;
    case sensor_RRH:
        zoneRR = senState;
        PDcHuVisualZoneRearRHSensState = senState;
        // zone_RRH(zone);
        break;

    case sensor_FLH:
        zoneFL = senState;
        PDcHuVisualZoneFrontLHSensState = senState;
        break;
        /* case sensor_FMLH:
             zoneFML = getFrontZone(senState);
             PDcHuVisualZoneFrontMidLHSensState = senState;
             break;
         case sensor_FMRH:
             zoneFMR = getFrontZone(senState);
             PDcHuVisualZoneFrontMidRHSensState = senState;
             break;
         */

    case sensor_FRH:
        zoneFR = senState;
        PDcHuVisualZoneFrontRHSensState = senState;
        break;
    case sensor2_RLH:
      zone2RL=senState;   
      break;
      
    case sensor2_RRH:
    zone2RR=senState;     
       break;
    }
}

void pdcRender::renderFrame()
{
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
   

    zone_RLH(zoneRL);
    zone_RMLH(zoneRML);
    zone_RMRH(zoneRMR);
    zone_RRH(zoneRR);

    zone_FLH(zoneFL);
   // zone_FMLH(zoneFML);
    //zone_FMRH(zoneFMR);
    zone_FRH(zoneFR);

    glDisableVertexAttribArray(0); //
    glDisable(GL_TEXTURE_2D);
    load_png(rvcpdcvarient);
    glUseProgram(simpleTriangleProgram);

    glBindTexture(GL_TEXTURE_2D, textures[0]);

    glVertexAttribPointer(texcoord, 2, GL_FLOAT, GL_FALSE, 0, texcoords);
    if(rvcpdcvarient==4){
     glVertexAttribPointer(vPosition, 3, GL_FLOAT, GL_FALSE, 0, triangle_Punchcar_Vertices); //punch vertex car image point change
    }else{
     glVertexAttribPointer(vPosition, 3, GL_FLOAT, GL_FALSE, 0, triangle_car_Vertices); //default vertex point altroz
    
    }
    glEnableVertexAttribArray(vPosition);
    glEnable(GL_MULTISAMPLE);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    // eglSwapBuffers(mDisplays, mSurfacess);

    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
    glHint(GL_POINT_SMOOTH_HINT, GL_NICEST);
    // glHint(GL_POLYGON_SMOOTH_HINT, GL_NICEST);
    glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);

    glEnable(GL_LINE_SMOOTH);
    glEnable(GL_POINT_SMOOTH);
    // glEnable(GL_POLYGON_SMOOTH);
    glEnable(GL_BLEND);
    glEnable(GL_MULTISAMPLE);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glLineWidth(3.0f);
    eglSwapBuffers(mDisplays, mSurfacess);
    ALOGD("PDC render frame called ");
}

void pdcRender::renderFrame2sensor(int pdcrearfault){

    //glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
   if(pdcrearfault!=1){
   ALOGE("renderFrame2sensor %d",pdcrearfault);
    zone_2SRLH(zone2RL);
    zone_2SRH(zone2RR);
    zone_FLH(zoneFL);
    zone_FRH(zoneFR);
    }else{
    ALOGE("renderFrame2sensor fault %d",pdcrearfault);
    zone_2SRLH(0);
    zone_2SRH(0);
    zone_FLH(0);
    zone_FRH(0);
    
    }
    glDisableVertexAttribArray(0); 
    glDisable(GL_TEXTURE_2D);
    load_png(rvcpdcvarient); 
    glUseProgram(simpleTriangleProgram);
    //glBindTexture(GL_TEXTURE_2D, textures[0]);
    glBindTexture(GL_TEXTURE_2D, carImageView->glId());
    glVertexAttribPointer(texcoord, 2, GL_FLOAT, GL_FALSE, 0, texcoords); 
    if(rvcpdcvarient==4){
    glVertexAttribPointer(vPosition, 3, GL_FLOAT, GL_FALSE, 0, triangle_Punchcar_Vertices); //punch vertex car image point change
    }else{
    glVertexAttribPointer(vPosition, 3, GL_FLOAT, GL_FALSE, 0, triangle_TiagoTigor_Vertices); //default vertex point altroz
    }
    glEnableVertexAttribArray(vPosition);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
    glHint(GL_POINT_SMOOTH_HINT, GL_NICEST);
    glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);
    glEnable(GL_LINE_SMOOTH);
    glEnable(GL_POINT_SMOOTH);
    glEnable(GL_BLEND);
    glEnable(GL_MULTISAMPLE);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glLineWidth(3.0f);
    eglSwapBuffers(mDisplays, mSurfacess);
     ALOGD("PDC renderFrame2sensor called ");

}
void printEGLConfiguration(EGLDisplay dpy, EGLConfig config)
{

#define X(VAL)    \
    {             \
        VAL, #VAL \
    }
    struct
    {
        EGLint attribute;
        const char *name;
    } names[] = {
        X(EGL_BUFFER_SIZE),
        X(EGL_ALPHA_SIZE),
        X(EGL_BLUE_SIZE),
        X(EGL_GREEN_SIZE),
        X(EGL_RED_SIZE),
        X(EGL_DEPTH_SIZE),
        X(EGL_STENCIL_SIZE),
        X(EGL_CONFIG_CAVEAT),
        X(EGL_CONFIG_ID),
        X(EGL_LEVEL),
        X(EGL_MAX_PBUFFER_HEIGHT),
        X(EGL_MAX_PBUFFER_PIXELS),
        X(EGL_MAX_PBUFFER_WIDTH),
        X(EGL_NATIVE_RENDERABLE),
        X(EGL_NATIVE_VISUAL_ID),
        X(EGL_NATIVE_VISUAL_TYPE),
        X(EGL_SAMPLES),
        X(EGL_SAMPLE_BUFFERS),
        X(EGL_SURFACE_TYPE),
        X(EGL_TRANSPARENT_TYPE),
        X(EGL_TRANSPARENT_RED_VALUE),
        X(EGL_TRANSPARENT_GREEN_VALUE),
        X(EGL_TRANSPARENT_BLUE_VALUE),
        X(EGL_BIND_TO_TEXTURE_RGB),
        X(EGL_BIND_TO_TEXTURE_RGBA),
        X(EGL_MIN_SWAP_INTERVAL),
        X(EGL_MAX_SWAP_INTERVAL),
        X(EGL_LUMINANCE_SIZE),
        X(EGL_ALPHA_MASK_SIZE),
        X(EGL_COLOR_BUFFER_TYPE),
        X(EGL_RENDERABLE_TYPE),
        X(EGL_CONFORMANT),
    };
#undef X

    for (size_t j = 0; j < sizeof(names) / sizeof(names[0]); j++)
    {
        EGLint value = -1;
        EGLint returnVal = eglGetConfigAttrib(dpy, config, names[j].attribute, &value);
        EGLint error = eglGetError();
        if (returnVal && error == EGL_SUCCESS)
        {
            printf(" %s: ", names[j].name);
            printf("%d (0x%x)", value, value);
        }
    }
    printf("\n");
}

int printEGLConfigurations(EGLDisplay dpy)
{
    EGLint numConfig = 0;
    EGLint returnVal = eglGetConfigs(dpy, NULL, 0, &numConfig);
    checkEglError("eglGetConfigs", returnVal);
    if (!returnVal)
    {
        return false;
    }

    printf("Number of EGL configuration: %d\n", numConfig);

    EGLConfig *configs = (EGLConfig *)malloc(sizeof(EGLConfig) * numConfig);
    if (!configs)
    {
        printf("Could not allocate configs.\n");
        return false;
    }

    returnVal = eglGetConfigs(dpy, configs, numConfig, &numConfig);
    checkEglError("eglGetConfigs", returnVal);
    if (!returnVal)
    {
        free(configs);
        return false;
    }

    for (int i = 0; i < numConfig; i++)
    {
        printf("Configuration %d\n", i);
        printEGLConfiguration(dpy, configs[i]);
    }

    free(configs);
    return true;
}

bool pdcRender::initialize(EGLNativeWindowType window,string PDC_varient)
{
    if (strcmp(PDC_varient.c_str(),"tiagoev_aug_24") == 0) {
    rvcpdcvarient = 1;
    }
    else if (strcmp(PDC_varient.c_str(),"tigorev_aug_24") == 0) {
    rvcpdcvarient = 2;
    }
    else if (strcmp(PDC_varient.c_str(),"altrozpremce_jul_23") == 0) {
    rvcpdcvarient = 3;
    }
    else if (strcmp(PDC_varient.c_str(),"punch_premce_dec_23") == 0) {
    rvcpdcvarient = 4;
    }
    else if (strcmp(PDC_varient.c_str(),"tiago_jun_24") == 0) {
    rvcpdcvarient = 5;
    }
    else if (strcmp(PDC_varient.c_str(),"tigor_jun_24") == 0) {
    rvcpdcvarient = 6;
    }
        
    ALOGD(" rvcpdc varient is %d",rvcpdcvarient);
    const EGLint attribs[] = {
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

    if ((mDisplays = eglGetDisplay(EGL_DEFAULT_DISPLAY)) == EGL_NO_DISPLAY)
    {
        ALOGE("eglGetDisplay() returned error %s", getEGLError());
        return false;
    }
    if (!eglInitialize(mDisplays, 0, 0))
    {
        ALOGE("eglInitialize() returned error %s", getEGLError());
        return false;
    }

    EGLConfig egl_config = {0};
    EGLint numConfigs = -1;
    if (!eglChooseConfig(mDisplays, attribs, &egl_config, 1, &numConfigs))
    {
        ALOGE("eglChooseConfig() returned error %s", getEGLError());

        return false;
    }

    if (!(mSurfacess = eglCreateWindowSurface(mDisplays, egl_config, window, 0)))
    {
        ALOGE("eglCreateWindowSurface() returned error %s", getEGLError());

        return false;
    }
    const EGLint context_attribs[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
    if (!(mContextss = eglCreateContext(mDisplays, egl_config, EGL_NO_CONTEXT, context_attribs)))
    {
        ALOGE("eglCreateContext() returned error %s", getEGLError());

        return false;
    }

    if (!eglMakeCurrent(mDisplays, mSurfacess, mSurfacess, mContextss))
    {
        ALOGE("eglMakeCurrent() returned error %s", getEGLError());

        return false;
    }

    if (!eglQuerySurface(mDisplays, mSurfacess, EGL_WIDTH, &SCREEN_WIDTHs) ||
        !eglQuerySurface(mDisplays, mSurfacess, EGL_HEIGHT, &SCREEN_HEIGHTs))
    {
        ALOGE("eglQuerySurface() returned error %s", getEGLError());


        return false;
    }

    if (!setupGraphics())
    {
        fprintf(stderr, "Could not set up graphics.\n");
        return 0;
    }

    ALOGD("PDCsurfacefrom hmi is success");
    return true;
}
/*
bool pdcRender::initialize()
{
    //
    //  Create the native full screen window and get a suitable configuration to match it
    //
    status_t err;
    mFlingerss = new SurfaceComposerClient();
    if (mFlingerss == nullptr)
    {
        ALOGE("SurfaceComposerClient couldn't be allocated");
        return false;
    }
    err = mFlingerss->initCheck();
    if (err != NO_ERROR)
    {
        ALOGE("SurfaceComposerClient::initCheck error: %#x", err);
        return false;
    }

    native_window = createNativeWindows();
    // eglGetDisplay obtains the EGL display connection for the native display native_display.
    mDisplays = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (mDisplays == EGL_NO_DISPLAY)
    {
        ALOGE("Failed to get egl display");
        return false;
    }
    EGLint major = 3;
    EGLint minor = 0;
    if (!eglInitialize(mDisplays, &major, &minor))
    {
        ALOGE("Failed to initialize EGL: %s", getEGLError());
        return false;
    }
    const EGLint config_attribs[] = {
        // Tag                  Value
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8,
        EGL_BLUE_SIZE, 8,
        EGL_DEPTH_SIZE, 0,
        EGL_NONE};
    // Pick the default configuration
    EGLConfig egl_config = {0};
    EGLint numConfigs = -1;
    eglChooseConfig(mDisplays, config_attribs, &egl_config, 1, &numConfigs);
    if (numConfigs != 1)
    {
        ALOGE("Didn't find a suitable format for our display window");
        return false;
    }
    // Create the EGL render target surface
    mSurfacess = eglCreateWindowSurface(mDisplays, egl_config, native_window, nullptr);
    if (mSurfacess == EGL_NO_SURFACE)
    {
        ALOGE("gelCreateWindowSurface failed.");
        return false;
    }
    // Create the EGL context
    // NOTE:  Our shader is  written to require version 3

    const EGLint context_attribs[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
    mContextss = eglCreateContext(mDisplays, egl_config, EGL_NO_CONTEXT, context_attribs);
    if (mContextss == EGL_NO_CONTEXT)
    {
        ALOGE("Failed to create OpenGL ES Context: %s", getEGLError());
        return false;
    }
    // Activate our render target for drawing
    if (!eglMakeCurrent(mDisplays, mSurfacess, mSurfacess, mContextss))
    {
        ALOGE("Failed to make the OpenGL ES Context current: %s", getEGLError());
        return false;
    }

    if (!setupGraphics())
    {
        fprintf(stderr, "Could not set up graphics.\n");
        return 0;
    }
    ALOGD("PDC surfaceflinger is success");

    return true;
}

NativeWindowType createNativeWindows()
{
    NativeWindowType ret = nullptr;

    mFlingerss = android::sp<android::SurfaceComposerClient>{new android::SurfaceComposerClient()};
    mFlingerSurfaceControlss = mFlingerss->createSurface(android::String8("egl-intro"),
                                                       SCREEN_WIDTHs, SCREEN_HEIGHTs,
                                                       0); // set format to 0 because it is specified by attribute_list like RGBA-format

    SurfaceComposerClient::Transaction{}
        .setPosition(mFlingerSurfaceControlss, SCREEN_xs, SCREEN_ys)
        .setLayer(mFlingerSurfaceControlss, 0x7FFFFFFF) // always on top
        .setLayerStack(mFlingerSurfaceControlss, 0)
        .show(mFlingerSurfaceControlss)
        .apply();
    if (mFlingerSurfaceControlss == nullptr || !mFlingerSurfaceControlss->isValid())
    {
        ALOGE("Failed to create SurfaceControl");
        // return false;
    }
    ret = mFlingerSurfaceControlss->getSurface().get();

    return ret;
}

*/
