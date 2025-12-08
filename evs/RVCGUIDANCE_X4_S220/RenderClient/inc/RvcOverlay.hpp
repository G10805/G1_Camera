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
 *  Author:             chethan TC-->ctc@visteon.com
 *  Compiler/Assembler:
 *  Target Hardware:
 *  Date:               06-03-2023
 *
 ******************************************************************************/
#ifndef __RVC_OVERLAY_H__
#define __RVC_OVERLAY_H__
/******************************************************************************
 *                                 System Includes                            *
 ******************************************************************************/
#include <GLES2/gl2.h>
#include <EGL/egl.h>
/******************************************************************************
 *                                 Project Includes                           *
 ******************************************************************************/
// #include "Infrastructure/Debug/inc/Tracing.hpp"
#include "Window.hpp"
#include "BaseRender.hpp"
#include "BaseShader.hpp"
/******************************************************************************
 *                                 Namespace Declarations                     *
 ******************************************************************************/
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>
#include <GLES3/gl3.h>
#include <GLES3/gl3ext.h>
#include <thread>
#include <sstream>
#include <fstream>
#include <string>
#include <string.h>
#include <EGL/egl.h>
#include <GLES/gl.h>
#include <gui/ISurfaceComposer.h>
#include <gui/Surface.h>
#include <gui/SurfaceComposerClient.h>

/******************************************************************************
 *                                 Macro Definitions                          *
 ******************************************************************************/
#define TOTAL_NO_OF_POINTS 120
#define TOTAL_NO_OF_STATIC_POINTS 30
#define TOTAL_CURVE_POINTS 120
#define RVC_ZONE_NONE 0
#define RVC_ZONE_RED 1
#define RVC_ZONE_YELLOW 2
#define RVC_ZONE_GREEN 3
#define TOTAL_TYRE_ANGLE_VAL 550
#define TOTAL_TYRE_ANGLE_VAL_W502 600
#define TOTAL_TYRE_ANGLE_VAL_W618 500
// enum RVCSTATE
//{
//	eRVCIDLE,
//	eRVCON,
//	eRVCOFF
// };
/******************************************************************************
 *                                 Enumeration Declaration                    *
 ******************************************************************************/
/******************************************************************************
 *                                 Type Declaration                           *
 ******************************************************************************/

/******************************************************************************
 *                                 Classes                                    *
 ******************************************************************************/
/**< Forward declaration */
// class RvcShaderBase;
class BaseRender;
class BaseShader;
/**
 * @class RvcOverLay
 * @brief
 * This class is responsible to create and draw the overlay vertex points.
 * singleton class.
 */
class RvcOverLay : public BaseRender
{
public:
  /**
   * @fn ~RvcOverLay
   * @brief
   *  Destructor
   */
  virtual ~RvcOverLay();
  /**
   * @fn getInstance
   * @brief
   *  This method returns an instance of RvcOverLay.
   * @return An instance of RvcOverLay
   */
  static RvcOverLay *getInstance();
  /**
   * @fn renderFrames
   * @brief
   * This method process to display the overlays.
   * @return None.
   */
  void renderFrames();

  GLfloat getRegionXPts(GLfloat regPts, bool isRight);
  /**
   * @fn setTyreAngle -- S220
   * @brief
   * This method set the Wheel angle based on steering angle.
   * None
   */
  void setTyreAngle(float tyreAng);
  /**
   * @fn setTyreAngle -- S237
   * @brief
   * This method set the Wheel angle based on steering angle.
   * None
   */
  void setTyreAngleS237(float tyreAng);
  /**
   * @fn setTyreAngle -- W502
   * @brief
   * This method set the Wheel angle based on steering angle.
   * None
   */
  void setTyreAngleW502(float tyreAng);
  /**
   * @fn setTyreAngle -- W618
   * @brief
   * This method set the Wheel angle based on steering angle.
   * None
   */
  void setTyreAngleW618(float tyreAng);
  /**
   * @fn setZoneDetectRange
   * @brief
   * This method to handle to display the overlay based on obstacle detect range.
   * None
   */
  void setZoneDetectRange(int16_t zoneRange);
  /**
   * @fn setRvcImageRot
   * @brief
   * This method to display the screen based on rotate type.
   * None
   */
  void setRvcImageRot(unsigned int imgRot);

