/**
 * @file max96714_lib.c
 * Copyright (c) 2017-2021 Qualcomm Technologies, Inc.
 * All Rights Reserved.
 * Confidential and Proprietary - Qualcomm Technologies, Inc.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <time.h>

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <time.h>
#include <errno.h>
#include <pthread.h>

#include "CameraSensorDeviceInterface.h"
#include "CameraEventLog.h"
#include "max96714_lib.h"
#include "max96701.h"

#ifdef MAX96714_ENABLE_INTR_HANDLER
    #define MAX96714_INTR_SETTLE_SLEEP 100 //100ms for now
    #define MAX96714_MAX_ERROR_CHECK_CNT 10
#endif


/*
 * INTERNAL
 */
static int max96714_sensor_close_lib(void* ctxt);
static int max96714_sensor_power_suspend(void* ctxt, CameraPowerEventType powerEventId);
static int max96714_sensor_power_resume(void* ctxt, CameraPowerEventType powerEventId);
static int max96714_sensor_detect_device(void* ctxt);
static int max96714_sensor_detect_device_channels(void* ctxt);
static int max96714_sensor_init_setting(void* ctxt);
static int max96714_sensor_set_channel_mode(void* ctxt, unsigned int src_id_mask, unsigned int mode);
static int max96714_sensor_start_stream(void* ctxt, unsigned int src_id_mask);
static int max96714_sensor_stop_stream(void* ctxt, unsigned int src_id_mask);
static int max96714_sensor_set_platform_func_table(void* ctxt, sensor_platform_func_table_t* table);

static int max96714_gmsl_link_lock_state(max96714_context_t* pCtxt, uint32 link, uint32* gmsl_link_status);

// static int max96714_calculate_exposure(void* ctxt, unsigned int src_id, sensor_exposure_info_t* exposure_info);
// static int max96714_sensor_exposure_config(void* ctxt, unsigned int src_id, sensor_exposure_info_t* exposure_info);
// static int max96714_sensor_hdr_exposure_config(void* ctxt, unsigned int src_id, qcarcam_hdr_exposure_config_t* hdr_exposure);
// static int max96714_sensor_gamma_config(void* ctxt, unsigned int src_id, qcarcam_gamma_config_t* gamma);
// static int max96714_sensor_s_param(void* ctxt, qcarcam_param_t id, unsigned int src_id, void* param);
// static int max96714_sensor_g_param(void* ctxt, qcarcam_param_t id, unsigned int src_id, void* param);
#ifdef MAX96714_ENABLE_INTR_HANDLER
static int max96714_intr_read_global_error(max96714_context_t* pCtxt, bool* err_flag);
static int max96714_intr_clear_cnt(max96714_context_t* pCtxt);
static int max96714_intr_read_status(max96714_context_t* pCtxt, unsigned short* intr_link_src);
static void max96714_intr_handler(void* data);
#endif

/*
 * Describes the Sensor Library
 */
static sensor_lib_t sensor_lib_ptr =
{
  .sensor_slave_info =
  {
      .sensor_name = SENSOR_MODEL,
      .slave_addr = MSM_DES_0_SLAVEADDR,
      .i2c_freq_mode = SENSOR_I2C_MODE_CUSTOM,
      .addr_type = CAMERA_I2C_WORD_ADDR,
      .data_type = CAMERA_I2C_BYTE_DATA,
      .sensor_id_info =
      {
        .sensor_id_reg_addr = 0x00,     //if the custom detect function is not defined, then this sendo_id_info is used to detect the sensor
        .sensor_id = MSM_DES_0_SLAVEADDR,
        .sensor_id_mask = 0xff00,
      },
      .power_setting_array =
      {
        .power_up_setting_a =
        {
          {
            .seq_type = CAMERA_POW_SEQ_GPIO,
            .seq_val = CAMERA_GPIO_VAF_PWDM,
            .config_val = GPIO_OUT_LOW,
            .delay = 10,
          },
          {
            .seq_type = CAMERA_POW_SEQ_GPIO,
            .seq_val = CAMERA_GPIO_VAF_PWDM,
            .config_val = GPIO_OUT_HIGH,
            .delay = 10,
          },
        },
        .size_up = 2,
        .power_down_setting_a =
        {
          {
            .seq_type = CAMERA_POW_SEQ_VREG,
            .seq_val = CAMERA_GPIO_VAF_PWDM,
            .config_val = GPIO_OUT_LOW,
            .delay = 10,
          },
        },
        .size_down = 1,
      },
      .is_init_params_valid = 1,
    },
    .csi_params =
    {
      {
        .lane_cnt = 4, /*4 lane mode is selected */
        .settle_cnt = 0x16,
        .lane_mask = 0x1F,
        .combo_mode = 0,
        .is_csi_3phase = 0,
        .mipi_rate = 0,
      }
    },
    .sensor_close_lib = max96714_sensor_close_lib,
    /*custom functions that were defined in the driver */
    .sensor_custom_func =
    {
      .sensor_set_platform_func_table = &max96714_sensor_set_platform_func_table,
      .sensor_power_suspend = &max96714_sensor_power_suspend,
      .sensor_power_resume = &max96714_sensor_power_resume,
      .sensor_detect_device = &max96714_sensor_detect_device,
      .sensor_detect_device_channels = &max96714_sensor_detect_device_channels,
      .sensor_init_setting = &max96714_sensor_init_setting,
      .sensor_set_channel_mode = &max96714_sensor_set_channel_mode,
      .sensor_start_stream = &max96714_sensor_start_stream,
      .sensor_stop_stream = &max96714_sensor_stop_stream,
    //   .sensor_s_param = &max96714_sensor_s_param,
    //   .sensor_g_param = &max96714_sensor_g_param,
    },
    .use_sensor_custom_func = TRUE,
    .exposure_func_table =
    {
        // .sensor_calculate_exposure = &max96714_calculate_exposure,
        // .sensor_exposure_config = &max96714_sensor_exposure_config,
        // .sensor_hdr_exposure_config = &max96714_sensor_hdr_exposure_config,
    },
    .sensor_capability = (1 << SENSOR_CAPABILITY_EXPOSURE_CONFIG | 1 << SENSOR_CAPABILITY_GAMMA_CONFIG |
                          1 << SENSOR_CAPABILITY_VENDOR_PARAM),
};
/*
 * Describes the sensor Id for each Deserializer
 */
static max96714_topology_config_t default_config =
{
    .opMode = MAXIM_OP_MODE_DEFAULT,
    .num_of_cameras = 1,
    .sensors = {
        { .id = MAXIM_SENSOR_ID_MAX96701_SER, .mode = 0 }
        // { .id = MAXIM_SENSOR_ID_AR0820_EXT_ISP_GW5300, .mode = 0 },
        // { .id = MAXIM_SENSOR_ID_AR0820_EXT_ISP_GW5300, .mode = 0 },
        // { .id = MAXIM_SENSOR_ID_AR0820_EXT_ISP_GW5300, .mode = 0 }
    },
};

/*
 * Describes sensor-specific information for each connected sensor to De-serilizer
 */
static max96714_sensor_info_t max96714_sensors_init_table[] =
{
    {
      .state = SENSOR_STATE_INVALID,
      .serializer_addr = MSM_SER_0_SLAVEADDR,
      .sensor_addr = MSM_SENSOR_0_SLAVEADDR,
    //   .serializer_alias = MSM_DES_0_ALIAS_ADDR_CAM_SER_0,
    //   .sensor_alias = MSM_DES_0_ALIAS_ADDR_CAM_SNSR_0,
    },
//     {
//       .state = SENSOR_STATE_INVALID,
//       .serializer_alias = MSM_DES_0_ALIAS_ADDR_CAM_SER_1,
//       .sensor_alias = MSM_DES_0_ALIAS_ADDR_CAM_SNSR_1,
//     },
//     {
//       .state = SENSOR_STATE_INVALID,
//       .serializer_alias = MSM_DES_0_ALIAS_ADDR_CAM_SER_2,
//       .sensor_alias = MSM_DES_0_ALIAS_ADDR_CAM_SNSR_2,
//     },
//     {
//       .state = SENSOR_STATE_INVALID,
//       .serializer_alias = MSM_DES_0_ALIAS_ADDR_CAM_SER_3,
//       .sensor_alias = MSM_DES_0_ALIAS_ADDR_CAM_SNSR_3,
//   },
};
/*
 * Describes the register configuration macros for Deserializer.
 */
//static struct camera_i2c_reg_array max96714_errata_init_reg_array[] = MAX96714_ERRATA_DESER_INIT2;
static struct camera_i2c_reg_array max96714_init_reg_array[] = MAX96714_DESER_INIT2;
static struct camera_i2c_reg_array max96714_stop_reg_array[] = MAX96714_STOP;
static struct camera_i2c_reg_array max96714_start_reg_array[] = MAX96714_START;
//static struct camera_i2c_reg_array max96714_serializer_init_reg_array[] = MAX96714_MAX96701_SER_INIT3;

#ifdef MAX96714_ENABLE_INTR_HANDLER
static struct camera_i2c_reg_array max96714_intr_enable_array[] = CAM_DES_INTR_INIT;
static struct camera_i2c_reg_array max96714_intr_read_clear_array[] = CAM_DES_INTR_READ_CLEAR;
#endif

