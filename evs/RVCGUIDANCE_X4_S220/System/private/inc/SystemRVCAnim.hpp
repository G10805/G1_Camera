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
 *  Author:              chethan TC--ctc@visteon.com
 ******************************************************************************/
#ifndef SYSTEM_RVC_ANIM_HPP_
#define SYSTEM_RVC_ANIM_HPP_
/******************************************************************************
 *                                 System Includes                            *
 ******************************************************************************/
/******************************************************************************
 *                                 Project Includes                           *
 ******************************************************************************/
#include "Window.hpp"
#include "RvcOverlay.hpp"
#include <queue>
#include <memory>
#include <stdlib.h>
#include "fps.hpp"
#include <sstream>
#include <fstream>
#include <string>

#define VAR_S220 	0
#define VAR_W502_RVC 	1
#define VAR_S237	2
#define VAR_S240 	3
#define VAR_W502_FVC	33
#define VAR_W618        4

using namespace std;

class RvcWindow;
class PlayAnimation;
class MSGClient;

class RvcOverLay;

/**
 * @class SystemRVCAnim
 * @brief
 *  This class initializes Animation and RVC overlay instance and properties.
 */
class SystemRVCAnim
{
public:
  /**
   * @fn ~SystemRVCAnim
   * @RvcOverlayAni
   *  Destructor
   */
  virtual ~SystemRVCAnim();
  /**
   * @fn Copy Constructor
   * @brief
   *  The user of this class is intended to construct in the either of
   *  the ways stated above in this file.
   */
  SystemRVCAnim(const SystemRVCAnim &);
  /**
   * @fn Assignment operator
   * @brief
   *  The user of this class should not use assignment operator.
   */
  SystemRVCAnim &operator=(const SystemRVCAnim &);
  /**
   * @fn getInstance
   * @brief
   *  This method returns an instance of SystemRVCAnim.
   * @return An instance of SystemRVCAnim
   */
  static SystemRVCAnim *getInstance();
  /**
   * \fn initWindow
   * \brief
   *  Initialize the native window to display the Rvc overlay or Animationon on plane1.
   */
  void initWindow(EGLNativeWindowType window, int var);

  void SetSteeringAngle(float SteeringAngle);
  
  void Testangle();
  
  void ClearGuidanceResource();
private:
  /**
   * @fn Default private Constructor
   * @brief
   *  The user of this class is intended to construct in the either of
   *  the ways stated above in this file.
   */
  SystemRVCAnim();

  static SystemRVCAnim *OBJSystemRVCAnim;
};
#endif /* SYSTEM_RVC_ANIM_HPP_ */
