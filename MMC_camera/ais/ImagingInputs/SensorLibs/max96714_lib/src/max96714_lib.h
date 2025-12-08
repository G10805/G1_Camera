/**
 * @file max96714_lib.h
 * Copyright (c) 2017-2021 Qualcomm Technologies, Inc.
 * All Rights Reserved.
 * Confidential and Proprietary - Qualcomm Technologies, Inc.
 */

#ifndef __MAX96714_LIB_H__
#define __MAX96714_LIB_H__

#include "sensor_lib.h"
#include <stdbool.h>

//Use this define to simplify max serdes programming
//#define DEBUG_SINGLE_SENSOR

#define DEBUG_SENSOR_NAME SENSOR_MODEL
#include "SensorDebug.h"

#define SENSOR_MODEL "max96714"

#define MSM_DES_0_SLAVEADDR          0xD4   //modified to D4

// #define CAM_SER_BROADCAST_ADDR         0x72

#define MSM_SER_0_SLAVEADDR         0x80
#define MSM_SENSOR_0_SLAVEADDR      0x34

//Addresses after reprogramming the serializer and cameras attached to MAX96714
#define MSM_DES_0_ALIAS_ADDR_CAM_SER_0        0x82      //commented the rest of the addtresses as we are using only one camera  (max96701)
// #define MSM_DES_0_ALIAS_ADDR_CAM_SER_1        0x64
// #define MSM_DES_0_ALIAS_ADDR_CAM_SER_2        0x66
// #define MSM_DES_0_ALIAS_ADDR_CAM_SER_3        0x68

#define MSM_DES_0_ALIAS_ADDR_CAM_SNSR_0       0x36      //commented the rest of the addtresses as we are using only one camera  (isx019)
// #define MSM_DES_0_ALIAS_ADDR_CAM_SNSR_1       0xE2
// #define MSM_DES_0_ALIAS_ADDR_CAM_SNSR_2       0xE4
// #define MSM_DES_0_ALIAS_ADDR_CAM_SNSR_3       0xE6


#define MSM_DES_CHIP_ID_REG_ADDR        0x0D     //id is 0xCB for max96714R
#define MSM_DES_REVISION_REG_ADDR       0x0E    //modified
#define MSM_DES_CTRL3_REG_ADDR          0xBCB    //b'0 is used to check the GMSL2 link lock
// #define MSM_DES_CTRL12_REG_ADDR         0x0A
// #define MSM_DES_CTRL13_REG_ADDR         0x0B
// #define MSM_DES_CTRL14_REG_ADDR         0x0C
#ifdef MAX96714_ENABLE_INTR_HANDLER
    #define MSM_DES_INTR3_REG_ADDR          0x26
    #define MSM_DES_INTR5_REG_ADDR          0x28
    #define MSM_DES_INTR7_REG_ADDR          0x2A
    #define MSM_DES_INTR9_REG_ADDR          0x2C
    #define MSM_DES_INTR_DEC_ERR_MASK       0x0F
    #define MSM_DES_INTR_EOM_ERR_MASK       0xF0
    #define MSM_DES_INTR_CRC_ERR_MASK       0x08
    #define MSM_DES_INTR_IDLE_ERR_MASK      0x0F
#endif
// #define MSM_DES_INTR_PXLCRC_ERR_MASK    0x00

#define MAX_LINK_PIPELINES                1
#define MAXIM96712_INIT_ARRAY_SIZE      128

#define GMLS2_LINK_LOCK_MASK            0x01

struct max96714_context_t;
typedef struct max96714_context_t max96714_context_t;

/*
* Describes the GMSL link for connecting cameras
*/
typedef enum
{
    MAXIM_LINK_A = 0,
    /*
    MAXIM_LINK_B,
    MAXIM_LINK_C,
    MAXIM_LINK_D,
    */
    MAXIM_LINK_MAX
}maxim_link_id_t;