static struct camera_i2c_reg_setting cam_ser_reg_setting =
{
    .reg_array = NULL,
    .size = 0,
    .addr_type = CAMERA_I2C_BYTE_ADDR,
    .data_type = CAMERA_I2C_BYTE_DATA,
};

int max96714_serializer_reg_write(void* ctxt, unsigned int slave_addr, unsigned int reg_addr, unsigned int reg_data)
{
	int rc = 0;
	struct camera_i2c_reg_array wr_reg[] = {{0, 0, 0}};
	max96714_context_t* pCtxt = (max96714_context_t*)ctxt;
	CameraLockMutex(pCtxt->mutex);

    SHIGH("entered max96714_serializer_reg_write");

    cam_ser_reg_setting.addr_type = CAMERA_I2C_BYTE_ADDR;
	cam_ser_reg_setting.reg_array = wr_reg;
    cam_ser_reg_setting.size = STD_ARRAY_SIZE(wr_reg);
    cam_ser_reg_setting.reg_array[0].reg_addr = reg_addr;
	cam_ser_reg_setting.reg_array[0].reg_data = reg_data;

    rc = pCtxt->platform_fcn_tbl.i2c_slave_write_array(pCtxt->ctrl, slave_addr, &cam_ser_reg_setting);
	if(rc != 0)
	{
		SERR("Failed to write max96701 serializer (slave_addr-0x%x) reg[0x%x] with data[0x%x], rc=%d!", slave_addr, reg_addr, reg_data, rc);
	}else{
        SHIGH("Serializer register write is succesfull");
    }
	CameraUnlockMutex(pCtxt->mutex);
	
	return rc;	
}
/*
int isp_sensor_reg_read(void* ctxt, unsigned int slave_addr, unsigned int reg_addr, unsigned int* reg_data)
{
	int rc = 0;
	struct camera_i2c_reg_array rd_reg[] = {{0, 0, 0}};
	max96714_context_t* pCtxt = (max96714_context_t*)ctxt;
	CameraLockMutex(pCtxt->mutex);
    
    cam_ser_reg_setting.addr_type = CAMERA_I2C_WORD_ADDR;
	cam_ser_reg_setting.reg_array = rd_reg;
    cam_ser_reg_setting.size = STD_ARRAY_SIZE(rd_reg);
    cam_ser_reg_setting.reg_array[0].reg_addr = reg_addr;

    rc = pCtxt->platform_fcn_tbl.i2c_slave_read(pCtxt->ctrl, slave_addr, &cam_ser_reg_setting);
	if(rc == 0)
	{
		*reg_data = cam_ser_reg_setting.reg_array[0].reg_data;
	}
	else
	{
		*reg_data = 0xff;//set 0xff as invaid value
		SERR("Failed to read sensor(slave_addr=0x%x) reg[0x%x], rc=%d!", slave_addr, reg_addr, rc);
	}
	CameraUnlockMutex(pCtxt->mutex);
	
	return rc;
}
*/
static int max96714_reg_read(void* ctxt, unsigned int reg_addr, unsigned int* reg_data)
{
    int rc = 0;
    struct camera_i2c_reg_array rd_reg[] = {{0, 0, 0}};//{reg_addr, reg_data, delay}
    max96714_context_t* pCtxt = (max96714_context_t*)ctxt;   
    CameraLockMutex(pCtxt->mutex);

    pCtxt->max96714_reg_setting.reg_array = rd_reg;
    pCtxt->max96714_reg_setting.size = STD_ARRAY_SIZE(rd_reg);
    pCtxt->max96714_reg_setting.reg_array[0].reg_addr = reg_addr;   
    rc = pCtxt->platform_fcn_tbl.i2c_slave_read(pCtxt->ctrl, pCtxt->slave_addr, &pCtxt->max96714_reg_setting);  
    if(rc == 0)
    {
        *reg_data = pCtxt->max96714_reg_setting.reg_array[0].reg_data;
    }
    else
    {
        *reg_data = 0xff;//set 0xff as invaid value
        SERR("Failed to read max96714(%x) reg[0x%x], rc=%d!", pCtxt->slave_addr, reg_addr, rc);
    }
    CameraUnlockMutex(pCtxt->mutex);
    
    return rc;
}

static int max96714_reg_write(void* ctxt, unsigned int reg_addr, unsigned int reg_data)
{
    int rc = 0;
    struct camera_i2c_reg_array wr_reg[] = {{0, 0, 0}};
    max96714_context_t* pCtxt = (max96714_context_t*)ctxt;
    CameraLockMutex(pCtxt->mutex);

    pCtxt->max96714_reg_setting.reg_array = wr_reg;
    pCtxt->max96714_reg_setting.size = STD_ARRAY_SIZE(wr_reg);
    pCtxt->max96714_reg_setting.reg_array[0].reg_addr = reg_addr;
    pCtxt->max96714_reg_setting.reg_array[0].reg_data = reg_data;
    rc = pCtxt->platform_fcn_tbl.i2c_slave_write_array(pCtxt->ctrl, pCtxt->slave_addr, &pCtxt->max96714_reg_setting);
    if(rc != 0)
    {
        SERR("Failed to write max96714(%x) reg[0x%x] with data[0x%x], rc=%d!", pCtxt->slave_addr, reg_addr, reg_data, rc);
    }
    CameraUnlockMutex(pCtxt->mutex);
    
    return rc;  
}

/**
 * UTILITY MACROS
 */

/*Adds I2C command to i2c reg array*/
#define ADD_I2C_REG_ARRAY(_a_, _size_, _addr_, _val_, _delay_) \
do { \
    _a_[_size_].reg_addr = _addr_; \
    _a_[_size_].reg_data = _val_; \
    _a_[_size_].delay = _delay_; \
    _size_++; \
} while(0)

static int max96714_set_default(max96714_context_t * pCtxt, const sensor_open_lib_t* device_info)
{
    pCtxt->max96714_config = default_config;
    if (MAXIM_DESER_ID_DEFAULT != device_info->config->type)
    {
        unsigned int i = 0;

        pCtxt->max96714_config.boardType = device_info->boardType;
        pCtxt->max96714_config.opMode = device_info->config->opMode;
        pCtxt->max96714_config.powersave_mode = device_info->config->powerSaveMode;
        pCtxt->max96714_config.num_of_cameras = STD_MIN(device_info->config->numSensors, MAXIM_LINK_MAX);
        for(i = 0; i < pCtxt->max96714_config.num_of_cameras; i++)
        {
            pCtxt->max96714_config.sensors[i].id = device_info->config->sensors[i].type;
            pCtxt->max96714_config.sensors[i].mode = device_info->config->sensors[i].snsrModeId;
        }
    }

    memcpy(&pCtxt->max96714_sensors, max96714_sensors_init_table, sizeof(pCtxt->max96714_sensors));

    /*default to dev id 0*/
    switch (pCtxt->subdev_id)
    {
    case 1:
        pCtxt->slave_addr = MSM_DES_0_SLAVEADDR;
        pCtxt->max96714_sensors[0].serializer_addr = MSM_SER_0_SLAVEADDR;
        // pCtxt->max96714_sensors[1].serializer_alias = MSM_DES_1_ALIAS_ADDR_CAM_SER_1;
        // pCtxt->max96714_sensors[2].serializer_alias = MSM_DES_1_ALIAS_ADDR_CAM_SER_2;
        // pCtxt->max96714_sensors[3].serializer_alias = MSM_DES_1_ALIAS_ADDR_CAM_SER_3;
        pCtxt->max96714_sensors[0].sensor_addr = MSM_SENSOR_0_SLAVEADDR;
        // pCtxt->max96714_sensors[1].sensor_alias = MSM_DES_1_ALIAS_ADDR_CAM_SNSR_1;
        // pCtxt->max96714_sensors[2].sensor_alias = MSM_DES_1_ALIAS_ADDR_CAM_SNSR_2;
        // pCtxt->max96714_sensors[3].sensor_alias = MSM_DES_1_ALIAS_ADDR_CAM_SNSR_3;
        break;
    default:
        pCtxt->slave_addr = MSM_DES_0_SLAVEADDR;
        break;
    }


    // if (pCtxt->max96714_config.opMode == MAXIM_OP_MODE_2_LANES)
    // {
    //     pCtxt->sensor_lib.csi_params[0].lane_cnt = 2;
    //     pCtxt->sensor_lib.csi_params[0].settle_cnt = 0xE;
    //     pCtxt->sensor_lib.csi_params[0].lane_mask = 0x13;
    // }

    return 0;
}

/**
*******************************************************************************
 * FUNCTION:  max96714_sensor_open_lib
 *
 * DESCRIPTION:  Open sensor library (libais_max96714.so),
 *               an instance of structure max96714_context_t is created for
 *               each De-serilizer,
 *               updating Sensor init table of each De-serilizer accordingly
*******************************************************************************
 **/
