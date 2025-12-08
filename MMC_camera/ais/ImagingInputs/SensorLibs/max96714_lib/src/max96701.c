/**
 * @file whetron_ext_isp.c
 *
 * Copyright (c) 2019 Qualcomm Technologies, Inc.
 * All Rights Reserved.
 * Confidential and Proprietary - Qualcomm Technologies, Inc.
 */

#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "max96701.h"

/**
 * The sensor embeds extra 4 lines of metadata with ISP parameters, this is the default behaviour
 * Adding this by default, if possible to query, will add code to this later
 **/

#ifdef TATA_CAMERA
    #define SENSOR_WIDTH    1280
    #define SENSOR_HEIGHT   960
    #define SENSOR_FRATE    30
#else // MMC alternate camera 
    #define SENSOR_WIDTH    1280
    #define SENSOR_HEIGHT   800
    #define SENSOR_FRATE    60
#endif

//static struct camera_i2c_reg_array max96701_init_link_reg_array_lh_avm[] = MAX96701_INIT_LINK_REG_ARRAY_GMSL_LH_AVM;

static int max96701_detect(max96714_context_t* pCtxt, uint32 link);
static int max96701_get_link_cfg(max96714_context_t* ctxt, uint32 link, max96714_link_cfg_t* p_cfg);
static int max96701_init_link(max96714_context_t* ctxt, uint32 link);
static int max96701_start_link(max96714_context_t* ctxt, uint32 link);
static int max96701_stop_link(max96714_context_t* ctxt, uint32 link);
//static int max96701_reconfig_i2caddr(max96714_context_t* pCtxt, uint32 link);

// static struct camera_i2c_reg_array max96701_init_link_reg_array[] = MAX96701_INIT_LINK_REG_ARRAY;
static struct camera_i2c_reg_array max96701_serializer_init_reg_array[] = MAX96701_SER_INIT;


max96714_sensor_t max96701_info = {
    .id = MAXIM_SENSOR_ID_MAX96701_SER,
    .detect = max96701_detect,
    .get_link_cfg = max96701_get_link_cfg,
    .init_link = max96701_init_link,
    .start_link = max96701_start_link,
    .stop_link = max96701_stop_link,
};

/* KB: SVM/AR-NAVI both are 8 bit addr, 8 bit data read/write */
static struct camera_i2c_reg_setting cam_ser_reg_setting =
{
    .reg_array = NULL,
    .size = 0,
    .addr_type = CAMERA_I2C_BYTE_ADDR,
    .data_type = CAMERA_I2C_BYTE_DATA,
};

/**
 * For UYVY 8bpp set to QCARCAM_FMT_UYVY_8 / CSI_DT_RAW8
 * For UYVY 10bpp set to QCARCAM_FMT_UYVY_10 / CSI_DT_RAW10
 */

#define CID_VC0        0
#define CID_VC1        4
#define CID_VC2        8
#define CID_VC3        12

// max96714_sensor_t* max96701_get_sensor_info(void)
// {
//     return &max96701_info;
// }

static maxim_pipeline_t cam_pipelines[MAXIM_LINK_MAX] =
{
    {
        .id = MAXIM_PIPELINE_X,
        .mode =
        {
            .fmt = QCARCAM_FMT_UYVY_8,
            .res = {.width = SENSOR_WIDTH, .height = SENSOR_HEIGHT, .fps = SENSOR_FRATE},
            .channel_info = {.vc = 0, .dt = CSI_DT_YUV422_8, .cid = CID_VC0},
        },
    },
};
/*
int max96701_sensor_reg_write(void* ctxt, unsigned int slave_addr, unsigned int reg_addr, unsigned int reg_data)
{
	int rc = 0;
	struct camera_i2c_reg_array wr_reg[] = {{0, 0, 0}};
	max96714_context_t* pCtxt = (max96714_context_t*)ctxt;
	CameraLockMutex(pCtxt->mutex);

    cam_ser_reg_setting.addr_type = CAMERA_I2C_BYTE_ADDR;
	cam_ser_reg_setting.reg_array = wr_reg;
    cam_ser_reg_setting.size = STD_ARRAY_SIZE(wr_reg);
    cam_ser_reg_setting.reg_array[0].reg_addr = reg_addr;
	cam_ser_reg_setting.reg_array[0].reg_data = reg_data;

    rc = pCtxt->platform_fcn_tbl.i2c_slave_write_array(pCtxt->ctrl, slave_addr, &cam_ser_reg_setting);
	if(rc != 0)
	{
		SERR("Failed to write max96701 sensor(slave_addr-0x%x) reg[0x%x] with data[0x%x], rc=%d!", slave_addr, reg_addr, reg_data, rc);
	}
	CameraUnlockMutex(pCtxt->mutex);
	
	return rc;	
}
*/
int max96701_sensor_reg_write(void* ctxt, unsigned int slave_addr, unsigned int reg_addr, unsigned int reg_data, unsigned int delay)
{
	int rc = 0;
	struct camera_i2c_reg_array wr_reg[] = {{0, 0, 0}};
	max96714_context_t* pCtxt = (max96714_context_t*)ctxt;
	CameraLockMutex(pCtxt->mutex);

    cam_ser_reg_setting.addr_type = CAMERA_I2C_BYTE_ADDR;
	cam_ser_reg_setting.reg_array = wr_reg;
    cam_ser_reg_setting.size = STD_ARRAY_SIZE(wr_reg);
    cam_ser_reg_setting.reg_array[0].reg_addr = reg_addr;
	cam_ser_reg_setting.reg_array[0].reg_data = reg_data;
    cam_ser_reg_setting.reg_array[0].delay = delay;

    rc = pCtxt->platform_fcn_tbl.i2c_slave_write_array(pCtxt->ctrl, slave_addr, &cam_ser_reg_setting);
	if(rc != 0)
	{
		SERR("Failed to write max96701 sensor(slave_addr-0x%x) reg[0x%x] with data[0x%x] and delay[%d], rc=%d!", slave_addr, reg_addr, reg_data, delay, rc);
	}
	CameraUnlockMutex(pCtxt->mutex);
	
	return rc;	
}