typedef enum
{
    MAXIM_DESER_ID_DEFAULT = 0,
    MAXIM_DESER_ID_MAX96714
}maxim_deser_id_t;

/*
* Describes the type of sensor connected
*/
typedef enum
{
    MAXIM_SENSOR_ID_INVALID,
    MAXIM_SENSOR_ID_MAX96701_SER,
    MAXIM_SENSOR_ID_MAX
}maxim_sensor_id_t;

/*
* Describes the output mode to be configured
*/
typedef enum
{
    MAXIM_OP_MODE_DEFAULT,
    MAXIM_OP_MODE_2_LANES
}maxim_op_mode_t;

typedef enum
{
    INTR_SIGNAL_STATUS_NONE = 0,
    INTR_SIGNAL_STATUS_VALID,
    INTR_SIGNAL_STATUS_LOST,
}maxim_intr_signal_status_t;


typedef struct
{
    maxim_sensor_id_t id;
    unsigned int      mode;
    unsigned int      fsync_mode;
    unsigned int      fsync_freq;
}max96714_topology_sensor_t;

/* Describes configuration topology */
typedef struct
{
    CameraHwBoardType boardType;

    // topology section params
    maxim_op_mode_t opMode;

    max96714_topology_sensor_t sensors[MAXIM_LINK_MAX];

    int num_of_cameras;

    CameraPowerSaveModeType powersave_mode;
}max96714_topology_config_t;

/*
* Describes the MAXIM PIPELINES for serailizer
*/
typedef enum
{
    MAXIM_PIPELINE_X,
    MAXIM_PIPELINE_Y,
    MAXIM_PIPELINE_Z,
    MAXIM_PIPELINE_U,
    MAXIM_PIPELINE_MAX
}maxim_pipeline_id_t;

typedef enum
{
    MAX96714_PIPE_0,
    MAX96714_PIPE_MAX = 8
}max96714_pipe_t;

/*
* Type of data input to the link (serializer)
* We may need set extra settings in case of PARALLEL mode
*/
typedef enum
{
    MAXIM_LINK_TYPE_MIPI,
    MAXIM_LINK_TYPE_PARALLEL
}maxim_link_t;

/*
* Mode for each pipeline
*/
typedef struct
{
    maxim_pipeline_id_t id;
    img_src_mode_t      mode;
    unsigned int        stream_id;
}maxim_pipeline_t;

typedef struct
{
    maxim_link_t     link_type;
    maxim_pipeline_t pipelines[MAX_LINK_PIPELINES];
    uint8 num_pipelines; /*number of ser pipelines used*/
}max96714_link_cfg_t;

/**
 * MAXIM Slave Description
 */
typedef struct
{
    maxim_sensor_id_t id;

    int (*detect)(max96714_context_t* ctxt, uint32 link);
    int (*get_link_cfg)(max96714_context_t* ctxt, uint32 link, max96714_link_cfg_t* p_cfg);

    int (*init_link)(max96714_context_t* ctxt, uint32 link);
    int (*start_link)(max96714_context_t* ctxt, uint32 link);
    int (*stop_link)(max96714_context_t* ctxt, uint32 link);

    // int (*calculate_exposure)(max96714_context_t* ctxt, uint32 link, sensor_exposure_info_t* exposure_info);
    // int (*apply_exposure)(max96714_context_t* ctxt, uint32 link, sensor_exposure_info_t* exposure_info);

    // int (*apply_hdr_exposure)(max96714_context_t* ctxt, uint32 link, qcarcam_hdr_exposure_config_t* hdr_exposure);

    // int (*apply_gamma)(max96714_context_t* ctxt, uint32 link, qcarcam_gamma_config_t* gamma_info);

}max96714_sensor_t;

/**
 * Describes sensor state
 */
typedef enum
{
    SENSOR_STATE_INVALID = 0,
    SENSOR_STATE_SERIALIZER_DETECTED,
    SENSOR_STATE_DETECTED,
    SENSOR_STATE_INITIALIZED,
    SENSOR_STATE_STREAMING,
    SENSOR_STATE_UNSUPPORTED
}max96714_sensor_state_t;

