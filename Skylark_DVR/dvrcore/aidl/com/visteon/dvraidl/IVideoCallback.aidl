package com.visteon.dvraidl;

interface IVideoCallback {
    // AIDL interface for receiving video frame
    void onVideoFrameReceived(in byte[] data, int offset, int length, long pts);
}