static void* max96714_sensor_open_lib(void* ctrl, void* arg)
{
    max96714_context_t* pCtxt = CameraAllocate(CAMERA_ALLOCATE_ID_SENSOR_DRIVER_CTXT, sizeof(max96714_context_t));

    SHIGH("max96714_sensor_open_lib()");

    if (pCtxt)
    {
        CameraResult rc;
        unsigned int i = 0;
        sensor_open_lib_t* device_info = (sensor_open_lib_t*)arg;

        memset(pCtxt, 0x0, sizeof(*pCtxt));

        pCtxt->subdev_id = device_info->config->subdevId;

        rc = CameraCreateMutex(&pCtxt->mutex);
        if (rc)
        {
            CameraFree(CAMERA_ALLOCATE_ID_SENSOR_DRIVER_CTXT, pCtxt);
            return NULL;
        }

        memcpy(&pCtxt->sensor_lib, &sensor_lib_ptr, sizeof(pCtxt->sensor_lib));

        pCtxt->ctrl = ctrl;
        pCtxt->sensor_lib.sensor_slave_info.camera_id = device_info->cameraId;
        pCtxt->state = MAX96714_STATE_INVALID;
        pCtxt->max96714_reg_setting.addr_type = CAMERA_I2C_WORD_ADDR;
        pCtxt->max96714_reg_setting.data_type = CAMERA_I2C_BYTE_DATA;

        max96714_set_default(pCtxt, device_info);

        pCtxt->num_supported_sensors = STD_MIN(pCtxt->max96714_config.num_of_cameras, MAXIM_LINK_MAX);
        for (i = 0; i < pCtxt->num_supported_sensors; i++)
        {
            pCtxt->max96714_sensors[i].state = SENSOR_STATE_INVALID;
        }

        pCtxt->sensor_lib.sensor_slave_info.sensor_id_info.sensor_id = pCtxt->slave_addr;
    }

    return pCtxt;
}

/**
*******************************************************************************
 * FUNCTION: max96714_sensor_close_lib
 *
 * DESCRIPTION: Closes the instance sensor library (libais_max96714.so).
 *              Free the all allocated memory.
*******************************************************************************
 **/
static int max96714_sensor_close_lib(void* ctxt)
{
    max96714_context_t* pCtxt = (max96714_context_t*)ctxt;
    int i;

    for (i = 0; i < MAXIM_LINK_MAX; i++)
    {
        if (pCtxt->max96714_sensors[i].pPrivCtxt)
            CameraFree(CAMERA_ALLOCATE_ID_SENSOR_DRIVER_CTXT, pCtxt->max96714_sensors[i].pPrivCtxt);
    }

    CameraDestroyMutex(pCtxt->mutex);
    CameraFree(CAMERA_ALLOCATE_ID_SENSOR_DRIVER_CTXT, pCtxt);

    return 0;
}

/**
*******************************************************************************
 * FUNCTION: max96714_set_init_sequence
 *
 * DESCRIPTION: Write the Register configuration for Deserializer according to
 * selected mode.
*******************************************************************************
 **/
static int max96714_set_init_sequence(max96714_context_t* pCtxt)
{
    int rc = 0;
    unsigned int ser_clink_reg = 0x04;
    uint32 linklock = 0, videolock = 0, mipi_pkt = 0;

    SHIGH("max96714_set_init_sequence()");

    if(pCtxt == NULL)
    {
        SERR("Invalid pCtxt pointer (0x%x)",pCtxt);
        return -1;
    }
    SHIGH("max96714_set_init_sequence() 1");
    SHIGH("opMOde is %d",pCtxt->max96714_config.opMode);
    // if (pCtxt->max96714_config.opMode != MAXIM_OP_MODE_RECEIVER)
    // {
        // uint32 i = 0;
        for (int i = 0; i < pCtxt->num_supported_sensors; i++)
        {
            max96714_sensor_info_t* pSensor = &pCtxt->max96714_sensors[i];
            // max96701_contxt_t* max96701_ctxt = pSensor->pPrivCtxt;
            SHIGH(" pSensor->state  %d",pSensor->state);
            SHIGH(" pCtxt->sensor_lib.src_id_enable_mask  %d",pCtxt->sensor_lib.src_id_enable_mask);
            if (pCtxt->sensor_lib.src_id_enable_mask & (1 << i) &&
                 pSensor->state == SENSOR_STATE_DETECTED )
            {
                   SHIGH("max96714_set_init_sequence() 6");
                    SHIGH("Start configuring the serializer and de-serialier");
                    /*Do deserializer errata configuration*/
                    #if 0
                    SHIGH("Initializing the de-ser ERRATA");
                    pCtxt->max96714_reg_setting.reg_array = max96714_errata_init_reg_array;
                    pCtxt->max96714_reg_setting.size = STD_ARRAY_SIZE(max96714_errata_init_reg_array);
                    if ((rc = pCtxt->platform_fcn_tbl.i2c_slave_write_array(pCtxt->ctrl, pCtxt->slave_addr, &pCtxt->max96714_reg_setting)))
                    {
                        SERR("Unable to init deserailzer ERRATA 0x%x", pCtxt->slave_addr);
                        return -1;
                    }else{
                        SHIGH("Deserailzer 0x%x initialized ERRATA successfully", pCtxt->slave_addr);
                    }
                    #endif

                    //init sequence should be added here
                    /*enable Clink in the serializer*/
                    rc = max96714_serializer_reg_write(pCtxt,pSensor->serializer_addr,ser_clink_reg,0x47);
                    if(rc!= 0)
                    {
                        SERR("Unable to init serialzier 0x%x", pSensor->serializer_addr);
                        return -1;
                    }else{
                        SHIGH(" Serializer 0x%x - CLINK enabled", pSensor->serializer_addr);
                    }

                    /*Do deserializer configuration*/
                    SHIGH("Initializing the de-ser");
                    pCtxt->max96714_reg_setting.reg_array = max96714_init_reg_array;
                    pCtxt->max96714_reg_setting.size = STD_ARRAY_SIZE(max96714_init_reg_array);
                    if ((rc = pCtxt->platform_fcn_tbl.i2c_slave_write_array(pCtxt->ctrl, pCtxt->slave_addr, &pCtxt->max96714_reg_setting)))
                    {
                        SERR("Unable to init deserailzer 0x%x", pCtxt->slave_addr);
                        return -1;
                    }else{
                        SHIGH("Deserailzer 0x%x initialized successfully", pCtxt->slave_addr);
                    }

                    /*Do serializer configurations*/
/*                     pCtxt->max96714_reg_setting.reg_array = max96714_serializer_init_reg_array;
                    pCtxt->max96714_reg_setting.size = STD_ARRAY_SIZE(max96714_serializer_init_reg_array);
                    if ((rc = pCtxt->platform_fcn_tbl.i2c_slave_write_array(pCtxt->ctrl, pSensor->serializer_addr, &pCtxt->max96714_reg_setting)))
                    {
                        SERR("Unable to configure serailzer 0x%x", pSensor->serializer_addr);
                        return -1;
                    }
*/
                    SHIGH("Initializing the serializer");
                    rc = pSensor->sensor->init_link(pCtxt,i);
                    if(rc!=0)
                    {
                        SERR("Unable to configure the serialzier 0x%x", pSensor->serializer_addr);
                        return -1;
                    }
                    //rc = 0;
                    pSensor->state = SENSOR_STATE_INITIALIZED;
                    pCtxt->state = MAX96714_STATE_INITIALIZED;
            }
            SHIGH("max96714_set_init_sequence() 6");
        }
    // }
    // ToDo - Below code just to confirm initialization success
    rc = max96714_reg_read(pCtxt, 0x0BCB, &linklock);
    if (rc!=0)
    {
        SERR("***** FAILED to read linklock - 0x%x\n", linklock);
    }
    rc = max96714_reg_read(pCtxt, 0x01FC, &videolock);
    if (rc!=0)
    {
        SERR("***** FAILED to read videolock - 0x%x\n", videolock);
    }
    rc = max96714_reg_read(pCtxt, 0x0342, &mipi_pkt);
    if (rc!=0)
    {
        SERR("***** FAILED to read mipi_pkt 1 - 0x%x\n", mipi_pkt);
    } else {
        SERR("MIPI pkt - %d\n", mipi_pkt);
    }

    rc = max96714_reg_read(pCtxt, 0x0342, &mipi_pkt);
    if (rc!=0)
    {
        SERR("***** FAILED to read mipi_pkt 2 - 0x%x\n", mipi_pkt);
    } else {
        SERR("MIPI pkt - %d\n", mipi_pkt);
    }

    rc = max96714_reg_read(pCtxt, 0x0342, &mipi_pkt);
    if (rc!=0)
    {
        SERR("***** FAILED to read mipi_pkt 3 - 0x%x\n", mipi_pkt);
    } else {
        SERR("MIPI pkt - %d\n", mipi_pkt);
    }
    rc = max96714_reg_read(pCtxt, 0x0342, &mipi_pkt);
    if (rc!=0)
    {
        SERR("***** FAILED to read mipi_pkt 4 - 0x%x\n", mipi_pkt);
    } else {
        SERR("MIPI pkt - %d\n", mipi_pkt);
    }
    SERR("***** SUCCESS linklock - 0x%x, videolock - 0x%x, mipi_pkt - 0x%x\n", linklock, videolock, mipi_pkt);
    return rc;
}

