/**
 * @file max96701.h
 *
 * Copyright (c) 2019, 2021 Qualcomm Technologies, Inc.
 * All Rights Reserved.
 * Confidential and Proprietary - Qualcomm Technologies, Inc.
 */

#ifndef __MAX96701_H__
#define __MAX96701_H__

#include "max96714_lib.h"

/**
 * ISX019
 */
extern max96714_sensor_t max96701_info;

#define _max96701_delay_ 0

#ifdef TATA_CAMERA
#define MAX96701_SER_INIT \
{ \
    /*Slave address of serializer - 0x80*/ \
    /*Camera config*/ \
    { 0x02, 0x1F, _max96701_delay_ }, \
    { 0x07, 0x84, _max96701_delay_ }, \
    { 0x47, 0x29, _max96701_delay_ }, \
    { 0x48, 0x3A, _max96701_delay_ }, \
    { 0x49, 0xB0, _max96701_delay_ }, \
    { 0x4A, 0x06, _max96701_delay_ }, \
    { 0x4B, 0xD6, _max96701_delay_ }, \
    { 0x43, 0x25, _max96701_delay_ }, \
    { 0x20, 0x03, _max96701_delay_ }, \
    { 0x21, 0x04, _max96701_delay_ }, \
    { 0x22, 0x05, _max96701_delay_ }, \
    { 0x23, 0x06, _max96701_delay_ }, \
    { 0x24, 0x07, _max96701_delay_ }, \
    { 0x27, 0x0C, _max96701_delay_ }, \
    { 0x28, 0x0D, _max96701_delay_ }, \
    { 0x29, 0x40, _max96701_delay_ }, \
    { 0x2A, 0x0C, _max96701_delay_ }, \
    { 0x2B, 0x40, _max96701_delay_ }, \
    { 0x2C, 0x40, _max96701_delay_ }, \
    { 0x2D, 0x40, _max96701_delay_ }, \
    { 0x2E, 0x40, _max96701_delay_ }, \
    { 0x2F, 0x40, _max96701_delay_ }, \
    { 0x38, 0x00, _max96701_delay_ }, \
    { 0x39, 0x01, _max96701_delay_ }, \
    { 0x3A, 0x02, _max96701_delay_ }, \
    { 0x3B, 0x40, _max96701_delay_ }, \
    { 0x3C, 0x40, _max96701_delay_ }, \
    { 0x3D, 0x40, _max96701_delay_ }, \
    { 0x3E, 0x40, _max96701_delay_ }, \
    { 0x41, 0x40, _max96701_delay_ }, \
    { 0x67, 0xE4, _max96701_delay_ }, \
    { 0x0F, 0x81, _max96701_delay_ }, \
    { 0x02, 0x1F, _max96701_delay_ }, \
    { 0x04, 0x47, _max96701_delay_ }, \
    { 0x07, 0x84, _max96701_delay_ }, \
    { 0x0F, 0xBE, _max96701_delay_ }, \
    { 0x47, 0x29, _max96701_delay_ }, \
    { 0x48, 0x3A, _max96701_delay_ }, \
    { 0x49, 0xB0, _max96701_delay_ }, \
    { 0x4A, 0x06, _max96701_delay_ }, \
    { 0x4B, 0xD6, _max96701_delay_ }, \
    { 0x4C, 0x00, _max96701_delay_ }, \
    { 0x43, 0x25, _max96701_delay_ }, \
    { 0x67, 0xE4, _max96701_delay_ }, \
    { 0x20, 0x03, _max96701_delay_ }, \
    { 0x21, 0x04, _max96701_delay_ }, \
    { 0x22, 0x05, _max96701_delay_ }, \
    { 0x23, 0x06, _max96701_delay_ }, \
    { 0x24, 0x07, _max96701_delay_ }, \
    { 0x25, 0x40, _max96701_delay_ }, \
    { 0x26, 0x40, _max96701_delay_ }, \
    { 0x27, 0x0C, _max96701_delay_ }, \
    { 0x28, 0x0D, _max96701_delay_ }, \
    { 0x29, 0x40, _max96701_delay_ }, \
    { 0x2A, 0x0C, _max96701_delay_ }, \
    { 0x2B, 0x40, _max96701_delay_ }, \
    { 0x2C, 0x40, _max96701_delay_ }, \
    { 0x2D, 0x40, _max96701_delay_ }, \
    { 0x2E, 0x40, _max96701_delay_ }, \
    { 0x2F, 0x40, _max96701_delay_ }, \
    { 0x30, 0x10, _max96701_delay_ }, \
    { 0x31, 0x11, _max96701_delay_ }, \
    { 0x32, 0x12, _max96701_delay_ }, \
    { 0x33, 0x13, _max96701_delay_ }, \
    { 0x34, 0x14, _max96701_delay_ }, \
    { 0x35, 0x15, _max96701_delay_ }, \
    { 0x36, 0x16, _max96701_delay_ }, \
    { 0x37, 0x17, _max96701_delay_ }, \
    { 0x38, 0x00, _max96701_delay_ }, \
    { 0x39, 0x01, _max96701_delay_ }, \
    { 0x3A, 0x02, _max96701_delay_ }, \
    { 0x3B, 0x40, _max96701_delay_ }, \
    { 0x3C, 0x40, _max96701_delay_ }, \
    { 0x3D, 0x40, _max96701_delay_ }, \
    { 0x3E, 0x40, _max96701_delay_ }, \
    { 0x3F, 0x0C, _max96701_delay_ }, \
    { 0x40, 0x0D, _max96701_delay_ }, \
    { 0x41, 0x40, _max96701_delay_ }, \
    { 0x0F, 0xBF, _max96701_delay_ }, \
    { 0x04, 0x87, _max96701_delay_ }, \
}
#else
#define MAX96701_SER_INIT \
{ \
    /*Slave address of serializer - 0x80*/ \
    /*Camera config*/ \
    { 0x07, 0x80, _max96701_delay_ }, \
    { 0x40, 0x0D, _max96701_delay_new }, \
    { 0x0F, 0xBF, _max96701_delay_ }, \
    { 0x0F, 0x3E, _max96701_delay_ }, \
    { 0x04, 0x87, _max96701_delay_ }, \
}
#endif
// #define serializer_WRITE_DELAY       20000
// #define serializer_WRITE_DELAY_5ms   5000
// #define serializer_WRITE_DELAY_30ms   30000
// #define serializer_WRITE_DELAY_10ms   10000
// #define serializer_WRITE_DELAY_500ms  500000