  /**
   * @fn NotifyTimerBlink
   * @brief
   * This method notify to timer delay notification.
   * None
   */
  void NotifyTimerBlink();
  void setRearNoSensor(unsigned short rearNoSensor);

  void setRvcCalibration(unsigned short dataid, unsigned int calibdata);

  bool getOverlayShaderSts();
#if defined(__INTEGRITY)
  void clearShaderInitSts();
#endif
  static bool blinkTimerFlg;
  static unsigned int ZoneDetectRegion;

  std::string s1 = "x4";
  std::string s2 = "s2";
  void initconfigfile(int var);

  std::string line;
  int result;
  void deleteResourse();
  /**
   * @fn init
   * @brief
   * This method creates the shader object and initialize the GL window.
   * None
   */
  void init();
  /**
   * @fn initOverlayWindow
   * @brief
   * This method Initilaize the EGL window properties..
   * None
   */
  void initOverlayWindow();
protected:
private:
  /**
   * @fn Default Constructor
   * @brief
   *  The user of this class is intended to construct in the either of
   *  the ways stated above in this file.
   */
  RvcOverLay();
  /**
   * @fn Copy Constructor
   * @brief
   *  The user of this class is intended to construct in the either of
   *  the ways stated above in this file.
   */
  RvcOverLay(const RvcOverLay &);
  /**
   * @fn Assignment operator
   * @brief
   *  The user of this class should not use assignment operator.
   */
  RvcOverLay &operator=(const RvcOverLay &);
  

  void initOverlayProperties();
  /**
   * @fn initOverlayVrtxPts
   * @brief
   * This method creates the default vertex points.
   * None
   */
  //  void initOverlayVrtxPts();
  void initStaticOverlayVrtxPts();
  
  void initS220StaticOverlayVrtxPts();
  
  void initStaticRegionPts();
  
  void setS220StaticOverlayVrtxPts();
  
  /**
   * @fn CreateVertexForTyreAngle
   * @brief
   * This method Create the radius basen on Wheel angle.
   * None
   */
  void initDynamicOverlayVrtxPts();
  void initDynamicRegionPts();
  

  void CreateVertexForTyreAngle();

  /**
   * @fn setStaticOverlayVrtxPts
   * @brief
   * This method to set the static overlay vertex points.
   * None
   */
  void setStaticOverlayVrtxPts();
  /**
   * @fn setDynamicOverlayVrtxPts
   * @brief
   * This method to set the Dynamic overlay vertex points.
   * None
   */
  void setDynamicOverlayVrtxPts();
  void DispGreenExtOverlayVrtxPts();
  void DispGreenOverlayVrtxPts();
  void DispRedYellowOverlayVrtxPts();
  /**
   * @fn DrawVertexPoints
   * @brief
   * This method to set the overlay vertex points properties color and points count.
   * None
   */
  void DrawVertexPoints(GLfloat vertxRight[][3], GLfloat vertxLeft[][3], unsigned int Rightpts, unsigned int Leftpts, float *overlayColour);
  void DrawCenterVertexBar(GLfloat vertxCenter[][3], unsigned int Vtxpts, float *overlayColour);
  /**
   * @fn convertTriangleFormat
   * @brief
   * This methos used to converted the vertex lint points into triangle format.
   * None
   */
  unsigned int convertTriangleFormat(GLfloat srcCurvePoint[][3], GLfloat destCurvePoint[][3], unsigned int size, bool isEdgeEnable, bool isRightOverlay, GLfloat EdgeHeight, GLfloat EdgeLength,GLfloat TriWidth, bool isFarview);
  /**
   * @fn initShaderUniforms
   * @brief
   * This method to set the shader uniform properties.
   * None
   */
  void initShaderUniforms(GLuint programObject, bool isDynamic = false);
  /**
   * @fn generateViewMatrix
   * @brief
   * This method to set the projection view matrix.
   * None
   */
  void generateViewMatrix(void);