/**
*******************************************************************************
 * FUNCTION:    max96714_sensor_power_suspend
 *
 * DESCRIPTION: Change the state for MAX96714 as suspend
*******************************************************************************
**/
static int max96714_sensor_power_suspend(void* ctxt, CameraPowerEventType powerEventId)
{
    int rc = 0;
    (void)powerEventId;

    if(ctxt == NULL)
    {
        SERR("Invalid Ctxt pointer (0x%x)", ctxt);
        return -1;
    }

    max96714_context_t* pCtxt = (max96714_context_t*)ctxt;
    pCtxt->state = MAX96714_STATE_SUSPEND;

    return rc;
}

/**
*******************************************************************************
 * FUNCTION:    max96714_sensor_power_resume
 *
 * DESCRIPTION: Change the state for MAX96714 as resume after it suspended.
*******************************************************************************
**/
static int max96714_sensor_power_resume(void* ctxt, CameraPowerEventType powerEventId)
{
    int rc = 0;
    (void)powerEventId;

    if(ctxt == NULL)
    {
        SERR("Invalid ctxt pointer (0x%x)", ctxt);
        return -1;
    }

    max96714_context_t* pCtxt = (max96714_context_t*)ctxt;
    pCtxt->state = MAX96714_STATE_INITIALIZED;

    return rc;
}

static int max96714_gmsl_link_lock_state(max96714_context_t* pCtxt, uint32 link, uint32* gmsl_link_status)
{
    int rc = 0;
    uint32 reg_addr = 0;
    uint32 reg_val = 0;

    struct camera_i2c_reg_array dummy_reg[] = {{0, 0, 0}};

    switch(link)
    {
        case 0:
            reg_addr = MSM_DES_CTRL3_REG_ADDR;
            break;
        // case 1:
        //     reg_addr = MSM_DES_CTRL12_REG_ADDR;
        //     break;
        // case 2:
        //     reg_addr = MSM_DES_CTRL13_REG_ADDR;
        //     break;
        // case 3:
        //     reg_addr = MSM_DES_CTRL14_REG_ADDR;
        //     break;
        default:
            SERR("ERROR link %d", link);
            reg_addr = MSM_DES_CTRL3_REG_ADDR;
            break;
    }
    rc = max96714_reg_read(pCtxt, reg_addr, &reg_val);
    if (rc!=0)
    {
        SERR("Unable to read GMSL Link status from the max96714 De-serialzer 0x%x reg[0x%x](rc=%d) \n",
            pCtxt->slave_addr, reg_addr, rc);
        return rc;
    }

    SERR("Link lock register 0xBCB value --> 0x%x\n", reg_val);
    if(reg_val & GMLS2_LINK_LOCK_MASK)
    {
        *gmsl_link_status = CAMERA_LINK_LOCKED;
        SHIGH("GMSL link locked for link %d",link);
    }else{
        *gmsl_link_status = CAMERA_NO_LINK_LOCK;
        SERR("Failed to get GMSL lock for link %d",link);
    }

    return rc;
}

/**
*******************************************************************************
 * FUNCTION:    max96714_sensor_remap_channels
 *
 * DESCRIPTION:  Decides the Connected Sensor ID.
 *               Enables link one by one and check for camera detection.
 *               Re-enables all De-serilizer links.
*******************************************************************************
**/

static int max96714_sensor_remap_channels(max96714_context_t* pCtxt)    //has to be overwritten
{
    int rc = 0;
    int link = 0;
    unsigned int gmsl_link_status = CAMERA_NO_LINK_LOCK;

    if(pCtxt == NULL)
    {
        SERR("Invalid pCtxt pointer (0x%x)",pCtxt);
        return -1;
    }

    if (pCtxt->state != MAX96714_STATE_DETECTED)
    {
        SHIGH("max96714 0x%x not be detected - wrong state", pCtxt->slave_addr);
        return -1;
    }

    for (link = 0; link < pCtxt->num_supported_sensors; link++)
    {
        max96714_sensor_info_t* pSensor = &pCtxt->max96714_sensors[link];

        pSensor->mode = pCtxt->max96714_config.sensors[link].mode;
        switch (pCtxt->max96714_config.sensors[link].id)
        {
        case MAXIM_SENSOR_ID_MAX96701_SER:
            SHIGH("MAXIM_SENSOR_ID_MAX96701_SER slave id %d", pCtxt->max96714_config.sensors[link].id);
            pSensor->sensor = &max96701_info;
            break;
        default:
            SERR("Slave ID %d NOT SUPPORTED", pCtxt->max96714_config.sensors[link].id);
            pSensor->state = SENSOR_STATE_UNSUPPORTED;
            break;
        }

        if (!pSensor->sensor)
        {
            continue;
        }

        // if (pCtxt->num_supported_sensors > 1)
        // {
        //     //disable back channel instead of disabling links so we do not require wait for re-lock
        //     // only enable back channel of selected link
        //     struct camera_i2c_reg_array write_regs[] = {
        //         {0x0003, 0xFF ^ (1 << (link*2)), _max96714_delay_}
        //     };
        //     pCtxt->max96714_reg_setting.reg_array = write_regs;
        //     pCtxt->max96714_reg_setting.size = STD_ARRAY_SIZE(write_regs);
        //     if ((rc = pCtxt->platform_fcn_tbl.i2c_slave_write_array(pCtxt->ctrl, pCtxt->slave_addr, &pCtxt->max96714_reg_setting)))
        //     {
        //         SERR("Unable to set deserailzer 0x%x I2C Mode Link %d. Fatal error!", pCtxt->slave_addr, link);
        //         return rc;
        //     }
        // }

        // max96714_gmsl_link_lock_state(pCtxt, link, 100);
        rc = max96714_gmsl_link_lock_state(pCtxt, link, &gmsl_link_status);
        if(gmsl_link_status == CAMERA_LINK_LOCKED)
        {
            rc = pSensor->sensor->detect(pCtxt, link);
            if (!rc)
            {
                pSensor->state = SENSOR_STATE_DETECTED;
                pCtxt->num_connected_sensors++;
                pCtxt->connected_sensors |= (1 << link);
                pCtxt->sensor_lib.src_id_enable_mask = 1;
            }
            else
            {
                SERR("Unable to detect serailzer on 0x%x Link %d.",  pCtxt->max96714_sensors[link].serializer_addr, link);
            }
        }
    }

    return 0;
}


/**
*******************************************************************************
 * FUNCTION:    max96714_sensor_detect_device
 *
 * DESCRIPTION: Detection of De-serilizer is done here,
                Reading chip id from MAX96714 register to decide chip revision.
*******************************************************************************
**/
static int max96714_sensor_detect_device(void* ctxt)
{
    int rc = 0;
    SHIGH("max96714_sensor_detect_device()");

    if(ctxt == NULL)
    {
        SERR("Invalid ctxt pointer (0x%x)",ctxt);
        return -1;
    }
    struct camera_i2c_reg_array dummy_reg[] = {{0, 0, 0}};
    max96714_context_t* pCtxt = (max96714_context_t*)ctxt;

    if (pCtxt->state >= MAX96714_STATE_DETECTED)
    {
        SHIGH("already detected");
        return 0;
    }

    if (!pCtxt->platform_fcn_tbl_initialized)
    {
        SERR("I2C function table not initialized");
        return -1;
    }

    //Detect MAX96714
    pCtxt->max96714_reg_setting.reg_array = dummy_reg;
    pCtxt->max96714_reg_setting.size = STD_ARRAY_SIZE(dummy_reg);
    pCtxt->max96714_reg_setting.reg_array[0].reg_addr = MSM_DES_CHIP_ID_REG_ADDR;
    if ((rc = pCtxt->platform_fcn_tbl.i2c_slave_read(pCtxt->ctrl, pCtxt->slave_addr,
              &pCtxt->max96714_reg_setting)))
    {
        SERR("Unable to read from the MAX96714 De-serialzer 0x%x (0x%08x)",
            pCtxt->slave_addr, pCtxt->sensor_lib.sensor_slave_info.camera_id);
        return rc;
    }else{
        SHIGH("CHIP ID: 0x%x detected",pCtxt->max96714_reg_setting.reg_array[0].reg_data);
    }

    pCtxt->max96714_reg_setting.reg_array = dummy_reg;
    pCtxt->max96714_reg_setting.size = STD_ARRAY_SIZE(dummy_reg);
    pCtxt->max96714_reg_setting.reg_array[0].reg_addr = MSM_DES_REVISION_REG_ADDR;
    if ((rc = pCtxt->platform_fcn_tbl.i2c_slave_read( pCtxt->ctrl, pCtxt->slave_addr,
              &pCtxt->max96714_reg_setting)))
    {
        SERR("Failed to read de-serializer(0x%x) revision", pCtxt->slave_addr);
    }
    else
    {
        pCtxt->revision = pCtxt->max96714_reg_setting.reg_array[0].reg_data;
        SHIGH("MAX96714 with revision %x detected!", pCtxt->revision);
        pCtxt->state = MAX96714_STATE_DETECTED;
    }

    return rc;
}

