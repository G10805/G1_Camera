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

#ifndef TEST_PDC_HPP_
#define TEST_PDC_HPP_
/******************************************************************************
 *                                 System Includes                            *
 ******************************************************************************/
/******************************************************************************
 *                                 Project Includes                           *
 ******************************************************************************/

#include <queue>
#include <memory>
#include <stdlib.h>
#include <sstream>
#include <fstream>
#include <string>
#include "TexWrapper.h"

#define ZONE1 33
#define ZONE2 40
#define ZONE3 60
#define ZONE4 80
#define ZONE5 103
#define ZONE6 125

#define FZONE1 28
#define FZONE2 30
#define FZONE3 45
#define FZONE4 60
#define FZONE5 80
#define FZONE6 100

#define Z1 1
#define Z2 2
#define Z3 3
#define Z4 4
#define Z5 5
#define Z6 6

#define sensor_RLH 1
#define sensor_RMLH 2
#define sensor_RMRH 3
#define sensor_RRH 4

#define sensor_FLH 5
// #define sensor_FMLH 6
// #define sensor_FMRH 7
#define sensor_FRH 8
#define sensor2_RLH 9
#define sensor2_RRH 10

using namespace std;

/**
 * @class SystemRVCAnim
 * @brief
 *  This class initializes Animation and RVC overlay instance and properties.
 */
class pdcRender
{
public:
  /**
   * @fn ~SystemRVCAnim
   * @RvcOverlayAni
   *  Destructor
   */
   
  void deletepdc(); 
  virtual ~pdcRender();

  bool setupGraphics();

  void load_png(int rvcpdcvarients);

  int j = 1;
  // void zone_pdc();

  int PDcHuVisualZoneRearLHSensState;
  int PDcHuVisualZoneRearMidLHSensState;
  int PDcHuVisualZoneRearMidRHSensState;
  int PDcHuVisualZoneRearRHSensState;

  int PDcHuVisualZoneFrontLHSensState;
  int PDcHuVisualZoneFrontMidLHSensState;
  int PDcHuVisualZoneFrontMidRHSensState;
  int PDcHuVisualZoneFrontRHSensState;

  int zoneRL = 0;
  int zoneRML = 0;
  int zoneRMR = 0;
  int zoneRR = 0;
  int zoneFL = 0;
  int zoneFML = 0;
  int zoneFMR = 0;
  int zoneFR = 0;
  int zone2RL=0;
  int zone2RR=0;
  
  void pdcSensor(int sensor, int senState);

  int getZone(int pdcSensState);
  int getFrontZone(int pdcSensState);

  void zone_RLH(int zone);
  void zone_RMLH(int zone);
  void zone_RMRH(int zone);
  void zone_RRH(int zone);

  void zone_FLH(int zone);
  void zone_FMLH(int zone);
  void zone_FMRH(int zone);
  void zone_FRH(int zone);
  
  void zone_2SRLH(int zone);
  void zone_2SRH(int zone);

  void renderFrame();
  
  void renderFrame2sensor(int pdcrearfault);

  bool initialize();
  /**
   * @fn Copy Constructor
   * @brief
   *  The user of this class is intended to construct in the either of
   *  the ways stated above in this file.
   */
  pdcRender(const pdcRender &);
  /**
   * @fn Assignment operator
   * @brief
   *  The user of this class should not use assignment operator.
   */
  pdcRender &operator=(const pdcRender &);
  /**
   * @fn getInstance
   * @brief
   *  This method returns an instance of SystemRVCAnim.
   * @return An instance of pdcRender
   */
  static pdcRender *getInstance();
  /**
   * \fn initWindow
   * \brief
   *  Initialize the native window to display the Rvc overlay or Animationon on plane1.
   */
  bool initialize(/*ANativeWindow*/ EGLNativeWindowType window,string PDC_varient);

  void pdclibtest();

  NativeWindowType native_window;

  NativeWindowType createNativeWindows(void);

  std::unique_ptr<TexWrapper> carImageView;
  
  int rvcpdcvarient=0;

private:
  /**
   * @fn Default private Constructor
   * @brief
   *  The user of this class is intended to construct in the either of
   *  the ways stated above in this file.
   */
  pdcRender();

  static pdcRender *OBJpdc;
};
#endif /* SYSTEM_RVC_ANIM_HPP_ */