  /**
   * @fn initZoneBlinkTimer
   * @brief
   *  This method initializes Zone Blink Timer.
   * @param None
   */
  void initZoneBlinkTimer();
  void updateBlinkFlagStatus();
  void startBlinkTimerCnt(unsigned int blinkCnt);
  void stopBlinkTimerCnt();

  void initRvcCalibrationS220();
  void initRvcCalibrationS237();
  void initRvcCalibrationW502();
  void initRvcCalibrationW618();
  void createCenterBar(GLfloat srcLeftPoint[][3], GLfloat srcRightPoint[][3], GLfloat destCenterPoint[][3], int lSz, int rSz, bool isBlink);
  // Shader object properties.
  GLuint mStaticOverlayPrgObject;
  GLuint mDynamicOverlayPrgObject;
  GLuint gvPositionHandle;
  GLuint gvColorHandle;
  BaseShader *rvcShaderBase;

  static bool isDisplay;
  static RvcOverLay *pRvcOverLayInstance;

  bool isShaderInit;
  bool timerCntEnableFlg;
  unsigned int timerCnt;

  // UiApp Datas.
  GLfloat fTyreAngle;
  unsigned int mSensorZoneRange;
  unsigned int mImageRot;
  unsigned int mOverlayeType;
  unsigned short mRearNoSensor;
  GLfloat mRedRegionPts;
  GLfloat mYellowRegionPts;
  GLfloat mGreenRegionPts;
  GLfloat mGreenLeftExtPts;
  GLfloat mGreenRightExtPts;
  GLfloat mGreenRightRegionPts=5.0f;
  GLfloat mGreenLeftRegionPts=5.0f;

  GLfloat mSRedRegionPts=0.9f;
  GLfloat mSYellowRegionRPts=2.0f;
  GLfloat mSYellowRegionLPts=2.1f;
  GLfloat mSGreenRegionPts=4.3f;
 
  bool mIsDispRedZone;
  bool mIsDispYellowZone;
  bool mIsDispGreenZone;
  unsigned short dispPattern;
  GLfloat mleftOffset;
  bool enableDispMode;
  unsigned short mZone;
  unsigned int mZoneRange;
  unsigned int mBlinkTimerCnt;

  float rightOverlayFixoffset;
  float leftOverlayFixoffset;
  //
  GLint colour_uniform;

  // Overlay configration properties.
  GLfloat mCurvepts_Right[(int)TOTAL_NO_OF_STATIC_POINTS][3];
  GLfloat mCurvepts_Left[(int)TOTAL_NO_OF_STATIC_POINTS][3];

  GLfloat mCurveTriange_StaticRight[(int)TOTAL_NO_OF_STATIC_POINTS * 6][3];
  GLfloat mCurveTriange_StaticLeft[(int)TOTAL_NO_OF_STATIC_POINTS * 6][3];

  GLfloat mCurvepts_DynRight[(int)TOTAL_CURVE_POINTS * 10][3];
  GLfloat mCurvepts_DynLeft[(int)TOTAL_CURVE_POINTS * 10][3];

  GLfloat mCurvepts_RedRight[TOTAL_CURVE_POINTS][3];
  GLfloat mCurvepts_RedLeft[TOTAL_CURVE_POINTS][3];
  GLfloat mCurvepts_YellowRight[TOTAL_CURVE_POINTS * 2][3];
  GLfloat mCurvepts_YellowLeft[TOTAL_CURVE_POINTS * 2][3];
  GLfloat mCurvepts_GreenRight[TOTAL_CURVE_POINTS * 3][3];
  GLfloat mCurvepts_GreenLeft[TOTAL_CURVE_POINTS * 3][3];
  GLfloat mCurvepts_GreenRightExtPts[TOTAL_CURVE_POINTS * 3][3];
  GLfloat mCurvepts_GreenLeftExtPts[TOTAL_CURVE_POINTS * 3][3];