#ifdef MAX96714_ENABLE_INTR_HANDLER
/**
*******************************************************************************
* FUNCTION:    max96714_intr_read_global_error
*
* DESCRIPTION:  Read the state of MSM_DES_CTRL3_REG_ADDR,
*               Which indicates if bridge error happens.
*******************************************************************************
**/
static int max96714_intr_read_global_error(max96714_context_t* pCtxt, bool* err_flag)
{
    struct camera_i2c_reg_array dummy_reg[] = {{0, 0, 0}};
    int rc = 0;

    *err_flag = 0;

    CameraLockMutex(pCtxt->mutex);
    pCtxt->max96714_reg_setting.reg_array = dummy_reg;
    pCtxt->max96714_reg_setting.size = STD_ARRAY_SIZE(dummy_reg);
    pCtxt->max96714_reg_setting.reg_array[0].reg_addr = MSM_DES_CTRL3_REG_ADDR;

    if ((rc = pCtxt->platform_fcn_tbl.i2c_slave_read(pCtxt->ctrl, pCtxt->slave_addr,
                    &pCtxt->max96714_reg_setting)))
    {
        SERR("Unable to read from the MAX96714 slave 0x%x reg 0x%x",
             pCtxt->slave_addr, pCtxt->max96714_reg_setting.reg_array[0].reg_addr);
        goto EXIT;
    }

    *err_flag = (pCtxt->max96714_reg_setting.reg_array[0].reg_data & 0x04) == 0 ? false : true;

EXIT:
    CameraUnlockMutex(pCtxt->mutex);

    return rc;
}

/**
*******************************************************************************
* FUNCTION:    max96714_intr_clear_cnt
*
* DESCRIPTION:  Read & clear CNT registers.
*******************************************************************************
**/
static int max96714_intr_clear_cnt(max96714_context_t* pCtxt)
{
    int array_size = STD_ARRAY_SIZE(max96714_intr_read_clear_array);
    int rc = 0;

    CameraLockMutex(pCtxt->mutex);

    /* Read one register at a time for now
     * @Todo: use a burst read API to read all at once.
     */
    for (int i = 0; i < array_size; i++)
    {
        pCtxt->max96714_reg_setting.reg_array = &max96714_intr_read_clear_array[i];
        pCtxt->max96714_reg_setting.size = 1;
        if ((rc = pCtxt->platform_fcn_tbl.i2c_slave_read(pCtxt->ctrl, pCtxt->slave_addr,
                        &pCtxt->max96714_reg_setting)))
        {
            SERR("Unable to read from the MAX96714 slave 0x%x reg 0x%x",
                    pCtxt->slave_addr,pCtxt->max96714_reg_setting.reg_array[0].reg_addr);
            goto EXIT;
        }
    }

EXIT:
    CameraUnlockMutex(pCtxt->mutex);

    return rc;
}

/**
*******************************************************************************
* FUNCTION:    max96714_intr_read_status
*
* DESCRIPTION:  Read INTR registers.
*******************************************************************************
**/
static int max96714_intr_read_status(max96714_context_t* pCtxt, unsigned short* intr_link_src)
{
    struct camera_i2c_reg_array dummy_reg[] = {{0, 0, 0}};
    unsigned short intr3_val = 0, intr5_val = 0, intr7_val = 0, intr9_val = 0;
    int rc = 0;

    *intr_link_src = 0;

    CameraLockMutex(pCtxt->mutex);
    /* DEC_ERR */
    pCtxt->max96714_reg_setting.reg_array = dummy_reg;
    pCtxt->max96714_reg_setting.size = STD_ARRAY_SIZE(dummy_reg);
    pCtxt->max96714_reg_setting.reg_array[0].reg_addr = MSM_DES_INTR3_REG_ADDR;
    if ((rc = pCtxt->platform_fcn_tbl.i2c_slave_read(pCtxt->ctrl, pCtxt->slave_addr,
              &pCtxt->max96714_reg_setting)))
    {
        SERR("Unable to read from the MAX96714 slave 0x%x reg 0x%x",
            pCtxt->slave_addr, pCtxt->max96714_reg_setting.reg_array[0].reg_addr);
        goto EXIT;
    }
    intr3_val = pCtxt->max96714_reg_setting.reg_array[0].reg_data & MSM_DES_INTR_DEC_ERR_MASK;

    /* EOM_ERR */
    pCtxt->max96714_reg_setting.reg_array = dummy_reg;
    pCtxt->max96714_reg_setting.size = STD_ARRAY_SIZE(dummy_reg);
    pCtxt->max96714_reg_setting.reg_array[0].reg_addr = MSM_DES_INTR5_REG_ADDR;
    if ((rc = pCtxt->platform_fcn_tbl.i2c_slave_read(pCtxt->ctrl, pCtxt->slave_addr,
              &pCtxt->max96714_reg_setting)))
    {
        SERR("Unable to read from the MAX96714 slave 0x%x reg 0x%x",
            pCtxt->slave_addr,pCtxt->max96714_reg_setting.reg_array[0].reg_addr);
        goto EXIT;
    }
    intr5_val = pCtxt->max96714_reg_setting.reg_array[0].reg_data & MSM_DES_INTR_EOM_ERR_MASK;

    /* CRC_ERR */
    pCtxt->max96714_reg_setting.reg_array = dummy_reg;
    pCtxt->max96714_reg_setting.size = STD_ARRAY_SIZE(dummy_reg);
    pCtxt->max96714_reg_setting.reg_array[0].reg_addr = MSM_DES_INTR7_REG_ADDR;
    if ((rc = pCtxt->platform_fcn_tbl.i2c_slave_read(pCtxt->ctrl, pCtxt->slave_addr,
              &pCtxt->max96714_reg_setting)))
    {
        SERR("Unable to read from the MAX96714 slave 0x%x reg 0x%x",
            pCtxt->slave_addr,pCtxt->max96714_reg_setting.reg_array[0].reg_addr);
        goto EXIT;
    }
    intr7_val = pCtxt->max96714_reg_setting.reg_array[0].reg_data & MSM_DES_INTR_CRC_ERR_MASK;

    /* IDLE_ERR */
    pCtxt->max96714_reg_setting.reg_array = dummy_reg;
    pCtxt->max96714_reg_setting.size = STD_ARRAY_SIZE(dummy_reg);
    pCtxt->max96714_reg_setting.reg_array[0].reg_addr = MSM_DES_INTR9_REG_ADDR;
    if ((rc = pCtxt->platform_fcn_tbl.i2c_slave_read(pCtxt->ctrl, pCtxt->slave_addr,
              &pCtxt->max96714_reg_setting)))
    {
        SERR("Unable to read from the MAX96714 slave 0x%x reg 0x%x",
            pCtxt->slave_addr,pCtxt->max96714_reg_setting.reg_array[0].reg_addr);
        goto EXIT;
    }
    intr9_val = pCtxt->max96714_reg_setting.reg_array[0].reg_data & MSM_DES_INTR_IDLE_ERR_MASK;


EXIT:
    CameraUnlockMutex(pCtxt->mutex);

    SERR("intr3_val=0x%02x, intr5_val=0x%02x, intr7_val=0x%02x, intr9_val=0x%02x",
            intr3_val, intr5_val, intr7_val, intr9_val);

    if ((intr3_val & 0x01) || (intr5_val & (1 << 4)) || (intr9_val & 0x01)) {
        //notify Link A signal lost;
        *intr_link_src |= 1 << MAXIM_LINK_A;
    }
    if ((intr3_val & 0x02) || (intr5_val & (1 << 5)) || (intr9_val & 0x02)) {
        //notify Link B signal lost;
        *intr_link_src |= 1 << MAXIM_LINK_B;
    }
    if ((intr3_val & 0x04) || (intr5_val & (1 << 6)) || (intr9_val & 0x04)) {
        //notify Link C signal lost;
        *intr_link_src |= 1 << MAXIM_LINK_C;
    }
    if ((intr3_val & 0x08) || (intr5_val & (1 << 7)) || (intr9_val & 0x08)) {
        //notify Link D signal lost;
        *intr_link_src |= 1 << MAXIM_LINK_D;
    }

    return rc;

}