/*
int max96701_sensor_reg_read(void* ctxt, unsigned int slave_addr, unsigned int reg_addr, unsigned int* reg_data)
{
	int rc = 0;
	struct camera_i2c_reg_array rd_reg[] = {{0, 0, 0}};
	max96714_context_t* pCtxt = (max96714_context_t*)ctxt;
	CameraLockMutex(pCtxt->mutex);
    
    cam_ser_reg_setting.addr_type = CAMERA_I2C_BYTE_ADDR;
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
		SERR("Failed to read max96701 sensor(slave_addr=0x%x) reg[0x%x], rc=%d!", slave_addr, reg_addr, rc);
	}
	CameraUnlockMutex(pCtxt->mutex);
	
	return rc;
}
*/
// int max96701_sensor_batch_write(void* ctxt, unsigned int slave_addr, struct camera_i2c_reg_array* array_reg, int array_size)
// {
// 	int rc = -1;
// 	max96714_context_t* pCtxt = (max96714_context_t*)ctxt;
// 	CameraLockMutex(pCtxt->mutex);
    
//     cam_ser_reg_setting.addr_type = CAMERA_I2C_BYTE_ADDR;
// 	cam_ser_reg_setting.reg_array = array_reg;
//     cam_ser_reg_setting.size = array_size;
    
//     rc = pCtxt->platform_fcn_tbl.i2c_slave_write_array(pCtxt->ctrl, slave_addr, &cam_ser_reg_setting);
// 	if(rc != 0)
// 	{
// 		SERR("Failed to write max96701 batch reg, rc=%d!", rc);
// 	}
// 	CameraUnlockMutex(pCtxt->mutex);
	
// 	return rc;
// }

#if 0
static int max96701_reconfig_i2caddr(max96714_context_t* pCtxt, uint32 link)
{
    int rc = 0;
    struct camera_i2c_reg_array write_regs[] = { {0x00, 0x00, MAX96701_WRITE_DELAY} };

    max96701_sensor_info_t* pSensor = &pCtxt->max96701_sensors[link];
    pSensor->serializer_addr = CAM_SENSOR_DEFAULT_ADDR;
    cam_ser_reg_setting.addr_type = CAMERA_I2C_BYTE_ADDR;
    cam_ser_reg_setting.reg_array = write_regs;
    cam_ser_reg_setting.size = STD_ARRAY_SIZE(write_regs);
    cam_ser_reg_setting.reg_array[0].reg_data = pSensor->serializer_alias;

    CameraSleep(5000);
    rc = pCtxt->platform_fcn_tbl.i2c_slave_write_array(
        pCtxt->ctrl,
        pSensor->serializer_addr,
        &cam_ser_reg_setting);

    if (rc)
    {
        SERR("Failed to reconfig camera serializer(0x%x) i2c slave address, reason = %s\n", pSensor->serializer_addr, strerror(errno));
    }
    else
    {
        SHIGH("max96701 Link[%d]: Attached CAM reconfig @0x%X success\n", link, pSensor->serializer_alias);
        pSensor->serializer_addr = pSensor->serializer_alias;
    }

    return rc;
}
#endif

static int max96701_detect(max96714_context_t* pCtxt, uint32 link)
{
    int rc = 0;

    return rc;
}

