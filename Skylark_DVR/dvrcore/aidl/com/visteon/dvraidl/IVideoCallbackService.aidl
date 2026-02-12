package com.visteon.dvraidl;

import com.visteon.dvraidl.IVideoCallback;
import com.visteon.dvraidl.ILivePreviewCallback;

interface IVideoCallbackService {
    void registerVideoFrameListener(in IVideoCallback callback);
    void unregisterVideoFrameListener();
    void registerLivePreviewListener(in ILivePreviewCallback callback);
    void unregisterLivePreviewListener();
}
