#ifndef LIVEPREVIEW_JNI_HPP
#define LIVEPREVIEW_JNI_HPP

#include <jni.h>

extern "C" JNIEXPORT void JNICALL
Java_com_visteon_dvr_LivePreview_nativeSetSurface(JNIEnv* env, jobject, jobject surface, jint width, jint height);

extern "C" JNIEXPORT void JNICALL
Java_com_visteon_dvr_LivePreview_nativeReleaseLivePreview(JNIEnv* /* env */, jobject);

#endif // LIVEPREVIEW_JNI_HPP