/**
 * Describes the sensor Information
 */
typedef struct
{
    max96714_sensor_state_t state;
    unsigned int serializer_addr;
    unsigned int serializer_alias;
    unsigned int sensor_addr;
    unsigned int sensor_alias;
    unsigned int mode;

    max96714_link_cfg_t link_cfg;

    max96714_sensor_t*   sensor;

    unsigned int signal_status;

    void *pPrivCtxt;
}max96714_sensor_info_t;

/**
 * Describes the different states for MAX96714
 */
typedef enum
{
    MAX96714_STATE_INVALID = 0,
    MAX96714_STATE_DETECTED,
    MAX96714_STATE_INITIALIZED,
    MAX96714_STATE_SUSPEND,
    MAX96714_STATE_STREAMING,
}max96714_state_t;

typedef enum
{
    MAX96714_MODE_LINK_A = 0,
    MAX96714_MODE_LINK_B,
    MAX96714_MODE_LINK_C,
    MAX96714_MODE_LINK_D,
    MAX96714_MODE_SPLITTER
}max96714_link_info_t;

typedef enum
{
    MAX96714_FSYNC_MODE_DISABLED = 0,      // Fsync is disabled
    MAX96714_FSYNC_MODE_EXT_CLK,           // use external 25MHz osc
    MAX96714_FSYNC_MODE_PCLK               // use pclk of incoming video
}max96714_fsync_mode_t;

/**
 * describe internal max96714 pipe configuration
 */
typedef struct
{
    maxim_link_id_t        link; //input link ID
    maxim_pipeline_id_t    input_id; //input pipe ID
    maxim_link_t           link_type;
    img_src_channel_info_t src;  //src channel info
    img_src_channel_info_t dst;  //dst channel mapping
    unsigned int           pipe_override; //override pipe setting
}max96714_pipe_config_t;

/**
 * Gives all the information of MAX96714
 */
struct max96714_context_t
{
    /*must be first element*/
    sensor_lib_t sensor_lib;

    CameraMutex mutex;

    max96714_state_t state;
    unsigned int streaming_src_mask;

    unsigned int revision;
    unsigned int slave_addr;
    max96714_link_info_t link_mode;
    unsigned int num_supported_sensors;
    unsigned int num_connected_sensors;
    unsigned int connected_sensors;
    unsigned int platform_fcn_tbl_initialized;
    sensor_platform_func_table_t platform_fcn_tbl;
    struct camera_i2c_reg_setting init_reg_settings;
    unsigned int rxport_en;

    struct camera_i2c_reg_setting max96714_reg_setting;
    struct camera_i2c_reg_array init_array[MAXIM96712_INIT_ARRAY_SIZE];

    max96714_sensor_info_t max96714_sensors[MAXIM_LINK_MAX];
    max96714_topology_config_t max96714_config;

    img_src_channel_info_t pipelines[MAXIM_PIPELINE_MAX];
    unsigned char pipe_override;

    unsigned int subdev_id;
    void* ctrl;
};

// /* Serializer details - Max96701*/
// typedef struct
// {
//     struct camera_i2c_reg_setting cam_ser_reg_setting;
//     struct camera_i2c_reg_setting cam_sensor_reg_setting;
//     sensor_platform_func_table_t platform_fcn_tbl;

//     unsigned int serializer_addr;
//     unsigned int sensor_addr;

// }max96701_context_t;

typedef enum
{
    CAMERA_NO_LINK_LOCK = 0,
    CAMERA_LINK_LOCKED,   
}max96714_gml_link_lock_t;

/*CONFIGURATION OPTIONS*/
#define _max96714_delay_ 10
#define _max96714_delay_new 100
#define MAX96714_SELECT_LINK_DELAY 50000
// #define MAX96714_LINK_DETECT_DELAY 25000
// #define _max96714_delay1_ 10000
// #define _max96714_select_link_delay_ 100000
// #define _max96714_reset_delay_ 100000