/**
*******************************************************************************
* FUNCTION:    max96714_intr_handler
*
* DESCRIPTION:  When chip recieves bridge error interrupt, call this function 
*               to handle it.
*******************************************************************************
**/
static void max96714_intr_handler(void* data)
{
    max96714_context_t* pCtxt = (max96714_context_t*)data;
    unsigned short link_src = 0;
    bool err_flag = false;
    CameraInputEventPayloadType payload = {};
    int rc = 0;

    if(pCtxt == NULL)
    {
        SERR("Invalid max96714 context");
        return;
    }

    /* read ctrl3 status, reflect reverse value of ERRB pin */
    rc = max96714_intr_read_global_error(pCtxt, &err_flag);

    /* get which camera got signal error */
    rc |= max96714_intr_read_status(pCtxt, &link_src);
    SHIGH("INTR enter 0x%x, err_flag 0x%x, link_src 0x%x",
            pCtxt->slave_addr, err_flag, link_src);

    if (pCtxt->state != MAX96714_STATE_STREAMING)
    {
        SHIGH("max96714 context state %d not in streaming", pCtxt->state);
        return;
    }

    if (rc)
    {
        SERR("read reverse_pin or intr_status error rc = %d", rc);
        return;
    }

    while(link_src || err_flag)
    {
        /* send signal lost event */
        for (uint32 i = MAXIM_LINK_A; i < pCtxt->num_supported_sensors; i++)
        {
            if ((link_src & (1 << i))
                    && ((pCtxt->max96714_sensors[i].signal_status == INTR_SIGNAL_STATUS_NONE)
                        || (pCtxt->max96714_sensors[i].signal_status == INTR_SIGNAL_STATUS_VALID)))
            {
                payload.src_id = i;
                payload.lock_status = QCARCAM_INPUT_SIGNAL_LOST;
                pCtxt->platform_fcn_tbl.event_cb(pCtxt->ctrl, INPUT_EVENT_LOCK_STATUS, &payload);

                pCtxt->max96714_sensors[i].signal_status = INTR_SIGNAL_STATUS_LOST;
                SHIGH("notify signal lost");
            }
        }
        CameraSleep(MAX96714_INTR_SETTLE_SLEEP);

        rc = max96714_intr_clear_cnt(pCtxt);
        rc |= max96714_intr_read_status(pCtxt, &link_src);
        rc |= max96714_intr_read_global_error(pCtxt, &err_flag);

        if (rc)
        {
            SERR("loop read register failed, rc = %d", rc);
            break;
        }
        SHIGH("err_flag 0x%x, link_src 0x%x", err_flag, link_src);

        if (!err_flag)
        {
            max96714_intr_read_status(pCtxt, &link_src);
            SHIGH("second read link_src 0x%x", link_src);
            for (uint32 i=MAXIM_LINK_A; i < pCtxt->num_supported_sensors; i++)
            {
                if (!(link_src & (1 << i)) && (pCtxt->max96714_sensors[i].signal_status == INTR_SIGNAL_STATUS_LOST))
                {
                    payload.src_id = i;
                    payload.lock_status = QCARCAM_INPUT_SIGNAL_VALID;
                    pCtxt->platform_fcn_tbl.event_cb(pCtxt->ctrl, INPUT_EVENT_LOCK_STATUS, &payload);

                    pCtxt->max96714_sensors[i].signal_status = INTR_SIGNAL_STATUS_VALID;
                    SHIGH("notify signal valid");
                }
            }
        }
    }

    return;
}
#endif /*MAX96714_ENABLE_INTR_HANDLER*/

/**                                                                                 \
*********************************************************************************** \
 * FUNCTION:    max96714_sensor_detect_device_channels                              \
 *                                                                                  \
 * DESCRIPTION: Fix the stream_id for each link and fills the channel information   \
 *              like format, resolution, virtual channel,fps.. etc for each channel \
*********************************************************************************** \
**/
static int max96714_sensor_detect_device_channels(void* ctxt)
{
    int rc = 0;
    int link = 0;
    int stream_id = 0;
    unsigned int* gml_link_status = NULL;

    if(ctxt == NULL)
    {
        SERR("Invalid ctxt pointer (0x%x)",ctxt);
        return -1;
    }

    max96714_context_t* pCtxt = (max96714_context_t*)ctxt;

    SHIGH("initialize max96714 0x%x with %d sensors", pCtxt->slave_addr, pCtxt->num_supported_sensors);
    if(pCtxt->subdev_id == 0)
    {
       ais_log_kpi(AIS_EVENT_KPI_DETECT_SENSORS_START);
    }

    if (pCtxt->state >= MAX96714_STATE_INITIALIZED)
    {
        SERR("already detected %d out of %d", pCtxt->num_connected_sensors, pCtxt->num_supported_sensors);
        return 0;
    }
    else if (pCtxt->state != MAX96714_STATE_DETECTED)
    {
        SERR("MAX96714 0x%x not detected - wrong state", pCtxt->slave_addr);
        return -1;
    }
    
    pCtxt->max96714_reg_setting.reg_array = max96714_init_reg_array;
    pCtxt->max96714_reg_setting.size = STD_ARRAY_SIZE(max96714_init_reg_array);
    if ((rc = pCtxt->platform_fcn_tbl.i2c_slave_write_array(pCtxt->ctrl, pCtxt->slave_addr, &pCtxt->max96714_reg_setting)))
    {
        SERR("Unable to init deserailzer 0x%x", pCtxt->slave_addr);
        return -1;
    }
    

    //@TODO: do not need sleep entire 100ms
    // can try only 50ms or poll LOCK bits for the links
    CameraMicroSleep(MAX96714_SELECT_LINK_DELAY);

/*     for(link = 0; link < pCtxt->num_supported_sensors; link++)
    {
         max96714_sensor_info_t* pSensor = &pCtxt->max96714_sensors[link];
         rc = max96714_gmsl_link_lock_state(pCtxt, link, &gml_link_status);
    }
 */
    if (0 != (rc =  max96714_sensor_remap_channels(pCtxt)))
    {
        SERR("Unable to remap deserailzer 0x%x", pCtxt->slave_addr);
        return -1;
    }
    
    for (link = 0; link < pCtxt->num_supported_sensors; link++)
    {
        max96714_sensor_info_t* pSensor = &pCtxt->max96714_sensors[link];

/*         if (pSensor->state != SENSOR_STATE_DETECTED)
        {
            continue;
        }
 */
        rc = pSensor->sensor->get_link_cfg(pCtxt, link, &pSensor->link_cfg);

        if (!rc)
        {
            int pipe = 0;

            if (pSensor->link_cfg.num_pipelines > MAX_LINK_PIPELINES)
            {
                SERR("Only support max of %d pipelines per link", MAX_LINK_PIPELINES);
                pSensor->link_cfg.num_pipelines = MAX_LINK_PIPELINES;
            }

            if (pSensor->state != SENSOR_STATE_DETECTED)
            {
                stream_id += pSensor->link_cfg.num_pipelines;
                continue;
            }

            for (pipe = 0; pipe < pSensor->link_cfg.num_pipelines; pipe++)
            {
                img_src_channel_t *pChannel = &pCtxt->sensor_lib.channels[pCtxt->sensor_lib.num_channels];
                img_src_subchannel_t *pSubChannel = &pCtxt->sensor_lib.subchannels[pCtxt->sensor_lib.num_subchannels];
                img_src_subchannel_layout_t layout = {
                    .src_id = stream_id,
                };
                max96714_pipe_config_t* p_pipe;

                if (stream_id >= MAX96714_PIPE_MAX)
                {
                    SERR("Too many pipes. Cannot add link %d pipe %d", link, pipe);
                    continue;
                }

                p_pipe = &pCtxt->pipelines[stream_id];
                p_pipe->link = link;
                p_pipe->input_id = pSensor->link_cfg.pipelines[pipe].id;
                p_pipe->link_type = pSensor->link_cfg.link_type;
                p_pipe->src = pSensor->link_cfg.pipelines[pipe].mode.channel_info;

                //Enable VCX and map each pipe to unique VC
                p_pipe->dst.vc = stream_id;
                p_pipe->dst.dt = p_pipe->src.dt;
                p_pipe->dst.cid = stream_id*4;

                if (p_pipe->link_type == MAXIM_LINK_TYPE_PARALLEL)
                {
                    //set pipe override for parallel inputs
                    p_pipe->pipe_override = 1;
                    pCtxt->pipe_override |= 1 << stream_id;
                }

                pChannel->num_subchannels = 1;
                pChannel->output_mode = pSensor->link_cfg.pipelines[pipe].mode;
                pChannel->output_mode.channel_info = p_pipe->dst;
                pChannel->subchan_layout[0] = layout;

                pSubChannel->src_id = stream_id;
                pSubChannel->modes[0] = pSensor->link_cfg.pipelines[pipe].mode;
                pSubChannel->modes[0].channel_info = p_pipe->dst;
                pSubChannel->num_modes = 1;

                pSensor->link_cfg.pipelines[pipe].stream_id = stream_id;

                pCtxt->sensor_lib.num_channels++;
                pCtxt->sensor_lib.num_subchannels++;

                //advertise stream as available
                pCtxt->sensor_lib.src_id_enable_mask |= (1 << stream_id);

                stream_id++;
            }
        }
    }



#ifdef MAX96714_ENABLE_INTR_HANDLER
    /* INTR init */
    if (pCtxt->sensor_lib.num_channels)
    {
        rc = pCtxt->platform_fcn_tbl.setup_gpio_interrupt(pCtxt->ctrl,
                CAMERA_GPIO_INTR, max96714_intr_handler, pCtxt);
        if (!rc)
        {
            CameraLockMutex(pCtxt->mutex);
            pCtxt->max96714_reg_setting.reg_array = max96714_intr_enable_array;
            pCtxt->max96714_reg_setting.size = STD_ARRAY_SIZE(max96714_intr_enable_array);

            SHIGH("setup_gpio_interrupt and max96714_intr_enable_array for (0x%d)", pCtxt->slave_addr);

            if ((rc = pCtxt->platform_fcn_tbl.i2c_slave_write_array(
                            pCtxt->ctrl,
                            pCtxt->slave_addr,
                            &pCtxt->max96714_reg_setting)))
            {
                SERR("Failed to start max96714_init_intr_array (0x%x)", pCtxt->slave_addr);
            }
            CameraUnlockMutex(pCtxt->mutex);

            pCtxt->max96714_sensors[MAXIM_LINK_A].signal_status = INTR_SIGNAL_STATUS_NONE;
            pCtxt->max96714_sensors[MAXIM_LINK_B].signal_status = INTR_SIGNAL_STATUS_NONE;
            pCtxt->max96714_sensors[MAXIM_LINK_C].signal_status = INTR_SIGNAL_STATUS_NONE;
            pCtxt->max96714_sensors[MAXIM_LINK_D].signal_status = INTR_SIGNAL_STATUS_NONE;
        }
    }
#endif /*MAX96714_ENABLE_INTR_HANDLER*/

    CameraLogEvent(CAMERA_SENSOR_EVENT_PROBED, 0, 0);

    return rc;
}

