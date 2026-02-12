package com.visteon.dvraidl;

interface ILivePreviewCallback {
    void onLivePreviewFrameReceived(in android.os.ParcelFileDescriptor fd, int width, int height, long timestamp);
    void setLivePreview(boolean enable);
}