static int max96701_get_link_cfg(max96714_context_t* ctxt, uint32 link, max96714_link_cfg_t* p_cfg)
{
    max96714_context_t* pCtxt = ctxt;
    p_cfg->num_pipelines = 1;
    p_cfg->pipelines[0] = cam_pipelines[link];
  
    return 0;
}

static int max96701_init_link(max96714_context_t* ctxt, uint32 link)
{
    int rc = 0;
    
    max96714_context_t* pCtxt = ctxt;
    
/*  pCtxt->max96701_reg_setting.reg_array = max96701_init_reg_array;
    pCtxt->max96701_reg_setting.size = STD_ARRAY_SIZE(max96701_init_reg_array);
    if ((rc = pCtxt->platform_fcn_tbl.i2c_slave_write_array(pCtxt->ctrl, pCtxt->slave_addr, &pCtxt->max96701_reg_setting)))
    {
        SERR("Unable to init serializer 0x%x", pCtxt->slave_addr);
        return -1;
    }
 */
    max96714_sensor_info_t* pSensor = &pCtxt->max96714_sensors[link];
    // //struct camera_i2c_reg_array rd_reg[] = {{0x01, 0, 0}};//{reg_addr, reg_data, delay}

    // if (pCtxt->max96701_config.camera_name == W616_AVM)
    // {
    //     if (link == 0)
    //     {
    //         rc = max96701_sensor_reg_write(pCtxt, 0x80, 0x00, 0x82);
    //         if (rc == 0)
    //         {
    //             pSensor->serializer_addr = 0x82;
    //             //CameraSleep(100);
    //         }
    //         else
    //         {
    //             SHIGH("No Max96715 Serializer available to initialize for link = %d", link);
    //             return 0;
    //         }
    //     }
    //     else if (link == 1)
    //     {
    //         rc = max96701_sensor_reg_write(pCtxt, 0x80, 0x00, 0x84);
    //         if (rc == 0)
    //         {
    //             pSensor->serializer_addr = 0x84;
    //             //CameraSleep(100);
    //         }
    //         else
    //         {
    //             SHIGH("No Max96715 Serializer available to initialize for link = %d", link);
    //             return 0;
    //         }
    //     }
    //     else if (link == 2)
    //     {
    //         rc = max96701_sensor_reg_write(pCtxt, 0x80, 0x00, 0x86);
    //         if (rc == 0)
    //         {
    //             pSensor->serializer_addr = 0x86;
    //             //CameraSleep(100);
    //         }
    //         else
    //         {
    //             SHIGH("No Max96715 Serializer available to initialize for link = %d", link);
    //             return 0;
    //         }
    //     }
    //     else
    //     {
    //         rc = max96701_sensor_reg_write(pCtxt, 0x80, 0x00, 0x88);
    //         if (rc == 0)
    //         {
    //             pSensor->serializer_addr = 0x88;
    //             //CameraSleep(100);
    //         }
    //         else
    //         {
    //             SHIGH("No Max96715 Serializer available to initialize for link = %d", link);
    //             return 0;
    //         }
    //     }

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

    // }
    // SHIGH("Entered init link in max96701");
    // cam_ser_reg_setting.reg_array = max96701_serializer_init_reg_array;
    // cam_ser_reg_setting.size = STD_ARRAY_SIZE(max96701_serializer_init_reg_array);
    // if ((rc = pCtxt->platform_fcn_tbl.i2c_slave_write_array(pCtxt->ctrl, pSensor->serializer_addr, &cam_ser_reg_setting)))
    // {
    //     SERR("Unable to configure the serializer 0x%x", pSensor->serializer_addr);
    //     return -1;
    // }
    SHIGH("Serializer 0x%x initialized successfully ", pSensor->serializer_addr);
    pSensor->state = SENSOR_STATE_INITIALIZED;
    return rc;
}

static int max96701_start_link(max96714_context_t* ctxt, uint32 link)
{
    max96714_context_t* pCtxt = ctxt;
    max96714_sensor_info_t* pSensor = &pCtxt->max96714_sensors[link];
    int rc = 0;

    if (pSensor->state != SENSOR_STATE_INITIALIZED)
    {
        SERR("max96701 %d start in wrong state %d\n", link, pSensor->state);
        return -1;
    }

    pSensor->state = SENSOR_STATE_STREAMING;

    return rc;
}

static int max96701_stop_link(max96714_context_t* ctxt, uint32 link)
{
    max96714_context_t* pCtxt = ctxt;
    max96714_sensor_info_t* pSensor;
    int rc = 0;

    pSensor = &pCtxt->max96714_sensors[link];
    if (SENSOR_STATE_STREAMING == pSensor->state)
    {
        pSensor->state = SENSOR_STATE_INITIALIZED;
    }
    else
    {
        SERR("max96701 %d stop in wrong state %d ", link, pSensor->state);
        rc = -1;
    }

    return rc;
}