/**
*******************************************************************************
 * FUNCTION:    max96714_sensor_init_setting
 *
 * DESCRIPTION: Serializer and De-serializer initialisation is performed.
*******************************************************************************
**/
static int max96714_sensor_init_setting(void* ctxt)
{
    int rc = 0;
    SHIGH("max96714_sensor_init_setting()");

    if(ctxt == NULL)
    {
        SERR("Invalid ctxt pointer (0x%x)",ctxt);
        return -1;
    }

    max96714_context_t* pCtxt = (max96714_context_t*)ctxt;

    if(!pCtxt->num_connected_sensors)
    {
        SHIGH("skipping as no sensors detected");
        return 0;
    }
    else
    {
        CameraLogEvent(CAMERA_SENSOR_EVENT_INITIALIZE_START, 0, 0);
        if(pCtxt->subdev_id == 0)
        {
           ais_log_kpi(AIS_EVENT_KPI_SENSOR_PROG_START);
        }
       
        rc = max96714_set_init_sequence(pCtxt);
        if(rc)
        {
            SERR("Failed to set init sequence for de-serializer(0x%x)", pCtxt->slave_addr);
            return rc;
        }
        SHIGH("max96714_sensor_init_setting 1 rc = %d",rc);

        if(pCtxt->subdev_id == 0)
        {
           ais_log_kpi(AIS_EVENT_KPI_SENSOR_PROG_END);
        }
        CameraLogEvent(CAMERA_SENSOR_EVENT_INITIALIZE_DONE, 0, 0);
    }
    return rc;
}

//the below function is not at all required
/**
*******************************************************************************
 * FUNCTION:    max96714_sensor_set_channel_mode
 *
 * DESCRIPTION:
*******************************************************************************
**/
static int max96714_sensor_set_channel_mode(void* ctxt, unsigned int src_id_mask, unsigned int mode)
{
    (void)ctxt;
    (void)mode;
    (void)src_id_mask;

    SHIGH("max96714_sensor_set_channel_mode()");

    return 0;
}

/**
*******************************************************************************
 * FUNCTION:   max96714_sensor_start_stream
 *
 * DESCRIPTION: writes the register configuration for starting stream on serializer
 *              as well as De-serializer
*******************************************************************************
**/
static int max96714_sensor_start_stream(void* ctxt, unsigned int src_id_mask)
{
    int rc = 0;
    unsigned int i = 0;
    unsigned int started_mask = 0;

    SHIGH("max96714_sensor_start_stream(), src_id_mask 0x%x", src_id_mask);

    if (ctxt == NULL)
    {
        SERR("Invalid ctxt pointer (0x%x)",ctxt);
        return -1;
    }

    max96714_context_t* pCtxt = (max96714_context_t*)ctxt;

    //Now start the cameras
    SERR("num_supported_sensors - %d, src_id_mask - %d\n", pCtxt->num_supported_sensors, src_id_mask);
    for (i = 0; i < pCtxt->num_supported_sensors; i++)
    {
        if ((1 << i) & src_id_mask)
        {
            SERR("sensor state - %d\n", pCtxt->max96714_sensors[i].state);
            if (SENSOR_STATE_INITIALIZED == pCtxt->max96714_sensors[i].state)
            {
                SENSOR_WARN("starting slave %x", pCtxt->max96714_sensors[i].serializer_addr);
                {
                    CameraLockMutex(pCtxt->mutex);
                    //Only write to camera if sender
                    SERR("opMode - %d\n", pCtxt->max96714_config.opMode);
                    if (!pCtxt->max96714_config.opMode)
                    {
                        pCtxt->max96714_sensors[i].sensor->start_link(pCtxt, i);
                    }
                    CameraUnlockMutex(pCtxt->mutex);
                }
                pCtxt->max96714_sensors[i].state = SENSOR_STATE_STREAMING;
                started_mask |= (1 << i);
            }
            else
            {
                /*TODO: change this to SERR once we limit which slaves to start*/
                SHIGH("sensor 0x%x not ready to start (state=%d) - bad state",
                        pCtxt->max96714_sensors[i].serializer_addr, pCtxt->max96714_sensors[i].state);
            }
        }
    }

    //pCtxt->state = MAX96714_STATE_INITIALIZED;
    SERR("rc - %d pCtxt->state - %d started_mask - %d\n", rc, pCtxt->state, started_mask);

    if (!rc &&
        MAX96714_STATE_INITIALIZED == pCtxt->state &&
        started_mask)
    {
#ifdef MAX96714_ENABLE_INTR_HANDLER
        // start stream only if no bridge error
        unsigned short link_src;
        bool err_flag = false;
        unsigned int retry_cnt = 0;
        max96714_intr_read_global_error(pCtxt, &err_flag);
        while (retry_cnt < MAX96714_MAX_ERROR_CHECK_CNT)
        {
            max96714_intr_clear_cnt(pCtxt);
            max96714_intr_read_status(pCtxt, &link_src);
            max96714_intr_read_global_error(pCtxt, &err_flag);
            if (!err_flag)
                break;

            retry_cnt++;

            CameraSleep(10);
        }

        if (retry_cnt == MAX96714_MAX_ERROR_CHECK_CNT)
        {
            for (i = 0; i < pCtxt->num_supported_sensors; i++)
            {
                if ((1 << i) & started_mask)
                {
                    pCtxt->max96714_sensors[i].state = SENSOR_STATE_INITIALIZED;
                }
            }
            SERR("Shouldn't start de-serializer(0x%d) with error", pCtxt->slave_addr);
            return -1;
        }
#endif /*MAX96714_ENABLE_INTR_HANDLER*/
/*
    for(int i = 0;i < STD_ARRAY_SIZE(max96701_serializer_init_reg_array);i++)
    {
        int ser_write = 15;
        struct camera_i2c_reg_array *wr_reg_arr = &max96701_serializer_init_reg_array[i];
        do
        {
            rc = max96701_sensor_reg_write(pCtxt, pSensor->serializer_addr, wr_reg_arr->reg_addr, wr_reg_arr->reg_data, wr_reg_arr->delay);
            if (rc == 0)
            {
                //SHIGH("Success 0x%x --> 0x%x in %dth retry",wr_reg_arr->reg_addr, wr_reg_arr->reg_data, ser_write);
                break;
            }
            else{
                SHIGH("Fail 0x%x --> 0x%x in %dth retry",wr_reg_arr->reg_addr, wr_reg_arr->reg_data, ser_write);
                CameraSleep(10);
            }
        } while (--ser_write > 0);
    }     
*/

            CameraLockMutex(pCtxt->mutex);
            //@todo: dynamically only start needed streams
            pCtxt->max96714_reg_setting.reg_array = max96714_start_reg_array;
            pCtxt->max96714_reg_setting.size = STD_ARRAY_SIZE( max96714_start_reg_array);

            SERR("starting deserializer - enabling MIPI output");
            //Start the deserialzer
            if ((rc = pCtxt->platform_fcn_tbl.i2c_slave_write_array(
                    pCtxt->ctrl,
                    pCtxt->slave_addr,
                    &pCtxt->max96714_reg_setting)))
            {
                SERR("Failed to start de-serializer(0x%x)", pCtxt->slave_addr);
            }
            else
            {
                pCtxt->state = MAX96714_STATE_STREAMING;
            }
            CameraUnlockMutex(pCtxt->mutex);
    }

    if (!rc)
    {
        pCtxt->streaming_src_mask |= started_mask;
    }

    CameraLogEvent(CAMERA_SENSOR_EVENT_STREAM_START, 0, 0);
    SHIGH("max96714(0x%x) streaming...pCtxt->streaming_src_mask 0x%x",
        pCtxt->slave_addr, pCtxt->streaming_src_mask);

    return rc;
}