  GLfloat mCurveTriange_RedRight[TOTAL_CURVE_POINTS * 6][3];
  GLfloat mCurveTriange_RedLeft[TOTAL_CURVE_POINTS * 6][3];
  GLfloat mCurveTriange_YellowRight[TOTAL_CURVE_POINTS * 6][3];
  GLfloat mCurveTriange_YellowLeft[TOTAL_CURVE_POINTS * 6][3];
  GLfloat mCurveTriange_GreenRight[TOTAL_CURVE_POINTS * 6][3];
  GLfloat mCurveTriange_GreenLeft[TOTAL_CURVE_POINTS * 6][3];
  GLfloat mCurveTriange_GreenRightExtPts[TOTAL_CURVE_POINTS * 3 * 6][3];
  GLfloat mCurveTriange_GreenLeftExtPts[TOTAL_CURVE_POINTS * 3 * 6][3];
  
    
 GLfloat mCurvepts_SRight[(int)TOTAL_CURVE_POINTS * 10][3];
  GLfloat mCurvepts_SLeft[(int)TOTAL_CURVE_POINTS * 10][3];

  GLfloat mCurvepts_SRedRight[TOTAL_CURVE_POINTS][3];
  GLfloat mCurvepts_SRedLeft[TOTAL_CURVE_POINTS][3];
  GLfloat mCurvepts_SYellowRight[TOTAL_CURVE_POINTS * 2][3];
  GLfloat mCurvepts_SYellowLeft[TOTAL_CURVE_POINTS * 2][3];
  GLfloat mCurvepts_SGreenRight[TOTAL_CURVE_POINTS * 3][3];
  GLfloat mCurvepts_SGreenLeft[TOTAL_CURVE_POINTS * 3][3];
  GLfloat mCurvepts_SGreenRightExtPts[TOTAL_CURVE_POINTS * 3][3];
  GLfloat mCurvepts_SGreenLeftExtPts[TOTAL_CURVE_POINTS * 3][3];

  GLfloat mCurveTriange_SRedRight[TOTAL_CURVE_POINTS * 6][3];
  GLfloat mCurveTriange_SRedLeft[TOTAL_CURVE_POINTS * 6][3];
  GLfloat mCurveTriange_SYellowRight[TOTAL_CURVE_POINTS * 6][3];
  GLfloat mCurveTriange_SYellowLeft[TOTAL_CURVE_POINTS * 6][3];
  GLfloat mCurveTriange_SGreenRight[TOTAL_CURVE_POINTS * 6][3];
  GLfloat mCurveTriange_SGreenLeft[TOTAL_CURVE_POINTS * 6][3];
  GLfloat mCurveTriange_SGreenRightExtPts[TOTAL_CURVE_POINTS * 3 * 6][3];
  GLfloat mCurveTriange_SGreenLeftExtPts[TOTAL_CURVE_POINTS * 3 * 6][3];

  GLfloat mCurveCenter_SRed[6][3];
  GLfloat mCurveCenter_Red[6][3];
  GLfloat mCurveCenter_Yellow[6][3];
  GLfloat mCurveCenter_Green[6][3];

  GLfloat mViewMatrix[4][4];

  unsigned int mRedRtpts;
  unsigned int mRedLtpts;
  unsigned int mYellowRtpts;
  unsigned int mYellowLtpts;
  unsigned int mGreenRtpts;
  unsigned int mGreenLtpts;
  unsigned int mGreenRtExtpts;
  unsigned int mGreenLtExtpts;

  unsigned int mStRpts;
  unsigned int mStLpts;
  unsigned int mStaticpts;
  unsigned int mDynamicRpts;
  unsigned int mDynamicLpts;
  