// //need to modify the below
// #define MAX96701_INIT_LINK_REG_ARRAY \
// { \
//     { 0x04,0x47, serializer_WRITE_DELAY_5ms }, \
//     { 0x07,0x84, _max96715_hd_avm_delay_ }, \
//     { 0x04,0x83, serializer_WRITE_DELAY_30ms }, \
//     { 0x3F,0x0B, serializer_WRITE_DELAY_30ms }, \
//     { 0x67,0xC4, _max96715_hd_avm_delay_ }, \
//     { 0x0F,0xBE, _max96715_hd_avm_delay_ }, \
//     { 0x0F,0xBF, _max96715_hd_avm_delay_ }, \
//     { 0x20,0x07, _max96715_hd_avm_delay_ }, \
//     { 0x21,0x06, _max96715_hd_avm_delay_ }, \
//     { 0x22,0x05, _max96715_hd_avm_delay_ }, \
//     { 0x23,0x04, _max96715_hd_avm_delay_ }, \
//     { 0x24,0x03, _max96715_hd_avm_delay_ }, \
//     { 0x25,0x02, _max96715_hd_avm_delay_ }, \
//     { 0x26,0x01, _max96715_hd_avm_delay_ }, \
//     { 0x27,0x00, _max96715_hd_avm_delay_ }, \
//     { 0x30,0x17, _max96715_hd_avm_delay_ }, \
//     { 0x31,0x16, _max96715_hd_avm_delay_ }, \
//     { 0x32,0x15, _max96715_hd_avm_delay_ }, \
//     { 0x33,0x14, _max96715_hd_avm_delay_ }, \
//     { 0x34,0x13, _max96715_hd_avm_delay_ }, \
//     { 0x35,0x12, _max96715_hd_avm_delay_ }, \
//     { 0x36,0x11, _max96715_hd_avm_delay_ }, \
//     { 0x37,0x10, _max96715_hd_avm_delay_ }, \
//     { 0x40,0x2D, _max96715_hd_avm_delay_ }, \
//     { 0x4D,0xC8, _max96715_hd_avm_delay_ }, \
//     { 0x04,0x87, _max96715_hd_avm_delay_ }, \
//     { 0x06,0xAC, serializer_WRITE_DELAY_10ms }, \
// };

#endif /* __MAX96701_H__ */