/**
*******************************************************************************
 * FUNCTION:   max96714_sensor_stop_stream
 *
 * DESCRIPTION: writes the register configuration for stop stream on serializer
 *               as well as De-serializer
*******************************************************************************
**/
static int max96714_sensor_stop_stream(void* ctxt, unsigned int src_id_mask)
{
    int rc = 0;
    unsigned int i;
    SHIGH("max96714_sensor_stop_stream(), src_id_mask 0x %x", src_id_mask);

    if (ctxt == NULL)
    {
        SERR("Invalid ctxt pointer (0x%x)",ctxt);
        return -1;
    }

    max96714_context_t* pCtxt = (max96714_context_t*)ctxt;

    /*stop transmitter first if no more clients*/
    if (!rc && MAX96714_STATE_STREAMING == pCtxt->state)
    {
        pCtxt->streaming_src_mask &= (~src_id_mask);
        SHIGH("stopping max96714 0x%x transmitter (%x)", pCtxt->slave_addr, pCtxt->streaming_src_mask);

        /*stop if no slaves streaming*/
        if (!pCtxt->streaming_src_mask)
        {
            pCtxt->max96714_reg_setting.reg_array = max96714_stop_reg_array;
            pCtxt->max96714_reg_setting.size = STD_ARRAY_SIZE(max96714_stop_reg_array);

            CameraLockMutex(pCtxt->mutex);
            if ((rc = pCtxt->platform_fcn_tbl.i2c_slave_write_array(
                     pCtxt->ctrl,
                     pCtxt->slave_addr,
                     &pCtxt->max96714_reg_setting)))
            {
                 SERR("Failed to stop de-serializer(0x%x)", pCtxt->slave_addr);
            }
            CameraUnlockMutex(pCtxt->mutex);

            pCtxt->state = MAX96714_STATE_INITIALIZED;
        }
    }

    /*then stop slaves*/
    for (i = 0; i < pCtxt->num_supported_sensors; i++)
    {
        if ((1 << i) & src_id_mask)
        {
            SHIGH("stopping slave %x", pCtxt->max96714_sensors[i].serializer_addr);
            if (SENSOR_STATE_STREAMING == pCtxt->max96714_sensors[i].state)
            {
                CameraLockMutex(pCtxt->mutex);
                rc = pCtxt->max96714_sensors[i].sensor->stop_link(pCtxt, i);
                CameraUnlockMutex(pCtxt->mutex);
                if (rc)
                {
                    /*TODO: change this to SERR once we limit which slaves to stop*/
                    SERR("sensor 0x%x failed to stop", pCtxt->max96714_sensors[i].serializer_addr);
                }
                pCtxt->max96714_sensors[i].state = SENSOR_STATE_INITIALIZED;
            }
            else
            {
                /*TODO: change this to SERR once we limit which slaves to stop*/
                SERR("sensor 0x%x not in state to stop (state=%d) - bad state",
                    pCtxt->max96714_sensors[i].serializer_addr, pCtxt->max96714_sensors[i].state);
            }
        }
    }

    /* TODO: cleanup in case of failure */
    CameraLogEvent(CAMERA_SENSOR_EVENT_STREAM_STOP, 0, 0);
    SHIGH("max96714(0x%x) stopped", pCtxt->slave_addr);

    return rc;
}

/**
*******************************************************************************
 * FUNCTION: max96714_sensor_set_platform_func_table
 *
 * DESCRIPTION: Copies the initialization table in pctxt.
*******************************************************************************
 **/
static int max96714_sensor_set_platform_func_table(void* ctxt, sensor_platform_func_table_t* table)
{
    SHIGH("max96714_sensor_set_platform_func_table");

    if(ctxt == NULL)
    {
        SERR("Invalid ctxt pointer (0x%x)",ctxt);
        return -1;
    }

    max96714_context_t* pCtxt = (max96714_context_t*)ctxt;

    if (!pCtxt->platform_fcn_tbl_initialized)
    {
        if (!table || !table->i2c_slave_write_array || !table->i2c_slave_read)
        {
            SERR("Invalid i2c func table param");
            return -1;
        }

        pCtxt->platform_fcn_tbl = *table;
        pCtxt->platform_fcn_tbl_initialized = 1;
        SLOW("i2c func table set");
    }

    return 0;
}
/*
static int max96714_calculate_exposure(void* ctxt, unsigned int src_id, sensor_exposure_info_t* exposure_info)
{
    max96714_context_t* pCtxt = (max96714_context_t*)ctxt;
    int rc = 0;

    if (pCtxt == NULL)
    {
        SERR("pCtxt is null");
        return -1;
    }

    if (src_id < pCtxt->num_supported_sensors)
    {
        if (pCtxt->max96714_sensors[src_id].sensor &&
            pCtxt->max96714_sensors[src_id].sensor->calculate_exposure)
        {
            rc = pCtxt->max96714_sensors[src_id].sensor->calculate_exposure(pCtxt, src_id, exposure_info);
        }
    }
    else
    {
        SERR("invalid src_id %d", src_id);
        rc = -1;
    }

    return rc;
}

static int max96714_sensor_exposure_config(void* ctxt, unsigned int src_id, sensor_exposure_info_t* exposure_info)
{
    max96714_context_t* pCtxt = (max96714_context_t*)ctxt;
    int rc = 0;

    if (pCtxt == NULL)
    {
        SERR("pCtxt is null");
        return -1;
    }

    if (src_id < pCtxt->num_supported_sensors)
    {
        if (pCtxt->max96714_sensors[src_id].sensor &&
            pCtxt->max96714_sensors[src_id].sensor->apply_exposure)
        {
            rc = pCtxt->max96714_sensors[src_id].sensor->apply_exposure(pCtxt, src_id, exposure_info);
        }
    }
    else
    {
        SERR("invalid src_id %d", src_id);
        rc = -1;
    }

    return rc;
}

static int max96714_sensor_hdr_exposure_config(void* ctxt, unsigned int src_id, qcarcam_hdr_exposure_config_t* hdr_exposure)
{
    max96714_context_t* pCtxt = (max96714_context_t*)ctxt;
    int rc = 0;

    if (pCtxt == NULL)
    {
        SERR("pCtxt is null");
        return -1;
    }

    if (src_id < pCtxt->num_supported_sensors)
    {
        if (pCtxt->max96714_sensors[src_id].sensor &&
            pCtxt->max96714_sensors[src_id].sensor->apply_hdr_exposure)
        {
            rc = pCtxt->max96714_sensors[src_id].sensor->apply_hdr_exposure(pCtxt, src_id, hdr_exposure);
        }
    }
    else
    {
        SERR("invalid src_id %d", src_id);
        rc = -1;
    }

    return rc;
}

static int max96714_sensor_gamma_config(void* ctxt, unsigned int src_id, qcarcam_gamma_config_t* gamma)
{
    max96714_context_t* pCtxt = (max96714_context_t*)ctxt;
    int rc = 0;

    if (src_id < pCtxt->num_supported_sensors)
    {
        if (pCtxt->max96714_sensors[src_id].sensor &&
            pCtxt->max96714_sensors[src_id].sensor->apply_gamma)
        {
            rc = pCtxt->max96714_sensors[src_id].sensor->apply_gamma(pCtxt, src_id, gamma);
        }
        else
        {
            SERR("Unsupported gamma config for %d", src_id);
            rc = -1;
        }
    }
    else
    {
        SERR("invalid src_id %d", src_id);
        rc = -1;
    }

    return rc;
}

static int max96714_sensor_set_vendor_param(void* ctxt, unsigned int src_id, qcarcam_vendor_param_t* param)
{
    max96714_context_t* pCtxt = (max96714_context_t*)ctxt;
    CameraInputEventPayloadType payload = {};
    int rc = 0;
    CAM_UNUSED(src_id);

    SHIGH("data[0]= %u data[1]= %u", param->data[0], param->data[1]);
    payload.src_id = src_id;
    payload.vendor_data = *param;
    pCtxt->platform_fcn_tbl.event_cb(pCtxt->ctrl, INPUT_EVENT_VENDOR, &payload);

    return rc;
}

static int max96714_sensor_get_vendor_param(void* ctxt, unsigned int src_id, qcarcam_vendor_param_t* param)
{
    max96714_context_t* pCtxt = (max96714_context_t*)ctxt;
    int rc = 0;
    CAM_UNUSED(src_id);

    SHIGH("data[0] = %u", param->data[0]);
    param->data[1] = pCtxt->revision;

    return rc;
}

static int max96714_sensor_s_param(void* ctxt, qcarcam_param_t id, unsigned int src_id, void* param)
{
    int rc = 0;

    if (ctxt == NULL)
    {
        SERR("Invalid ctxt");
        return -1;
    }

    if (param == NULL)
    {
        SERR("Invalid params");
        return -1;
    }

    switch(id)
    {
        case QCARCAM_PARAM_GAMMA:
            rc = max96714_sensor_gamma_config(ctxt, src_id, (qcarcam_gamma_config_t*)param);
            break;
        case QCARCAM_PARAM_VENDOR:
            rc = max96714_sensor_set_vendor_param(ctxt, src_id, (qcarcam_vendor_param_t*)param);
            break;
        default:
            SERR("Param not supported = %d", id);
            rc = -1;
            break;
    }
    return rc;
}

static int max96714_sensor_g_param(void* ctxt, qcarcam_param_t id, unsigned int src_id, void* param)
{
    int rc = 0;

    if (ctxt == NULL)
    {
        SERR("Invalid ctxt");
        return -1;
    }

    if (param == NULL)
    {
        SERR("Invalid params");
        return -1;
    }

    switch(id)
    {
        case QCARCAM_PARAM_GAMMA:
            rc = CAMERA_EUNSUPPORTED;
            break;
        case QCARCAM_PARAM_VENDOR:
            rc = max96714_sensor_get_vendor_param(ctxt, src_id, (qcarcam_vendor_param_t*)param);
            break;
        default:
            SERR("Param not supported = %d", id);
            rc = -1;
            break;
    }
    return rc;

}
*/

/**
*******************************************************************************
 * FUNCTION: CameraSensorDevice_Open_max96714
 *
 * DESCRIPTION: Entry function for device driver framework
*******************************************************************************
 **/
CAM_API CameraResult CameraSensorDevice_Open_max96714(CameraDeviceHandleType** ppNewHandle,
        CameraDeviceIDType deviceId)
{
    sensor_lib_interface_t sensor_lib_interface = {
            .sensor_open_lib = max96714_sensor_open_lib,
    };

    return CameraSensorDevice_Open(ppNewHandle, deviceId, &sensor_lib_interface);
}