   unsigned int mSRedRtpts;
  unsigned int mSRedLtpts;
  unsigned int mSYellowRtpts;
  unsigned int mSYellowLtpts;
  unsigned int mSGreenRtpts;
  unsigned int mSGreenLtpts;
  unsigned int mSGreenRtExtpts;
  unsigned int mSGreenLtExtpts;

  unsigned int mStaticRpts;
 unsigned int	mStaticLpts;
  
  GLfloat rightRadius;
  GLfloat leftRadius;
  GLfloat offsetright;
  GLfloat offsetleft;

  GLfloat TriWidth;
  GLfloat EdgeHeightZ;
  GLfloat EdgeLength;

  float right_radius;
  float left_radius;
  float xoffsetLeft;
  float xoffsetRight;

  // START - Calibration Parameters.
  bool bl_calibration_Enabled;
  GLfloat mNormalRedRegionPts;
  GLfloat mNormalYellowRegionPts;
  GLfloat mNormalGreenRegionPts;
  GLfloat mWideRedRegionPts;
  GLfloat mWideYellowRegionPts;
  GLfloat mWideGreenRegionPts;

  GLfloat RIGHT_CURVE_START_POS_X;
  GLfloat LEFT_CURVE_START_POS_X;
  GLfloat WHEELBASE;
  GLfloat VEHICLE_WIDTH;
  GLfloat REAR_OVERHANG;
  GLfloat CAMERA_HEIGHT;
  GLfloat CAMERA_FAR_VIEW;
  GLuint GL_VIEWPORT_X;
  GLuint GL_VIEWPORT_Y;
  GLfloat NEAR;
  //GLfloat FAR;
  unsigned int GL_VIEWPORT_WIDTH = 1530;
  unsigned int GL_VIEWPORT_HEIGHT = 720;

  float staticOverlay;
  float RedRegionLength;
  float YellowRegionLength;
  float GreenRegionLength;

  GLfloat mRedRegFixPts;
  GLfloat mYellowRegFixPts;
  GLfloat mGreenRegFixPts;

  unsigned int RedZoneLen, RedZoneArea;
  unsigned int YellowZoneLen, YellowZoneArea;
  unsigned int GreenZoneLen, GreenZoneArea;

  unsigned int RedBlkTimer;
  unsigned int YellowBlkTimer;
  unsigned int GreenBlkTimer;

  GLfloat xoffsetOuter;
  GLfloat xoffsetInner;
  GLfloat xoffsetOuterCali;
  GLfloat xoffsetInnerCali;
  GLfloat wideView;
  GLfloat offsetView;
  GLfloat centerEdge;
  bool isDisableOverlay;

// Parameters for Dynamic Guidelines
  int shiftFactor = 0;
  int totalTyreAngVal;
  float dynamicShift;
  float innerdynamicShift;
  float outerdynamicShift;
  float innerCurveFixoffset;
  float outerCurveFixoffset;
  float fVal;
  bool leftFarView;
  bool rightFarView;
  float mGreenDynExtPts;
  float greenRightExtL;
  float greenLeftExtL;
  float greenRightExtR;
  float greenLeftExtR;
  float centerVtxPts;
  float innerDSFactorL;
  float outerDSFactorL;
  float innerDSFactorR;
  float outerDSFactorR;
  float outerXoffsetCalibL;
  float innerXoffsetCalibL;
  float innerXoffsetCalibR;
  float outerXoffsetCalibR;
  float innerCurveCalibL;
  float outerCurveCalibL;
  float innerCurveCalibR;
  float outerCurveCalibR;
  float triWidthFactorL;
  float triWidthFactorR;
  float edgeHeightRed;
  float edgeHeightYellow;
  int variant = 0;

  void setDynamicOffsetView();
  void setStaticOffsetView();
  // End - Calibration Parameters.
};

#endif //__RVC_OVERLAY_H__