// #define MAX96714_MAX96701_SER_INIT1 \
// { \
//     /*Slave address of serializer - 0x80*/ \
//     /*Enable CLink*/ \
//     { 0x04, 0x47, _max96714_delay_ }, \
// }

#if 0
#define MAX96714_ERRATA_DESER_INIT2 \
{ \
    { 0x147F, 0x68, _max96714_delay_ }, \
    { 0x147E, 0xA8, _max96714_delay_ }, \
    { 0x14A3, 0x30, _max96714_delay_ }, \
    { 0x14D8, 0x07, _max96714_delay_ }, \
    { 0x14A5, 0x70, _max96714_delay_ }, \
    { 0x1445, 0x80, _max96714_delay_ }, \
}
#endif

#define MAX96714_DESER_INIT2 \
{ \
    /*Slave address of deserializer - 0xd4*/ \
    /*CSI output disabled*/ \
    { 0x0313, 0x00, _max96714_delay_ }, \
    { 0x0005, 0x80, _max96714_delay_ }, \
    { 0x0B07, 0x04, _max96714_delay_ }, \
    { 0x0B0F, 0x01, _max96714_delay_ }, \
    { 0x0316, 0x40, _max96714_delay_ }, \
    { 0x0317, 0x0E, _max96714_delay_ }, \
    { 0x0319, 0x08, _max96714_delay_ }, \
    { 0x031D, 0x80, _max96714_delay_ }, \
    { 0x0B96, 0x1B, _max96714_delay_ }, \
    { 0x0BA7, 0x45, _max96714_delay_ }, \
    { 0x0010, 0x01, _max96714_delay_new }, \
    { 0x0161, 0x00, _max96714_delay_ }, \
    { 0x044B, 0x07, _max96714_delay_ }, \
    { 0x044C, 0x00, _max96714_delay_ }, \
    { 0x044D, 0x1E, _max96714_delay_ }, \
    { 0x044E, 0x1E, _max96714_delay_ }, \
    { 0x044F, 0x00, _max96714_delay_ }, \
    { 0x0450, 0x00, _max96714_delay_ }, \
    { 0x0451, 0x01, _max96714_delay_ }, \
    { 0x0452, 0x01, _max96714_delay_ }, \
    { 0x046D, 0x15, _max96714_delay_ }, \
    { 0x044A, 0xD0, _max96714_delay_ }, \
    { 0x0333, 0xE4, _max96714_delay_ }, \
    { 0x0335, 0x00, _max96714_delay_ }, \
    /*MIPI D-PHY configuration*/ \
    { 0x1D00, 0xF4, _max96714_delay_ }, \
    { 0x0320, 0x27, _max96714_delay_ }, \
    { 0x1D00, 0xF5, _max96714_delay_ }, \
    { 0x0313, 0x00, _max96714_delay_ }, \
}
#if 0
#define MAX96714_MAX96701_SER_INIT3 \
{ \
     /*Slave address of serializer - 0x80*/ \
    /*Camera config*/ \
    { 0x04, 0x47, _max96714_delay_ }, \
    { 0x04, 0x87, _max96714_delay_ }, \
    { 0x07, 0x84, _max96714_delay_ }, \
    { 0x0F, 0x81, _max96714_delay_ }, \
    { 0x0f, 0xbe, _max96714_delay_new }, \
    /*delay should be added*/ \
    { 0x0F, 0xBF, _max96714_delay_ }, \
    { 0x40, 0x2F, _max96714_delay_ }, \
}
#endif

#define MAX96714_START \
{ \
    { 0x0313, 0x02, _max96714_delay_ }, \
}
#define MAX96714_STOP \
{ \
    { 0x0313, 0x00, _max96714_delay_ }, \
}


#endif /* __MAX96714_LIB_H__ */
