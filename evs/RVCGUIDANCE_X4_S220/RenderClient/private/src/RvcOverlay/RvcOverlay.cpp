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
 *  Date:               06-03-2023
 *
 ******************************************************************************/

#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <iostream>
#include <GLES2/gl2.h>
#include <EGL/egl.h>
#include <sstream>
#include <fstream>
#include <string>
#include <string.h>
#include "RvcTypes.hpp"
#include "RvcOverlay.hpp"
#include "RvcConfig.hpp"
#include "SystemRVCAnim.hpp"

using namespace std;

#define NEAR CAMERA_HEIGHT
#define FAR CAMERA_FAR_VIEW
#define CAMERA_ASPECT_RATIO (CAMERA_VERTICAL_FIED_OF_VIEW / CAMERA_HORIZONTAL_FIED_OF_VIEW)
#define TOTAL_NO_OF_POINTS_INNER (int)((float)MAX_SWEEP_ANGLE_INNER / CURVE_RESOLUTION) + 1
#define TOTAL_NO_OF_POINTS_OUTER (int)((float)MAX_SWEEP_ANGLE_OUTER / CURVE_RESOLUTION) + 1
#define DEGREES_TO_RADIANS(degrees) ((M_PI * degrees) / 180)
#define RVC_OVERLAY_STATIC 0
#define RVC_OVERLAY_DYNAMIC 1

bool RvcOverLay::blinkTimerFlg = false;
unsigned int RvcOverLay::ZoneDetectRegion = RVC_ZONE_NONE;
RvcOverLay *RvcOverLay::pRvcOverLayInstance = NULL;
bool FVC_Enabled_R = false;
bool FVC_Enabled_L = false;
bool FVC = false;

/**
 * @fn getInstance
 * @brief
 *  This method returns an instance of RvcOverLay.
 * @return An instance of RvcOverLay
 */
RvcOverLay *RvcOverLay::getInstance()
{
	if (NULL == pRvcOverLayInstance)
	{
		pRvcOverLayInstance = new RvcOverLay;
	}
	return pRvcOverLayInstance;
}

/**
 * \fn Copy Constructor
 * \brief
 *  The user of this class is intended to construct in the either of
 *  the ways stated above in this file.
 */
RvcOverLay::RvcOverLay(const RvcOverLay &)
{
}

/**
 * \fn RvcOverLay operator
 * \brief
 *  The user of this class should not use assignment operator.
 */
RvcOverLay &RvcOverLay::operator=(const RvcOverLay &)
{
	RvcOverLay *pRvcOverLayInstance = NULL;
	return *pRvcOverLayInstance;
}
/**
 * \fn ~RvcOverLay
 * \brief
 *  Destructor
 */
RvcOverLay::~RvcOverLay()
{
}

/**
 * \fn Default Constructor
 * \brief
 *  The user of this class is intended to construct in the either of
 *  the ways stated above in this file.
 */
RvcOverLay::RvcOverLay()
{
	isShaderInit = false;
	fTyreAngle = 0.0;

	bl_calibration_Enabled = false;
	mNormalRedRegionPts = 0.37f;
	mNormalYellowRegionPts = 0.85f;
	mNormalGreenRegionPts = 1.6f;
	mWideRedRegionPts = 0.42f;
	mWideYellowRegionPts = 0.92f;
	mWideGreenRegionPts = 1.80f;

	mRearNoSensor = 2;
	mRedRegionPts = 0.45f;
	mYellowRegionPts = 1.03f;
	mGreenRegionPts = 1.60f;

	mGreenRightExtPts = 5.0f;
	mGreenLeftExtPts = 5.0f;

	TriWidth = 0.03;	// old value 0.03
	EdgeHeightZ = 0.06; // old value 0.06  // TriWidth+0.01;
	EdgeLength = 0.10;

	mIsDispRedZone = true;
	mIsDispYellowZone = true;
	mIsDispGreenZone = true;

	dispPattern = 0;
	mleftOffset = 0.0;
	xoffsetOuter = 1.0;
	xoffsetInner = 1.0;
	enableDispMode = false;
	//	mOverlayeType = RVC_OVERLAY_STATIC;
	mOverlayeType = RVC_OVERLAY_DYNAMIC;
	ZoneDetectRegion = RVC_ZONE_NONE;

	mZone = RVC_ZONE_NONE;
	mZoneRange = 300;
	
	RIGHT_CURVE_START_POS_X = 1.11f; // 1.1- normal
	LEFT_CURVE_START_POS_X = -1.15f;
	rightOverlayFixoffset = 0.05; // old value 0.05 // (0.35/5) >> 1.35, Max Z pts:5
	leftOverlayFixoffset = 0.03;  // old value 0.03
	isDisableOverlay = false;
	initRvcCalibrationS220();
	// eCurrentRvcState = eRVC_IDLE;
	timerCntEnableFlg = false;
	timerCnt = 0;
	//  init();
	ALOGD("rvcoverlay default constructor");
}

void RvcOverLay::initconfigfile(int var)
{
	ALOGD("RVCGuidance initconfigfile");

	string s1;
	string s2("x4");

	fstream config_file;
	config_file.open("/mnt/vendor/configrvc.txt", ios::in);
	if (config_file.is_open())
	{

		getline(config_file, s1);
		cout << s1 << endl;
		result = s1.compare(s2);
		ALOGD("RVCGuidance Result of initconfigfile %d= ", result);
	}
	variant = var;
}

/**
 * \fn init
 * \brief
 *  Initialzie the overlays.
 */
void RvcOverLay::init()
{

	ALOGD("RVCGuidance RvcOverLay::init overlay  data");
	rvcShaderBase = new (std::nothrow) BaseShader((GLchar *)vertex_shader_str, (GLchar *)fragment_shader_str);
	if (NULL != rvcShaderBase)
	{
		mStaticOverlayPrgObject = rvcShaderBase->initShader();
		gvPositionHandle = glGetAttribLocation(mStaticOverlayPrgObject, "vPosition");
		gvColorHandle = glGetAttribLocation(mStaticOverlayPrgObject, "colour");
		bRVCOverlayWindowActive = true;
		ALOGD("RVCGuidance initShader function called");
	}
}

void RvcOverLay::initOverlayProperties()
{
	ALOGD(" RVCGuidance RvcOverLay::initOverlayProperties");

	if(variant == VAR_S220 || variant == VAR_S240){//S220
            initRvcCalibrationS220();
        } else if(variant == VAR_W502_RVC){//W502 RVC
	    initRvcCalibrationW502();
	    FVC=false;
	} else if(variant == VAR_S237){//S237
	    initRvcCalibrationS237();
	} else if(variant == VAR_W502_FVC){//W502 FVC
            initRvcCalibrationW502();
            FVC=true;
	} else if(variant == VAR_W618){//W618
            initRvcCalibrationW618();
    } else {
            initRvcCalibrationS220();
    }

	if (result == 1)
	{

		initStaticOverlayVrtxPts();
	}
	ALOGD(" RVCGuidance result %d", result);
	// setZoneDetectRange(mZoneRange);
	initDynamicOverlayVrtxPts();
  initS220StaticOverlayVrtxPts();
}

/**
 * @fn initOverlayWindow
 * @brief
 * This method Initilaize the EGL window properties..
 * None
 */
void RvcOverLay::initOverlayWindow()
{

	/* clear the screen and the depth buffer */
	// glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	/* enable blending and smoothing for anti-aliasing guideline and distance marker */

	glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
	glEnable(GL_BLEND);
	glEnable(GL_TEXTURE_2D);
	glEnable(GL_LINE_SMOOTH);
  glEnable(GL_MULTISAMPLE);
	glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
	/* generate view matrix for perspective projection */
	generateViewMatrix();
	ALOGD("RVCGuidance generateViewMatrix func and initOverlayWindow blend called");
}

void RvcOverLay::initStaticOverlayVrtxPts()
{
	//	TRC_DBG( RvcAppOverlayPts, "RvcOverLay::initOverlayVrtxPts is Entered");
	int i;
	float line_point;

	line_point = 0.00f;

	mStRpts = 0;
	mStLpts = 0;
	mStaticpts = 0;

	memset(mCurvepts_Right, 0, sizeof(mCurvepts_Right));
	memset(mCurvepts_Left, 0, sizeof(mCurvepts_Left));

	memset(mCurveTriange_StaticRight, 0, sizeof(mCurveTriange_StaticRight));
	memset(mCurveTriange_StaticLeft, 0, sizeof(mCurveTriange_StaticLeft));

	/* calculate vertexes points for the curve points */
	for (i = 0; i < TOTAL_NO_OF_STATIC_POINTS; i++)
	{
		mCurvepts_Right[i][2] = line_point;
		mCurvepts_Right[i][0] = RIGHT_CURVE_START_POS_X + (rightOverlayFixoffset * mCurvepts_Right[i][2]);

		mCurvepts_Left[i][2] = line_point;
		mCurvepts_Left[i][0] = LEFT_CURVE_START_POS_X - (leftOverlayFixoffset * mCurvepts_Left[i][2]);

		// Set the next vertex point z Co-ordinates.
		if (line_point <= staticOverlay)
		{
			mStaticpts++;
			line_point += LINE_RESOLUTION_STAT;
		}
	}
	// Set static overlay vertex points.
	mStRpts = convertTriangleFormat(mCurvepts_Right, mCurveTriange_StaticRight, mStaticpts, false, true,0.0,0.0,0.035,false);
	mStLpts = convertTriangleFormat(mCurvepts_Left, mCurveTriange_StaticLeft, mStaticpts, false, false,0.0,0.0,0.035,false);

	ALOGD("RVCGuidance called x4 static vertics");
}
void RvcOverLay::initS220StaticOverlayVrtxPts()
{
  memset(mCurvepts_SRight, 0, sizeof(mCurvepts_SRight));
	memset(mCurvepts_SLeft, 0, sizeof(mCurvepts_SRight));

	memset(mCurvepts_SRedRight, 0, sizeof(mCurvepts_SRedRight));
	memset(mCurvepts_SRedLeft, 0, sizeof(mCurvepts_SRedLeft));
	memset(mCurvepts_SYellowRight, 0, sizeof(mCurvepts_SYellowRight));
	memset(mCurvepts_SYellowLeft, 0, sizeof(mCurvepts_SYellowLeft));
	memset(mCurvepts_SGreenRight, 0, sizeof(mCurvepts_SGreenRight));
	memset(mCurvepts_SGreenLeft, 0, sizeof(mCurvepts_SGreenLeft));
	memset(mCurvepts_SGreenRightExtPts, 0, sizeof(mCurvepts_SGreenRightExtPts));
	memset(mCurvepts_SGreenLeftExtPts, 0, sizeof(mCurvepts_SGreenLeftExtPts));

	memset(mCurveTriange_SRedRight, 0, sizeof(mCurveTriange_SRedRight));
	memset(mCurveTriange_SRedLeft, 0, sizeof(mCurveTriange_SRedLeft));
	memset(mCurveTriange_SYellowRight, 0, sizeof(mCurveTriange_SYellowRight));
	memset(mCurveTriange_SYellowLeft, 0, sizeof(mCurveTriange_SYellowLeft));
	memset(mCurveTriange_SGreenRight, 0, sizeof(mCurveTriange_SGreenRight));
	memset(mCurveTriange_SGreenLeft, 0, sizeof(mCurveTriange_SGreenLeft));
	memset(mCurveTriange_SGreenRightExtPts, 0, sizeof(mCurveTriange_SGreenRightExtPts));
	memset(mCurveTriange_SGreenLeftExtPts, 0, sizeof(mCurveTriange_SGreenLeftExtPts));

	memset(mCurveCenter_SRed, 0, sizeof(mCurveCenter_SRed));

  mStaticRpts = 0;
	mStaticLpts = 0;
	mSRedRtpts = 0;
	mSRedLtpts = 0;
	mSYellowRtpts = 0;
	mSYellowLtpts = 0;
	mSGreenRtpts = 0;
	mSGreenLtpts = 0;
	mSGreenRtExtpts = 0;
	mSGreenLtExtpts = 0;
	float line_point = 0.0;
	int i = 0;

  for (i = 0; i < TOTAL_CURVE_POINTS; i++)
		{
			mCurvepts_SRight[i][2] = line_point;
			mCurvepts_SRight[i][0] = RIGHT_CURVE_START_POS_X + (rightOverlayFixoffset * mCurvepts_SRight[i][2]);

			mCurvepts_SLeft[i][2] = line_point;
			mCurvepts_SLeft[i][0] = LEFT_CURVE_START_POS_X - (leftOverlayFixoffset * mCurvepts_SLeft[i][2]);
			if (line_point <= staticOverlay)
			{
				mStaticRpts++;
				mStaticLpts++;
				line_point += LINE_RESOLUTION;
			}
		}
   	initStaticRegionPts();
	
}
void RvcOverLay::initStaticRegionPts()
{
	int i = 0, j = 1, k = 1, l = 0, m = 1;
	int x = 0, y = 1, z = 1, v = 0, u = 1;
	unsigned int mRRpts = 0;
	unsigned int mRLpts = 0;
	unsigned int mYRpts = 0;
	unsigned int mGRpts = 0;
	unsigned int mGLExtpts = 0;

	bool redRFlg = false;
	bool redLFlg = false;
	bool yellowRFlg = false;
	bool yellowLFlg = false;
	bool greenRFlg = false;
	bool greenLFlg = false;
	bool greenRExtFlg = false;
	bool greenLExtFlg = false;

	for (i = 0; i < TOTAL_CURVE_POINTS; i++)
	{
		if ((mCurvepts_SRight[i][2] < mSRedRegionPts) && (false == redRFlg))
		{
			mCurvepts_SRedRight[l][0] = mCurvepts_SRight[i][0];
			mCurvepts_SRedRight[l][2] = mCurvepts_SRight[i][2];
			mRRpts++;
			l++;
  
		}
		else if (false == redRFlg)
		{
			redRFlg = true;
			
			mCurvepts_SRedRight[l][0] = mCurvepts_SRight[i][0];
			mCurvepts_SRedRight[l][2] = mCurvepts_SRight[i][2];  
			mCurvepts_SYellowRight[0][0] = mCurvepts_SRedRight[l][0];
			mCurvepts_SYellowRight[0][2] = mCurvepts_SRedRight[l][2];
			mRLpts++;
      
		}

		if (true == redRFlg && mCurvepts_SRight[i][2] < mSYellowRegionRPts && false == yellowRFlg)
		{
			mCurvepts_SYellowRight[j][0] = mCurvepts_SRight[i][0];
			mCurvepts_SYellowRight[j][2] = mCurvepts_SRight[i][2];
			mYRpts++;
			j++;
       
		}
		else if (true == redRFlg && false == yellowRFlg)
		{
			yellowRFlg = true;
		
			mCurvepts_SYellowRight[j][0] =  mCurvepts_SRight[i][0];
			mCurvepts_SYellowRight[j][2] = mCurvepts_SRight[i][2];  
			mCurvepts_SGreenRight[0][0] = mCurvepts_SYellowRight[j][0];
			mCurvepts_SGreenRight[0][2] = mCurvepts_SYellowRight[j][2];
			mYRpts++;
      
		}

		if (true == redRFlg && true == yellowRFlg && (mCurvepts_SRight[i][2] < /*mGreenRegionPts*/ mSGreenRegionPts) && false == greenRFlg)
		{
			mCurvepts_SGreenRight[k][0] = mCurvepts_SRight[i][0];
			mCurvepts_SGreenRight[k][2] = mCurvepts_SRight[i][2];
			mGRpts++;
			k++;
       
		}
		else if (true == redRFlg && true == yellowRFlg && false == greenRFlg)
		{
			greenRFlg = true;
		
			mCurvepts_SGreenRight[k][0] = mCurvepts_SRight[i][0];
			mCurvepts_SGreenRight[k][2] = mCurvepts_SRight[i][2];
		  mCurvepts_SGreenRightExtPts[0][0] = mCurvepts_SGreenRight[k][0];
			mCurvepts_SGreenRightExtPts[0][2] = mCurvepts_SGreenRight[k][2];
			mGRpts++;
      
		}


	}

	for (x = 0; x < TOTAL_CURVE_POINTS; x++)
	{
		if (mCurvepts_SLeft[x][2] < mSRedRegionPts && false == redLFlg)
		{
			mCurvepts_SRedLeft[v][0] = mCurvepts_SLeft[x][0];
			mCurvepts_SRedLeft[v][2] = mCurvepts_SLeft[x][2];
			mRLpts++;
			v++;
      
		}
		else if (false == redLFlg)
		{
			redLFlg = true;
			mCurvepts_SRedLeft[v][0] = mCurvepts_SLeft[x][0];
			mCurvepts_SRedLeft[v][2] = mCurvepts_SLeft[x][2];
			mCurvepts_SYellowLeft[0][0] = mCurvepts_SRedLeft[v][0];;
			mCurvepts_SYellowLeft[0][2] = mCurvepts_SRedLeft[v][2];
			mRLpts++;
       
		}

		if (true == redLFlg && mCurvepts_SLeft[x][2] < mSYellowRegionLPts && false == yellowLFlg)
		{
			mCurvepts_SYellowLeft[y][0] = mCurvepts_SLeft[x][0];
			mCurvepts_SYellowLeft[y][2] = mCurvepts_SLeft[x][2];
			mYRpts++;
			y++;
      
		}
		else if (true == redLFlg && false == yellowLFlg)
		{
			yellowLFlg = true;
			mCurvepts_SYellowLeft[y][0] = mCurvepts_SLeft[x][0];
			mCurvepts_SYellowLeft[y][2] =mCurvepts_SLeft[x][2];
			mCurvepts_SGreenLeft[0][0] = mCurvepts_SYellowLeft[y][0];
			mCurvepts_SGreenLeft[0][2] = mCurvepts_SYellowLeft[y][2];
			mYRpts++;
      
		}

		if ((true == redLFlg) && (true == yellowLFlg) && (mCurvepts_SLeft[x][2] < /*mGreenRegionPts*/mSGreenRegionPts) && (false == greenLFlg) && (0 != mCurvepts_SLeft[x][2]))
		{
			mCurvepts_SGreenLeft[z][0] = mCurvepts_SLeft[x][0];
			mCurvepts_SGreenLeft[z][2] = mCurvepts_SLeft[x][2];
			mGRpts++;
			z++;
       
		}
		else if (true == redLFlg && true == yellowLFlg && false == greenLFlg && 0 != mCurvepts_SLeft[x][2])
		{
			greenLFlg = true;
			mCurvepts_SGreenLeft[z][0] = mCurvepts_SLeft[x][0];
			mCurvepts_SGreenLeft[z][2] = mCurvepts_SLeft[x][2];
			mCurvepts_SGreenLeftExtPts[0][0] = mCurvepts_SGreenLeft[z][0];
			mCurvepts_SGreenLeftExtPts[0][2] = mCurvepts_SGreenLeft[z][2];
			mGRpts++;
     
		}
   
	}
	mSRedRtpts = convertTriangleFormat(mCurvepts_SRedRight, mCurveTriange_SRedRight, l + 1, true, true,edgeHeightRed,0.025,TriWidth,false);
	mSRedLtpts = convertTriangleFormat(mCurvepts_SRedLeft, mCurveTriange_SRedLeft, v + 1, true, false,edgeHeightRed,0.025,TriWidth,false);
	mSYellowRtpts = convertTriangleFormat(mCurvepts_SYellowRight, mCurveTriange_SYellowRight, j + 1, true, true,edgeHeightYellow,0.25,TriWidth,false);
	mSYellowLtpts = convertTriangleFormat(mCurvepts_SYellowLeft, mCurveTriange_SYellowLeft, y + 1, true, false,edgeHeightYellow,0.25,TriWidth,false);
	mSGreenRtpts = convertTriangleFormat(mCurvepts_SGreenRight, mCurveTriange_SGreenRight, k + 1, false, true,0.0,0.0,TriWidth,false); 
	mSGreenLtpts = convertTriangleFormat(mCurvepts_SGreenLeft, mCurveTriange_SGreenLeft, z + 1, false, false,0.0,0.0,TriWidth,false); 
 	createCenterBar(mCurveTriange_SRedLeft, mCurveTriange_SRedRight, mCurveCenter_SRed, mSRedLtpts, mSRedRtpts, true);
 
	
}
void RvcOverLay::initDynamicOverlayVrtxPts()
{
	memset(mCurvepts_DynRight, 0, sizeof(mCurvepts_DynRight));
	memset(mCurvepts_DynLeft, 0, sizeof(mCurvepts_DynLeft));

	memset(mCurvepts_RedRight, 0, sizeof(mCurvepts_RedRight));
	memset(mCurvepts_RedLeft, 0, sizeof(mCurvepts_RedLeft));
	memset(mCurvepts_YellowRight, 0, sizeof(mCurvepts_YellowRight));
	memset(mCurvepts_YellowLeft, 0, sizeof(mCurvepts_YellowLeft));
	memset(mCurvepts_GreenRight, 0, sizeof(mCurvepts_GreenRight));
	memset(mCurvepts_GreenLeft, 0, sizeof(mCurvepts_GreenLeft));
	memset(mCurvepts_GreenRightExtPts, 0, sizeof(mCurvepts_GreenRightExtPts));
	memset(mCurvepts_GreenLeftExtPts, 0, sizeof(mCurvepts_GreenLeftExtPts));

	memset(mCurveTriange_RedRight, 0, sizeof(mCurveTriange_RedRight));
	memset(mCurveTriange_RedLeft, 0, sizeof(mCurveTriange_RedLeft));
	memset(mCurveTriange_YellowRight, 0, sizeof(mCurveTriange_YellowRight));
	memset(mCurveTriange_YellowLeft, 0, sizeof(mCurveTriange_YellowLeft));
	memset(mCurveTriange_GreenRight, 0, sizeof(mCurveTriange_GreenRight));
	memset(mCurveTriange_GreenLeft, 0, sizeof(mCurveTriange_GreenLeft));
	memset(mCurveTriange_GreenRightExtPts, 0, sizeof(mCurveTriange_GreenRightExtPts));
	memset(mCurveTriange_GreenLeftExtPts, 0, sizeof(mCurveTriange_GreenLeftExtPts));

	memset(mCurveCenter_Red, 0, sizeof(mCurveCenter_Red));
	memset(mCurveCenter_Yellow, 0, sizeof(mCurveCenter_Yellow));
	memset(mCurveCenter_Green, 0, sizeof(mCurveCenter_Green));

	mDynamicRpts = 0;
	mDynamicLpts = 0;
	mRedRtpts = 0;
	mRedLtpts = 0;
	mYellowRtpts = 0;
	mYellowLtpts = 0;
	mGreenRtpts = 0;
	mGreenLtpts = 0;
	mGreenRtExtpts = 0;
	mGreenLtExtpts = 0;

	int i = 0;
	float sweep_angle;
	float angle_in_radians;
	float cosine;
	float sine;
	float overhang_adj;

	right_radius = 0.0;
	left_radius = 0.0;
	xoffsetLeft = 0.0;
	xoffsetRight = 0.0;
	
	if(variant == VAR_W502_FVC || variant == VAR_W502_RVC){
	    totalTyreAngVal = TOTAL_TYRE_ANGLE_VAL_W502;
	} else if(variant == VAR_W618){
		totalTyreAngVal = TOTAL_TYRE_ANGLE_VAL_W618;
	} else {
	    totalTyreAngVal = TOTAL_TYRE_ANGLE_VAL;
	}

	//Dynamic Guidelines Shift -- Change in Start Postion
	if(shiftFactor > totalTyreAngVal){ //  left side
	    if(variant == VAR_W502_FVC){
                    innerdynamicShift = -(shiftFactor-totalTyreAngVal) * innerDSFactorL;
                    outerdynamicShift = -(shiftFactor-totalTyreAngVal) * outerDSFactorL;
                    if(shiftFactor > 1160){
                        leftFarView = false;
                        rightFarView = true;
                        fVal = triWidthFactorL;
                    } else {
                        leftFarView = false;
                        rightFarView = false;
                    } 
	    } else if(variant == VAR_W502_RVC){
		    dynamicShift = ((shiftFactor-totalTyreAngVal)*2) / 100;
		    dynamicShift = -((float)(dynamicShift/100));
		    innerdynamicShift = dynamicShift * innerDSFactorL;
		    outerdynamicShift = dynamicShift * outerDSFactorL;
		    fVal = triWidthFactorL;
		    leftFarView = false;
                    rightFarView = false;
	    } else if(variant == VAR_W618) {
		    dynamicShift = ((shiftFactor-totalTyreAngVal)*2) / 100;
                    dynamicShift = -((float)(dynamicShift/100));
                    innerdynamicShift = dynamicShift * innerDSFactorL;
                    outerdynamicShift = dynamicShift * outerDSFactorL;
                    if(shiftFactor > 950){
                        leftFarView = false;
                        rightFarView = true;
                        fVal = triWidthFactorL;
                    } else {
                        leftFarView = false;
                        rightFarView = false;
                    }
	    } else {
		    dynamicShift = ((shiftFactor-totalTyreAngVal)*2) / 100;
                    dynamicShift = -((float)(dynamicShift/100));
                    innerdynamicShift = dynamicShift * innerDSFactorL;
                    outerdynamicShift = dynamicShift * outerDSFactorL;
                    if(shiftFactor > 1050){
                        leftFarView = false;
                        rightFarView = true;
                        fVal = triWidthFactorL;
                    } else {
                        leftFarView = false;
                        rightFarView = false;
                    }
	    }
	} else {  //  right side
	    if(variant == VAR_W502_FVC) {
                    innerdynamicShift = (totalTyreAngVal-shiftFactor) * innerDSFactorR;
                    outerdynamicShift = (totalTyreAngVal-shiftFactor) * outerDSFactorR;
                    if(shiftFactor < 40){
                        leftFarView = true;
                        rightFarView = false;
                        fVal = triWidthFactorR;
                    } else {
                        leftFarView = false;
                        rightFarView = false;
                    }
	    } else if(variant == VAR_W502_RVC) {
		    dynamicShift = ((totalTyreAngVal-shiftFactor)*2) / 100;
		    dynamicShift = (float)(dynamicShift/100);
		    innerdynamicShift = dynamicShift * innerDSFactorR;
		    outerdynamicShift = dynamicShift * outerDSFactorR;
		    fVal = triWidthFactorR;
                    leftFarView = false;
                    rightFarView = false;
	    } else {
		    dynamicShift = ((totalTyreAngVal-shiftFactor)*2) / 100;
                    dynamicShift = (float)(dynamicShift/100);
                    innerdynamicShift = dynamicShift * innerDSFactorR;
                    outerdynamicShift = dynamicShift * outerDSFactorR;
                    if(shiftFactor < 80){
                        leftFarView = true;
                        rightFarView = false;
                        fVal = triWidthFactorR;
                    } else {
                        leftFarView = false;
                        rightFarView = false;
                    }
	    }
	}

	/* calculate Red region vertexes points for the curve points */
	float line_point = 0.0;
	if (fTyreAngle != 0)
	{

		if (fTyreAngle > 0)
		{
			/* if angle is positive, left is the inner curve */
			xoffsetRight = xoffsetOuter * (fTyreAngle * outerXoffsetCalibL);
			xoffsetLeft = xoffsetInner * (fTyreAngle * innerXoffsetCalibL);

			mGreenRightExtPts = mGreenDynExtPts + (fTyreAngle * greenRightExtL);
			mGreenLeftExtPts = mGreenDynExtPts - (fTyreAngle * greenLeftExtL);

			innerCurveFixoffset = (shiftFactor-totalTyreAngVal) * innerCurveCalibL; //((shiftFactor-500) / 100) * 0.026;
			outerCurveFixoffset = (shiftFactor-totalTyreAngVal) * outerCurveCalibL;//0.05;

			//FVC
			if(FVC && shiftFactor > 1000){
			  FVC_Enabled_R = true;
			  FVC_Enabled_L = false;
			} else {
                          FVC_Enabled_R = false;
                          FVC_Enabled_L = false;
			}
		}
		else
		{
			/* if angle is negative, right is the inner curve */
			xoffsetRight = xoffsetInner * (fTyreAngle * innerXoffsetCalibR);
			xoffsetLeft = xoffsetOuter * (fTyreAngle * outerXoffsetCalibR);

			mGreenRightExtPts = mGreenDynExtPts + (fTyreAngle * greenRightExtR);
			mGreenLeftExtPts = mGreenDynExtPts - (fTyreAngle * greenLeftExtR);
			
			innerCurveFixoffset = (totalTyreAngVal-shiftFactor) * innerCurveCalibR; //((500-shiftFactor) / 100) * 0.026;
			outerCurveFixoffset = (totalTyreAngVal-shiftFactor) * outerCurveCalibR;

			//FVC
			if(FVC && shiftFactor < 200){
			  FVC_Enabled_R = false;
                          FVC_Enabled_L = true;
			} else {
                          FVC_Enabled_R = false;
                          FVC_Enabled_L = false;
                        }
		}
		angle_in_radians = DEGREES_TO_RADIANS(fTyreAngle);
		cosine = cosf(angle_in_radians);
		sine = sinf(angle_in_radians);
		/* calculate radii */
		right_radius = WHEELBASE * (cosine / sine) + VEHICLE_WIDTH / 2;
		left_radius = WHEELBASE * (cosine / sine) - VEHICLE_WIDTH / 2;

		/* calculate length of protrusion outside tyre tread because of rear overhang */
		overhang_adj = REAR_OVERHANG * sine;
		/* offset radii with rear overhang protrusion */
		right_radius += overhang_adj;
		left_radius += overhang_adj;
		sweep_angle = 0;

		for (i = 0; i < TOTAL_CURVE_POINTS; i++)
		{

			angle_in_radians = DEGREES_TO_RADIANS(sweep_angle);
			cosine = cosf(angle_in_radians);
			sine = sinf(angle_in_radians);

			mCurvepts_DynRight[i][0] = (right_radius - (right_radius * cosine)) * xoffsetRight;
			mCurvepts_DynRight[i][2] = right_radius * sine;
			mCurvepts_DynLeft[i][0] = (left_radius - (left_radius * cosine)) * xoffsetLeft;
			mCurvepts_DynLeft[i][2] = left_radius * sine;

			if (fTyreAngle < 0)
			{
				/* compensate for negative angles */
				mCurvepts_DynRight[i][2] = -mCurvepts_DynRight[i][2];
				mCurvepts_DynLeft[i][2] = -mCurvepts_DynLeft[i][2];

				mCurvepts_DynRight[i][0] = (RIGHT_CURVE_START_POS_X + innerdynamicShift) + mCurvepts_DynRight[i][0];
				mCurvepts_DynLeft[i][0] = (LEFT_CURVE_START_POS_X + outerdynamicShift) + mCurvepts_DynLeft[i][0];

				mCurvepts_DynRight[i][0] = mCurvepts_DynRight[i][0] + ((rightOverlayFixoffset+innerCurveFixoffset) * mCurvepts_DynRight[i][2]);
				mCurvepts_DynLeft[i][0] = mCurvepts_DynLeft[i][0] - ((leftOverlayFixoffset-outerCurveFixoffset) * mCurvepts_DynLeft[i][2]);
			}
			else
			{
				mCurvepts_DynRight[i][0] = (RIGHT_CURVE_START_POS_X + outerdynamicShift) - mCurvepts_DynRight[i][0];
				mCurvepts_DynLeft[i][0] = (LEFT_CURVE_START_POS_X + innerdynamicShift) - mCurvepts_DynLeft[i][0];

				mCurvepts_DynRight[i][0] = mCurvepts_DynRight[i][0] + ((rightOverlayFixoffset-outerCurveFixoffset) * mCurvepts_DynRight[i][2]);
				mCurvepts_DynLeft[i][0] = mCurvepts_DynLeft[i][0] - ((leftOverlayFixoffset + innerCurveFixoffset) * mCurvepts_DynLeft[i][2]);
			}
			sweep_angle += 1;

			if (mCurvepts_DynRight[i][2] <= 2)
			{
				mDynamicRpts++;
			}
			if (mCurvepts_DynLeft[i][2] <= 2)
			{
				mDynamicLpts++;
			}
		}
	}
	else
	{
		for (i = 0; i < TOTAL_CURVE_POINTS; i++)
		{
			mCurvepts_DynRight[i][2] = line_point;
			mCurvepts_DynRight[i][0] = RIGHT_CURVE_START_POS_X + (rightOverlayFixoffset * mCurvepts_DynRight[i][2]);

			mCurvepts_DynLeft[i][2] = line_point;
			mCurvepts_DynLeft[i][0] = LEFT_CURVE_START_POS_X - (leftOverlayFixoffset * mCurvepts_DynLeft[i][2]);

			// Set the next vertex point z Co-ordinates.
			if (line_point <= staticOverlay)
			{
				mDynamicRpts++;
				mDynamicLpts++;
				line_point += LINE_RESOLUTION_DYN;
			}
		}
		dynamicShift = 0;
                innerdynamicShift = 0;
                outerdynamicShift = 0;
		innerCurveFixoffset = 0;
		outerCurveFixoffset = 0;
		leftFarView = false;
                rightFarView = false;
		FVC_Enabled_R = false;
                FVC_Enabled_L = false;

	}
	initDynamicRegionPts();

	ALOGD("RVCGuidance initDynamicOverlayVrtxPts");
}

void RvcOverLay::initDynamicRegionPts()
{
	int i = 0, j = 1, k = 1, l = 0, m = 1;
	int x = 0, y = 1, z = 1, v = 0, u = 1;
	unsigned int mRRpts = 0;
	unsigned int mRLpts = 0;
	unsigned int mYRpts = 0;
	unsigned int mGRpts = 0;
	unsigned int mGLExtpts = 0;

	bool redRFlg = false;
	bool redLFlg = false;
	bool yellowRFlg = false;
	bool yellowLFlg = false;
	bool greenRFlg = false;
	bool greenLFlg = false;
	bool greenRExtFlg = false;
	bool greenLExtFlg = false;

	for (i = 0; i < TOTAL_CURVE_POINTS; i++)
	{
		if ((mCurvepts_DynRight[i][2] < mRedRegionPts) && (false == redRFlg))
		{
			mCurvepts_RedRight[l][0] = mCurvepts_DynRight[i][0];
			mCurvepts_RedRight[l][2] = mCurvepts_DynRight[i][2];
			mRRpts++;
			l++;
		}
		else if (false == redRFlg)
		{
			redRFlg = true;
			// mCurvepts_RedRight[l][0] = mCurvepts_DynRight[i][0];
			mCurvepts_RedRight[l][0] = getRegionXPts(mRedRegionPts, true);
			mCurvepts_RedRight[l][2] = mRedRegionPts;
			mCurvepts_YellowRight[0][0] = mCurvepts_RedRight[l][0];
			mCurvepts_YellowRight[0][2] = mCurvepts_RedRight[l][2];
			mRLpts++;
		}

		if (true == redRFlg && mCurvepts_DynRight[i][2] < mYellowRegionPts && false == yellowRFlg)
		{
			mCurvepts_YellowRight[j][0] = mCurvepts_DynRight[i][0];
			mCurvepts_YellowRight[j][2] = mCurvepts_DynRight[i][2];
			mYRpts++;
			j++;
		}
		else if (true == redRFlg && false == yellowRFlg)
		{
			yellowRFlg = true;
			// mCurvepts_YellowRight[j][0] = mCurvepts_DynRight[i][0];
			mCurvepts_YellowRight[j][0] = getRegionXPts(mYellowRegionPts, true);
			mCurvepts_YellowRight[j][2] = mYellowRegionPts;
			mCurvepts_GreenRight[0][0] = mCurvepts_YellowRight[j][0];
			mCurvepts_GreenRight[0][2] = mCurvepts_YellowRight[j][2];
			mYRpts++;
		}

		if (true == redRFlg && true == yellowRFlg && mCurvepts_DynRight[i][2] < mGreenRegionPts && false == greenRFlg)
		{
			mCurvepts_GreenRight[k][0] = mCurvepts_DynRight[i][0];
			mCurvepts_GreenRight[k][2] = mCurvepts_DynRight[i][2];
			mGRpts++;
			k++;
		}
		else if (true == redRFlg && true == yellowRFlg && false == greenRFlg)
		{
			greenRFlg = true;
			// mCurvepts_GreenRight[k][0] = mCurvepts_DynRight[i][0];
			mCurvepts_GreenRight[k][0] = getRegionXPts(mGreenRegionPts, true);
			mCurvepts_GreenRight[k][2] = mGreenRegionPts;
			mCurvepts_GreenRightExtPts[0][0] = mCurvepts_GreenRight[k][0];
			mCurvepts_GreenRightExtPts[0][2] = mCurvepts_GreenRight[k][2];
			mGRpts++;
		}

		if ((true == redRFlg) && (true == yellowRFlg) && (greenRFlg == true) && (mCurvepts_DynRight[i][2] < mGreenRightExtPts) && (false == greenRExtFlg) && (0 != mCurvepts_DynRight[i][2]))
		{
			mCurvepts_GreenRightExtPts[m][0] = mCurvepts_DynRight[i][0];
			mCurvepts_GreenRightExtPts[m][2] = mCurvepts_DynRight[i][2];
			mGLExtpts++;
			m++;
		}
		else if (true == redRFlg && true == yellowRFlg && greenRFlg == true && false == greenRExtFlg)
		{
			greenRExtFlg = true;
			// mCurvepts_GreenRightExtPts[m][0] = mCurvepts_DynRight[i][0];
			mCurvepts_GreenRightExtPts[m][0] = getRegionXPts(mGreenRightExtPts, true);
			mCurvepts_GreenRightExtPts[m][2] = mGreenRightExtPts;
			mGLExtpts++;
		}
	}

	for (x = 0; x < TOTAL_CURVE_POINTS; x++)
	{
		if (mCurvepts_DynLeft[x][2] < mRedRegionPts && false == redLFlg)
		{
			mCurvepts_RedLeft[v][0] = mCurvepts_DynLeft[x][0];
			mCurvepts_RedLeft[v][2] = mCurvepts_DynLeft[x][2];
			mRLpts++;
			v++;
		}
		else if (false == redLFlg)
		{
			redLFlg = true;
			// mCurvepts_RedLeft[v][0] = mCurvepts_DynLeft[x][0];
			mCurvepts_RedLeft[v][0] = getRegionXPts(mRedRegionPts, false);
			mCurvepts_RedLeft[v][2] = mRedRegionPts;
			mCurvepts_YellowLeft[0][0] = mCurvepts_RedLeft[v][0];
			mCurvepts_YellowLeft[0][2] = mCurvepts_RedLeft[v][2];
			mRLpts++;
		}

		if (true == redLFlg && mCurvepts_DynLeft[x][2] < mYellowRegionPts && false == yellowLFlg)
		{
			mCurvepts_YellowLeft[y][0] = mCurvepts_DynLeft[x][0];
			mCurvepts_YellowLeft[y][2] = mCurvepts_DynLeft[x][2];
			mYRpts++;
			y++;
		}
		else if (true == redLFlg && false == yellowLFlg)
		{
			yellowLFlg = true;
			// mCurvepts_YellowLeft[y][0] = mCurvepts_DynLeft[x][0];
			mCurvepts_YellowLeft[y][0] = getRegionXPts(mYellowRegionPts, false);
			mCurvepts_YellowLeft[y][2] = mYellowRegionPts;
			mCurvepts_GreenLeft[0][0] = mCurvepts_YellowLeft[y][0];
			mCurvepts_GreenLeft[0][2] = mCurvepts_YellowLeft[y][2];
			mYRpts++;
		}

		if ((true == redLFlg) && (true == yellowLFlg) && (mCurvepts_DynLeft[x][2] < mGreenRegionPts) && (false == greenLFlg) && (0 != mCurvepts_DynLeft[x][2]))
		{
			mCurvepts_GreenLeft[z][0] = mCurvepts_DynLeft[x][0];
			mCurvepts_GreenLeft[z][2] = mCurvepts_DynLeft[x][2];
			mGRpts++;
			z++;
		}
		else if (true == redLFlg && true == yellowLFlg && false == greenLFlg && 0 != mCurvepts_DynLeft[x][2])
		{
			greenLFlg = true;
			// mCurvepts_GreenLeft[z][0] = mCurvepts_DynLeft[x][0];
			mCurvepts_GreenLeft[z][0] = getRegionXPts(mGreenRegionPts, false);
			mCurvepts_GreenLeft[z][2] = mGreenRegionPts;
			mCurvepts_GreenLeftExtPts[0][0] = mCurvepts_GreenLeft[z][0];
			mCurvepts_GreenLeftExtPts[0][2] = mCurvepts_GreenLeft[z][2];
			mGRpts++;
		}

		if (true == redLFlg && true == yellowLFlg && greenLFlg == true && mCurvepts_DynLeft[x][2] < mGreenLeftExtPts && false == greenLExtFlg && 0 != mCurvepts_DynLeft[x][2])
		{
			mCurvepts_GreenLeftExtPts[u][0] = mCurvepts_DynLeft[x][0];
			mCurvepts_GreenLeftExtPts[u][2] = mCurvepts_DynLeft[x][2];
			mGLExtpts++;
			u++;
		}
		else if (true == redLFlg && true == yellowLFlg && greenLFlg == true && false == greenLExtFlg)
		{
			greenLExtFlg = true;
			// mCurvepts_GreenLeftExtPts[u][0] = mCurvepts_DynLeft[x][0];
			mCurvepts_GreenLeftExtPts[u][0] = getRegionXPts(mGreenLeftExtPts, false);
			mCurvepts_GreenLeftExtPts[u][2] = mGreenLeftExtPts;
			mGLExtpts++;
		}
	}

	// Convert the triangle points for Red regions both left and right overlays.
	if(FVC_Enabled_R) {
	    mRedRtpts = convertTriangleFormat(mCurvepts_RedRight, mCurveTriange_RedRight, l + 1, false, true,0.0,0.0,0.04, false);
	} else if(FVC_Enabled_L) {
            mRedLtpts = convertTriangleFormat(mCurvepts_RedLeft, mCurveTriange_RedLeft, v + 1, false, false,0.0,0.0,0.04, false);
	} else if(FVC) {
            mRedRtpts = convertTriangleFormat(mCurvepts_RedRight, mCurveTriange_RedRight, l + 1, false, true,0.0,0.0,0.03, false);
            mRedLtpts = convertTriangleFormat(mCurvepts_RedLeft, mCurveTriange_RedLeft, v + 1, false, false,0.0,0.0,0.03, false);
        } else {
	    mRedRtpts = convertTriangleFormat(mCurvepts_RedRight, mCurveTriange_RedRight, l + 1, false, true,0.0,0.0,0.025, false);
            mRedLtpts = convertTriangleFormat(mCurvepts_RedLeft, mCurveTriange_RedLeft, v + 1, false, false,0.0,0.0,0.025, false);
	}
	// Convert the triangle points for yellow regions both left and right overlays.
	if(FVC_Enabled_R) {
	    mYellowRtpts = convertTriangleFormat(mCurvepts_YellowRight, mCurveTriange_YellowRight, j + 1, true, true,0.01,0.025,0.04, false);
	} else if(FVC_Enabled_L) {
            mYellowLtpts = convertTriangleFormat(mCurvepts_YellowLeft, mCurveTriange_YellowLeft, y + 1, true, false,0.01,0.025,0.04, false);
	} else if(FVC) {
            mYellowRtpts = convertTriangleFormat(mCurvepts_YellowRight, mCurveTriange_YellowRight, j + 1, true, true,0.01,0.025,0.03, false);
            mYellowLtpts = convertTriangleFormat(mCurvepts_YellowLeft, mCurveTriange_YellowLeft, y + 1, true, false,0.01,0.025,0.03, false);
        } else {
	    mYellowRtpts = convertTriangleFormat(mCurvepts_YellowRight, mCurveTriange_YellowRight, j + 1, true, true,0.01,0.025,0.025, false);
            mYellowLtpts = convertTriangleFormat(mCurvepts_YellowLeft, mCurveTriange_YellowLeft, y + 1, true, false,0.01,0.025,0.025, false);
	}
	// Convert the triangle points for green regions both left and right overlays.
	if(FVC_Enabled_R) {
	    mGreenRtpts = convertTriangleFormat(mCurvepts_GreenRight, mCurveTriange_GreenRight, k + 1, false, true,0.0,0.0,0.04, false); // k++;
	}  else if(FVC_Enabled_L) {
            mGreenLtpts = convertTriangleFormat(mCurvepts_GreenLeft, mCurveTriange_GreenLeft, z + 1, false, false,0.0,0.0,0.04, false);
	} else if(FVC) {
            mGreenRtpts = convertTriangleFormat(mCurvepts_GreenRight, mCurveTriange_GreenRight, k + 1, false, true,0.0,0.0,0.03, false); // k++;
            mGreenLtpts = convertTriangleFormat(mCurvepts_GreenLeft, mCurveTriange_GreenLeft, z + 1, false, false,0.0,0.0,0.03, false);
		} else {
	    mGreenRtpts = convertTriangleFormat(mCurvepts_GreenRight, mCurveTriange_GreenRight, k + 1, false, true,0.0,0.0,0.025, false); // k++;
            mGreenLtpts = convertTriangleFormat(mCurvepts_GreenLeft, mCurveTriange_GreenLeft, z + 1, false, false,0.0,0.0,0.025, false);
	}
	// Convert the triangle points for green Extension both left and right overlays.
	if(FVC_Enabled_R) {
	    mGreenRtExtpts = convertTriangleFormat(mCurvepts_GreenRightExtPts, mCurveTriange_GreenRightExtPts, m + 1, false, true, 0.0,0.0,0.04, rightFarView); // k++; 
	} else if(FVC_Enabled_L) {
            mGreenLtExtpts = convertTriangleFormat(mCurvepts_GreenLeftExtPts, mCurveTriange_GreenLeftExtPts, u + 1, false, false, 0.0,0.0,0.04, leftFarView);
	} else if(FVC) {
            mGreenRtExtpts = convertTriangleFormat(mCurvepts_GreenRightExtPts, mCurveTriange_GreenRightExtPts, m + 1, false, true, 0.0,0.0,0.03, rightFarView); // k++; 
            mGreenLtExtpts = convertTriangleFormat(mCurvepts_GreenLeftExtPts, mCurveTriange_GreenLeftExtPts, u + 1, false, false, 0.0,0.0,0.03, leftFarView);
        } else {
	    if(variant == VAR_W502_RVC) {
	    	mGreenRtExtpts = convertTriangleFormat(mCurvepts_GreenRightExtPts, mCurveTriange_GreenRightExtPts, m + 1, false, true, 0.0,0.0,0.028, rightFarView); // k++; 
            	mGreenLtExtpts = convertTriangleFormat(mCurvepts_GreenLeftExtPts, mCurveTriange_GreenLeftExtPts, u + 1, false, false, 0.0,0.0,0.028, leftFarView);
	    } else {
		mGreenRtExtpts = convertTriangleFormat(mCurvepts_GreenRightExtPts, mCurveTriange_GreenRightExtPts, m + 1, false, true, 0.0,0.0,0.025, rightFarView); // k++; 
		mGreenLtExtpts = convertTriangleFormat(mCurvepts_GreenLeftExtPts, mCurveTriange_GreenLeftExtPts, u + 1, false, false, 0.0,0.0,0.025, leftFarView);
	    }
	}
 
 	//createCenterBar(mCurveTriange_YellowLeft, mCurveTriange_YellowRight, mCurveCenter_Yellow, mYellowLtpts, mYellowRtpts, true);

	
}

GLfloat RvcOverLay::getRegionXPts(GLfloat regZPt, bool isRight)
{
	double cosine, sinedeta, angRadians;
	GLfloat CurveStPos;
	GLfloat regZvpt = 0.0;

	if (true == isRight)
	{
		if (0.0 == right_radius)
		{
			regZvpt = 0.0;
		}
		else
		{
			sinedeta = regZPt / right_radius;
			angRadians = asin(sinedeta);
			cosine = cos(angRadians);
			regZvpt = (right_radius - (right_radius * cosine)) * xoffsetRight;
		}
		CurveStPos = RIGHT_CURVE_START_POS_X;
		if (fTyreAngle < 0)
		{
			// regZvpt = CurveStPos + regZvpt;
			regZvpt = (CurveStPos + innerdynamicShift + regZvpt) + ((rightOverlayFixoffset+innerCurveFixoffset) /*(rightOverlayFixoffset + 0.1)*/ * regZPt);
		}
		else
		{
			// regZvpt = CurveStPos - regZvpt;
			regZvpt = (CurveStPos + outerdynamicShift - regZvpt) + ((rightOverlayFixoffset - outerCurveFixoffset) * regZPt);
		}
	}
	else
	{
		if (0.0 == left_radius)
		{
			regZvpt = 0.0;
		}
		else
		{
			sinedeta = regZPt / left_radius;
			angRadians = asin(sinedeta);
			cosine = cos(angRadians);
			regZvpt = (left_radius - (left_radius * cosine)) * xoffsetLeft;
		}
		CurveStPos = LEFT_CURVE_START_POS_X;

		if (fTyreAngle < 0)
		{
			// regZvpt = CurveStPos + regZvpt;
			regZvpt = (CurveStPos + outerdynamicShift + regZvpt) - ((leftOverlayFixoffset - outerCurveFixoffset) * regZPt);
		}
		else
		{
			// regZvpt = CurveStPos - regZvpt;
			regZvpt = (CurveStPos + innerdynamicShift - regZvpt) - ((leftOverlayFixoffset + innerCurveFixoffset) /*(leftOverlayFixoffset + 0.13)*/ * regZPt);
		}
	}
	return regZvpt;
}
/*
void RvcOverLay::initStaticOverlayVrtxPts(){

  glUseProgram(mStaticOverlayPrgObject);

	glBindAttribLocation(mStaticOverlayPrgObject, gvPositionHandle, "vPosition");

	glEnableVertexAttribArray(gvPositionHandle);

	initShaderUniforms(mStaticOverlayPrgObject);

	glUniform4fv(colour_uniform, 1, orangeColour);

	glVertexAttribPointer(gvPositionHandle, 2, GL_FLOAT, GL_FALSE, 0, glines);
	generateViewMatrix();
	  glBlendFunc( GL_ONE, GL_ONE_MINUS_SRC_ALPHA );
	glEnable(GL_BLEND);
	glEnable(GL_TEXTURE_2D);
	glEnable(GL_LINE_SMOOTH);

	glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
	glLineWidth(6);
	glDrawArrays(GL_LINES, 0, 2);



}*/
/**
 * \fn convertTriangleFormat
 * \brief
 * This method used to converted the vertex lint points into triangle format.
 * Two vertex points converted into six vertex points as below triangle format.

//		5--------2
//		|      3/|
//	   	|	   / |
//		|	  /	 |
//		|    /   |
//		|   /    |
//		|  /     |
//		| /      |
//	   4|/       |
//		1--------0
 */
// convertTriangleFormat(mCurvepts_Right, mCurveTriange_StaticRight, mStaticpts, false, true);
// convertTriangleFormat(mCurvepts_Left, mCurveTriange_StaticLeft, mStaticpts, false, false);
//unsigned int RvcOverLay::convertTriangleFormat(GLfloat srcCurvePoint[][3], GLfloat destCurvePoint[][3], unsigned int size, bool isEdgeEnable, bool isRightOverlay,GLfloat EdgeHeight, GLfloat EdgeLength,GLfloat TriWidth)
unsigned int RvcOverLay::convertTriangleFormat(GLfloat srcCurvePoint[][3], GLfloat destCurvePoint[][3], unsigned int size, bool isEdgeEnable, bool isRightOverlay,GLfloat EdgeHeight, GLfloat EdgeLength,GLfloat TriWidth,bool isFarView)
{
	//	TRC_DBG( RvcAppOverlayPts, "RvcOverLay::convertTriangleFormat is Entered");
	unsigned int i = 0;
	unsigned int totalPts = 0;
	unsigned int edgePts = 0;
	unsigned int triPts = 0;
	if(!isFarView){
	  for (i = 1; i < size; i++)
	  { 
		triPts = 6 * (i - 1);
		destCurvePoint[triPts][0] = (isRightOverlay == true) ? (srcCurvePoint[i - 1][0] + TriWidth) : (srcCurvePoint[i - 1][0] - TriWidth); // Point 1.
		destCurvePoint[triPts][2] = srcCurvePoint[i - 1][2];

		destCurvePoint[triPts + 1][0] = srcCurvePoint[i - 1][0]; // Point 2.
		destCurvePoint[triPts + 1][2] = srcCurvePoint[i - 1][2];

		destCurvePoint[triPts + 2][0] = (isRightOverlay == true) ? (srcCurvePoint[i][0] + TriWidth) : (srcCurvePoint[i][0] - TriWidth); // Point 3.
		destCurvePoint[triPts + 2][2] = srcCurvePoint[i][2];

		destCurvePoint[triPts + 3][0] = destCurvePoint[triPts + 2][0]; // Point 4.
		destCurvePoint[triPts + 3][2] = destCurvePoint[triPts + 2][2];

		destCurvePoint[triPts + 4][0] = destCurvePoint[triPts + 1][0]; // Point 5.
		destCurvePoint[triPts + 4][2] = destCurvePoint[triPts + 1][2];

		destCurvePoint[triPts + 5][0] = srcCurvePoint[i][0]; // Point 6.
		destCurvePoint[triPts + 5][2] = srcCurvePoint[i][2];

		totalPts = i * 6;
	  }
	} else {
		if(variant==VAR_W502_FVC){
		    TriWidth = 0.04;
		} else if(variant==VAR_S237){
		    TriWidth = 0.03;
		}
		int v = (size*4) / 5;
		for (i = 1; i < (size-v); i++)
        	{
                triPts = 6 * (i - 1);
                destCurvePoint[triPts][0] = (isRightOverlay == true) ? (srcCurvePoint[i - 1][0] + TriWidth) : (srcCurvePoint[i - 1][0] - TriWidth); // Point 1.
                destCurvePoint[triPts][2] = srcCurvePoint[i - 1][2];

                destCurvePoint[triPts + 1][0] = srcCurvePoint[i - 1][0]; // Point 2.
                destCurvePoint[triPts + 1][2] = srcCurvePoint[i - 1][2];

                destCurvePoint[triPts + 2][0] = (isRightOverlay == true) ? (srcCurvePoint[i][0] + TriWidth) : (srcCurvePoint[i][0] - TriWidth); // Point 3.
                destCurvePoint[triPts + 2][2] = srcCurvePoint[i][2];


                destCurvePoint[triPts + 3][0] = destCurvePoint[triPts + 2][0]; // Point 4.
                destCurvePoint[triPts + 3][2] = destCurvePoint[triPts + 2][2];

                destCurvePoint[triPts + 4][0] = destCurvePoint[triPts + 1][0]; // Point 5.
                destCurvePoint[triPts + 4][2] = destCurvePoint[triPts + 1][2];

                destCurvePoint[triPts + 5][0] = srcCurvePoint[i][0]; // Point 6.
                destCurvePoint[triPts + 5][2] = srcCurvePoint[i][2];

                totalPts = i * 6;
        	}
		if(variant==VAR_W502_FVC || variant==VAR_S237){
		    TriWidth = 0.035;
		}
		for (; i < size; i++)
                {
                triPts = 6 * (i - 1);
                destCurvePoint[triPts][0] = (isRightOverlay == true) ? (srcCurvePoint[i - 1][0] + (TriWidth*(i*fVal))) : (srcCurvePoint[i - 1][0] - (TriWidth*(i*fVal))); // Point 1.
                destCurvePoint[triPts][2] = srcCurvePoint[i - 1][2];

                destCurvePoint[triPts + 1][0] = srcCurvePoint[i - 1][0]; // Point 2.
                destCurvePoint[triPts + 1][2] = srcCurvePoint[i - 1][2];

                destCurvePoint[triPts + 2][0] = (isRightOverlay == true) ? (srcCurvePoint[i][0] + (TriWidth*(i*fVal))) : (srcCurvePoint[i][0] - (TriWidth*(i*fVal))); // Point 3.
                destCurvePoint[triPts + 2][2] = srcCurvePoint[i][2];


                destCurvePoint[triPts + 3][0] = destCurvePoint[triPts + 2][0]; // Point 4.
                destCurvePoint[triPts + 3][2] = destCurvePoint[triPts + 2][2];

                destCurvePoint[triPts + 4][0] = destCurvePoint[triPts + 1][0]; // Point 5.
                destCurvePoint[triPts + 4][2] = destCurvePoint[triPts + 1][2];

                destCurvePoint[triPts + 5][0] = srcCurvePoint[i][0]; // Point 6.
                destCurvePoint[triPts + 5][2] = srcCurvePoint[i][2];

                totalPts = i * 6;
                }

	}
	
		// Triangle points for Zone edge region points.
		if (true == isEdgeEnable)
		{
			edgePts = totalPts;

			destCurvePoint[edgePts][0] = destCurvePoint[edgePts - 4][0]; // Point 1.
			destCurvePoint[edgePts][2] = destCurvePoint[edgePts - 4][2];

		    destCurvePoint[edgePts+1][0] = destCurvePoint[edgePts][0];  // Point 2.
			//destCurvePoint[edgePts + 1][0] = getRegionXPts((destCurvePoint[edgePts][2] - EdgeHeightZ), isRightOverlay); // Point 2.
			if(variant==VAR_S220){
			destCurvePoint[edgePts + 1][2] = destCurvePoint[edgePts][2] - EdgeHeightZ;
			}else if(variant==VAR_S237 || variant==VAR_W502_FVC || variant==VAR_W502_RVC){
			destCurvePoint[edgePts + 1][2] = destCurvePoint[edgePts][2] - EdgeHeight;
			} else {
			destCurvePoint[edgePts + 1][2] = destCurvePoint[edgePts][2] - EdgeHeightZ;
			}
			destCurvePoint[edgePts + 2][0] = (isRightOverlay == true) ? (destCurvePoint[edgePts][0] - EdgeLength) : (destCurvePoint[edgePts][0] + EdgeLength);
			destCurvePoint[edgePts + 2][2] = destCurvePoint[edgePts][2];

			destCurvePoint[edgePts + 3][0] = destCurvePoint[edgePts + 2][0]; // Point 4.
			destCurvePoint[edgePts + 3][2] = destCurvePoint[edgePts + 2][2];

			destCurvePoint[edgePts + 4][0] = destCurvePoint[edgePts + 1][0]; // Point 5.
			destCurvePoint[edgePts + 4][2] = destCurvePoint[edgePts + 1][2];

			destCurvePoint[edgePts + 5][0] = destCurvePoint[edgePts + 2][0]; // Point 6.
			destCurvePoint[edgePts + 5][2] = destCurvePoint[edgePts + 4][2];

			totalPts = edgePts + 6;
		}
	

	ALOGD("RVCGuidance convert two point 6 point and draw line");

	return totalPts;
}

void RvcOverLay::createCenterBar(GLfloat srcLeftPoint[][3], GLfloat srcRightPoint[][3], GLfloat destCenterPoint[][3], int lSz, int rSz, bool /*isBlink*/)
{

	//	float centerEdge = 0.3;
	destCenterPoint[0][0] = srcLeftPoint[lSz - 3][0] + centerEdge;
	if(variant == VAR_W502_FVC || variant == VAR_W502_RVC){
	    destCenterPoint[0][2] = srcLeftPoint[lSz - 3][2] - 0.01;
	} else {
	    destCenterPoint[0][2] = srcLeftPoint[lSz - 3][2];
	}

	destCenterPoint[1][0] = srcLeftPoint[lSz - 1][0] + centerEdge;
	if(variant == VAR_W502_FVC || variant == VAR_W502_RVC){
	    destCenterPoint[1][2] = srcLeftPoint[lSz - 1][2] - 0.01;
	} else {
	    destCenterPoint[1][2] = srcLeftPoint[lSz - 1][2];
	}

	destCenterPoint[2][0] = srcRightPoint[rSz - 3][0] - centerEdge;
	destCenterPoint[2][2] = srcRightPoint[rSz - 3][2];

	destCenterPoint[3][0] = destCenterPoint[2][0];
	destCenterPoint[3][2] = destCenterPoint[2][2];

	destCenterPoint[4][0] = destCenterPoint[1][0];
	destCenterPoint[4][2] = destCenterPoint[1][2];

	destCenterPoint[5][0] = srcRightPoint[rSz - 1][0] - centerEdge;
	destCenterPoint[5][2] = srcRightPoint[rSz - 1][2];

	ALOGD("RVCGuidance x4 center bar ");
}

/**
 * @fn setStaticOverlayVrtxPts
 * @brief
 * This method to set the Static overlay vertex points.
 * None
 */
void RvcOverLay::setStaticOverlayVrtxPts()
{
	//	TRC_DBG( RvcAppOverlayPts, "RvcOverLay::setStaticOverlayVrtxPts is Entered");
	/* use the program object */

	glUseProgram(mStaticOverlayPrgObject);
	/* bind vPosition to attribute 0 */
	glBindAttribLocation(mStaticOverlayPrgObject, gvPositionHandle, "vPosition");
	/* enable vertex attribute array */
	glEnableVertexAttribArray(gvPositionHandle);
	/* initialize uniform variables in shader */
	initShaderUniforms(mStaticOverlayPrgObject);

	// Draw both left and right ststic overlays.

	DrawVertexPoints(mCurveTriange_StaticRight, mCurveTriange_StaticLeft, mStRpts, mStLpts, blueColour);

	ALOGD("RVCGuidance  Draw setStaticOverlayVrtxPts");
}
void RvcOverLay::setS220StaticOverlayVrtxPts()
{

	glUseProgram(mStaticOverlayPrgObject);
	/* bind vPosition to attribute 0 */
	glBindAttribLocation(mStaticOverlayPrgObject, gvPositionHandle, "vPosition");
	/* enable vertex attribute array */
	glEnableVertexAttribArray(gvPositionHandle);
	/* initialize uniform variables in shader */
	initShaderUniforms(mStaticOverlayPrgObject);
  
	/* enable blending and smoothing for anti-aliasing guideline and distance marker */
	/* enable blending and smoothing for anti-aliasing guideline and distance marker */

	glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
	glEnable(GL_BLEND);
    glEnable(GL_MULTISAMPLE);
	glEnable(GL_TEXTURE_2D);
	glEnable(GL_LINE_SMOOTH);
  // Draw Center Bar.
	glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
    glLineWidth(11);
 	DrawVertexPoints(mCurveTriange_SGreenRight, mCurveTriange_SGreenLeft, mSGreenRtpts, mSGreenLtpts,  greenColour);
 	DrawVertexPoints(mCurveTriange_SYellowRight, mCurveTriange_SYellowLeft, mSYellowRtpts, mSYellowLtpts,  yellowColour);
 	DrawVertexPoints(mCurveTriange_SRedRight, mCurveTriange_SRedLeft, mSRedRtpts, mSRedLtpts,  yellowColour );
 	DrawCenterVertexBar(mCurveCenter_SRed, centerVtxPts, redColour);
 
	ALOGD("RVCGuidance  Draw setStaticOverlayVrtxPts");


}
/**
 * @fn setDynamicOverlayVrtxPts
 * @brief
 * This method to set the Dynamic overlay vertex points.
 * None
 */
void RvcOverLay::setDynamicOverlayVrtxPts()
{

	//	TRC_DBG( RvcAppOverlayPts, "RvcOverLay::setDynamicOverlayVrtxPts is Entered");
	/* use the program object */

	glUseProgram(mStaticOverlayPrgObject);
	/* bind vPosition to attribute 0 */
	glBindAttribLocation(mStaticOverlayPrgObject, gvPositionHandle, "vPosition");
	/* enable vertex attribute array */
	glEnableVertexAttribArray(gvPositionHandle);
	/* initialize uniform variables in shader */
	initShaderUniforms(mStaticOverlayPrgObject);

	if (RVC_ZONE_NONE == ZoneDetectRegion)
	{
		DrawVertexPoints(mCurveTriange_GreenRightExtPts, mCurveTriange_GreenLeftExtPts, mGreenRtExtpts, mGreenLtExtpts, blueColour); // Draw both left and right Green region dynamic overlays.
	}
	// Display Green Region.
	if ((true == mIsDispGreenZone))
	{
		if ((RVC_ZONE_GREEN == ZoneDetectRegion) && (false == blinkTimerFlg))
		{
			DrawVertexPoints(mCurveTriange_GreenRight, mCurveTriange_GreenLeft, mGreenRtpts - 6, mGreenLtpts - 6, blueColour); // Draw both left and right Green region dynamic overlays.
		}
		else
		{
			DrawVertexPoints(mCurveTriange_GreenRight, mCurveTriange_GreenLeft, mGreenRtpts, mGreenLtpts,  blueColour); // Draw both left and right Green region dynamic overlays.
																																				   //	DrawCenterVertexBar(mCurveCenter_Green, 6, greenColour);
		}
	}

	// Display Yellow Region.
	if (true == mIsDispYellowZone)
	{
		if ((RVC_ZONE_YELLOW == ZoneDetectRegion) && (true == blinkTimerFlg))
		{
			DrawVertexPoints(mCurveTriange_YellowRight, mCurveTriange_YellowLeft, mYellowRtpts, mYellowLtpts,  blueColour); // Draw both left and right Yellow region dynamic overlays.
																																						//	DrawCenterVertexBar(mCurveCenter_Yellow, 6, yellowColour);
		}
		else if ((RVC_ZONE_YELLOW == ZoneDetectRegion) && (false == blinkTimerFlg))
		{
			DrawVertexPoints(mCurveTriange_YellowRight, mCurveTriange_YellowLeft, mYellowRtpts - 6, mYellowLtpts - 6,  blueColour); // Draw both left and right Yellow region dynamic overlays.
		}
		else
		{
			DrawVertexPoints(mCurveTriange_YellowRight, mCurveTriange_YellowLeft, mYellowRtpts, mYellowLtpts,  blueColour); // Draw both left and right Yellow region dynamic overlays.
			//DrawCenterVertexBar(mCurveCenter_Yellow, 6, redColour);

		}
	}

	// Display Red Region.
	if (true == mIsDispRedZone)
	{
		if ((RVC_ZONE_RED == ZoneDetectRegion) && (true == blinkTimerFlg))
		{
			DrawVertexPoints(mCurveTriange_RedRight, mCurveTriange_RedLeft, mRedRtpts, mRedLtpts,  blueColour); // Draw both left and right red region dynamic overlays.
       			DrawCenterVertexBar(mCurveCenter_SRed, 6, redColour);
		}
		else if (RVC_ZONE_RED != ZoneDetectRegion)
		{
			DrawVertexPoints(mCurveTriange_RedRight, mCurveTriange_RedLeft, mRedRtpts, mRedLtpts,  blueColour);
       			DrawCenterVertexBar(mCurveCenter_SRed, 6, redColour);
		}
  		else{
  			DrawVertexPoints(mCurveTriange_RedRight, mCurveTriange_RedLeft, mRedRtpts, mRedLtpts,  blueColour);
  			//DrawCenterVertexBar(mCurveCenter_SRed, 6, redColour);
   			DrawCenterVertexBar(mCurveCenter_SRed, 6, redColour);
  		}
	}

	ALOGD("RVCGuidance Draw setDynamicOverlayVrtxPts ");
}
/**
 * @fn renderFrames
 * @brief
 * This method process to display the overlays.
 * None
 */
void RvcOverLay::renderFrames()
{
	RvcWindow *windowPtr = RvcWindow::getInstance();
	if (NULL == windowPtr)
	{
		return;
	}

	initOverlayProperties();

	glViewport(GL_VIEWPORT_X, GL_VIEWPORT_Y, GL_VIEWPORT_WIDTH, GL_VIEWPORT_HEIGHT);

  	//setStaticOverlayVrtxPts();
	setDynamicOverlayVrtxPts();
        setS220StaticOverlayVrtxPts();
	//  initStaticOverlayVrtxPts();
	windowPtr->swapBuffers();
	ALOGD("render frames called");
}

/**
 * @fn DrawVertexPoints
 * @brief
 * This method to set the overlay vertex points properties color and points count.
 * None
 */
void RvcOverLay::DrawVertexPoints(GLfloat vertxRight[][3], GLfloat vertxLeft[][3], unsigned int Rightpts, unsigned int Leftpts, float *overlayColour)
{

	//    TRC_DBG( RvcAppOverlayPts, "RvcOverLay::DrawVertexPoints is Entered ");
	glUniform4fv(colour_uniform, 1, overlayColour);
	/* draw left and right guidelines */

	// Draw Right Overlay.
	glVertexAttribPointer(gvPositionHandle, 3, GL_FLOAT, GL_FALSE, 0, vertxRight);
	/* enable blending and smoothing for anti-aliasing guideline and distance marker */

	glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
	glEnable(GL_BLEND);
  glEnable(GL_MULTISAMPLE);
	glEnable(GL_TEXTURE_2D);
	glEnable(GL_LINE_SMOOTH);

	glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);

	glDrawArrays(GL_TRIANGLE_STRIP, 0, Rightpts);

	// Draw Left Overlay.
	glVertexAttribPointer(gvPositionHandle, 3, GL_FLOAT, GL_FALSE, 0, vertxLeft);
	/* enable blending and smoothing for anti-aliasing guideline and distance marker */
	/* enable blending and smoothing for anti-aliasing guideline and distance marker */
	/* glBlendFunc( GL_ONE, GL_ONE_MINUS_SRC_ALPHA );
	 glEnable(GL_BLEND);
	 glEnable(GL_TEXTURE_2D);
	 glEnable(GL_LINE_SMOOTH);

	 glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
	*/

	glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
	glEnable(GL_BLEND);
	glEnable(GL_TEXTURE_2D);
	glEnable(GL_LINE_SMOOTH);
  glEnable(GL_MULTISAMPLE);
	glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, Leftpts);

	ALOGD("RVCGuidance DrawVertexPoints of left and right curve ");
}

void RvcOverLay::DrawCenterVertexBar(GLfloat vertxCenter[][3], unsigned int Vtxpts, float *overlayColour)
{

	glUniform4fv(colour_uniform, 1, overlayColour);
	// Draw Center Bar.
	glVertexAttribPointer(gvPositionHandle, 3, GL_FLOAT, GL_FALSE, 0, vertxCenter);
	/* enable blending and smoothing for anti-aliasing guideline and distance marker */
	/* enable blending and smoothing for anti-aliasing guideline and distance marker */

	glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
	glEnable(GL_BLEND);
	glEnable(GL_TEXTURE_2D);
	glEnable(GL_LINE_SMOOTH);
  glEnable(GL_MULTISAMPLE);
	glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);

	glDrawArrays(GL_TRIANGLE_STRIP, 0, Vtxpts);
	ALOGD("RVCGuidance DrawCenterVertexBar of x4");
}
/**
 * @fn initShaderUniforms
 * @brief
 * This method to set the shader uniform properties.
 * None
 */
void RvcOverLay::initShaderUniforms(GLuint programObject, bool /*isDynamic*/)
{
	//	TRC_DBG( RvcAppOverlayPts, "RvcOverLay::initShaderUniforms is Entered ");
	GLint uniform_location;
	GLfloat value;

	colour_uniform = glGetUniformLocation(programObject, "colour");
	if (colour_uniform < 0)
	{
	}

	uniform_location = glGetUniformLocation(programObject, "view_matrix");
	if (uniform_location < 0)
	{
		// cout<<"glGetUniformLocation(view_matrix) returned %d %d-->"<<uniform_location<<view_matrix<<endl;
	}
	else
	{
		glUniformMatrix4fv(uniform_location, 1, false, (const GLfloat *)mViewMatrix);
	}

	uniform_location = glGetUniformLocation(programObject, "camera_x");
	if (uniform_location < 0)
	{
		// cout<<"glGetUniformLocation(camera_x) returned %d"<<uniform_location<<camera_x<<endl;
	}
	else
	{
		value = CAMERA_X_POS;
		glUniform1fv(uniform_location, 1, &value);
	}

	uniform_location = glGetUniformLocation(programObject, "camera_y");
	if (uniform_location < 0)
	{
		// cout<<"glGetUniformLocation(camera_y) returned %d-->"<<uniform_location<<endl;
	}
	else
	{
		value = CAMERA_Y_POS;
		glUniform1fv(uniform_location, 1, &value);
		// cout<<"glGetUniformLocation(CAMERA_Y_POS) %d-->"<<value<<endl;
	}

	uniform_location = glGetUniformLocation(programObject, "camera_z");
	if (uniform_location < 0)
	{
		// cout<<"glGetUniformLocation(camera_z) returned %d"<<uniform_location<<endl;
	}
	else
	{
		value = CAMERA_Z_POS;
		glUniform1fv(uniform_location, 1, &value);
		//  cout<<"glGetUniformLocation(CAMERA_Z_POS) %d-->"<<value<<endl;
	}

	uniform_location = glGetUniformLocation(programObject, "field_of_view");
	if (uniform_location < 0)
	{
		//        printf("glGetUniformLocation(field_of_view) returned %d\n",uniform_location);
	}
	else
	{
		value = CAMERA_VERTICAL_FIED_OF_VIEW;
		glUniform1fv(uniform_location, 1, &value);
		//  cout<<"glGetUniformLocation(CAMERA_VERTICAL_FIED_OF_VIEW) %d-->"<<value<<endl;
	}

	uniform_location = glGetUniformLocation(programObject, "aspect_ratio");
	if (uniform_location < 0)
	{
		//        printf("glGetUniformLocation(aspect_ratio) returned %d\n",uniform_location);
	}
	else
	{
		value = CAMERA_ASPECT_RATIO;
		glUniform1fv(uniform_location, 1, &value);
		//    cout<<"glGetUniformLocation(CAMERA_ASPECT_RATIO) %d-->"<<value<<endl;
	}

	uniform_location = glGetUniformLocation(programObject, "near_z");
	if (uniform_location < 0)
	{
		//        printf("glGetUniformLocation(near_z) returned %d\n",uniform_location);
	}
	else
	{
		value = NEAR;
		glUniform1fv(uniform_location, 1, &value);
	}

	uniform_location = glGetUniformLocation(programObject, "far_z");
	if (uniform_location < 0)
	{
		//        printf("glGetUniformLocation(far_z) returned %d\n",uniform_location);
	}
	else
	{
		value = FAR;
		glUniform1fv(uniform_location, 1, &value);
	}

	ALOGD("shader init callled initShaderUniforms");
}

/**
 * @fn generateViewMatrix
 * @brief
 * This method to set the projection view matrix.
 * None
 */
void RvcOverLay::generateViewMatrix(void)
{
	//	TRC_DBG( RvcAppOverlayPts, "RvcOverLay::generateViewMatrix is Entered ");

	float forward_view[3], side_view[3], up_view[3], length;
	float object_x = 0.0;
	float object_y = OBJECT_Y_POS;
	float object_z = OBJECT_Z_POS;

	/* initialize view matrix as identity matrix */
	memset(mViewMatrix, 0, sizeof(mViewMatrix));
	mViewMatrix[0][0] = 1.0;
	mViewMatrix[1][1] = 1.0;
	mViewMatrix[2][2] = 1.0;
	mViewMatrix[3][3] = 1.0;

	forward_view[0] = object_x - CAMERA_X_POS;
	forward_view[1] = object_y - CAMERA_Y_POS;
	forward_view[2] = object_z - CAMERA_Z_POS;

	up_view[0] = 0.0;
	up_view[1] = UP_VIEW_Y;
	up_view[2] = 0.0;

	length = sqrt(forward_view[0] * forward_view[0] + forward_view[1] * forward_view[1] + forward_view[2] * forward_view[2]);
	if (length != 0.0)
	{
		forward_view[0] /= length;
		forward_view[1] /= length;
		forward_view[2] /= length;
	}

	side_view[0] = forward_view[1] * up_view[2] - forward_view[2] * up_view[1];
	side_view[1] = forward_view[2] * up_view[0] - forward_view[0] * up_view[2];
	side_view[2] = forward_view[0] * up_view[1] - forward_view[1] * up_view[0];

	length = sqrt(side_view[0] * side_view[0] + side_view[1] * side_view[1] + side_view[2] * side_view[2]);
	if (length != 0.0)
	{
		side_view[0] /= length;
		side_view[1] /= length;
		side_view[2] /= length;
	}

	up_view[0] = side_view[1] * forward_view[2] - side_view[2] * forward_view[1];
	up_view[1] = side_view[2] * forward_view[0] - side_view[0] * forward_view[2];
	up_view[2] = side_view[0] * forward_view[1] - side_view[1] * forward_view[0];

	mViewMatrix[0][0] = side_view[0];
	mViewMatrix[1][0] = side_view[1];
	mViewMatrix[2][0] = side_view[2];

	mViewMatrix[0][1] = up_view[0];
	mViewMatrix[1][1] = up_view[1];
	mViewMatrix[2][1] = up_view[2];

	mViewMatrix[0][2] = -forward_view[0];
	mViewMatrix[1][2] = -forward_view[1];
	mViewMatrix[2][2] = -forward_view[2];

	ALOGD("generateViewMatrix for projection called");
}
/**
 * @fn setTyreAngle - S220 Variant
 * @brief
 * This method set the Wheel angle based on steering angle.
 * None
 */
void RvcOverLay::setTyreAngle(float tyreAng)
{
	unsigned int i, tblID = 0;
	float sasAng = tyreAng;
	GLfloat tmpAngle = 0;
	if (RVC_OVERLAY_DYNAMIC == mOverlayeType)
	{
		if (-523.00 >= sasAng)
		{
			tblID = 0;
		}
		else if (-522.99 <= sasAng && -426.99 >= sasAng)
		{
			for (i = 0; i <= 100; i++)
			{
				if (floor(RVC_SAS_WheelAngle[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (-426.99 < sasAng && -331.99 >= sasAng)
		{
			for (i = 101; i <= 200; i++)
			{
				if (floor(RVC_SAS_WheelAngle[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (-331.99 < sasAng && -236.99 >= sasAng)
		{
			for (i = 201; i <= 300; i++)
			{
				if (floor(RVC_SAS_WheelAngle[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (-236.99 < sasAng && -141.99 >= sasAng)
		{
			for (i = 301; i <= 400; i++)
			{
				if (floor(RVC_SAS_WheelAngle[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (-141.99 < sasAng && -46.99 >= sasAng)
		{
			for (i = 401; i <= 500; i++)
			{
				if (floor(RVC_SAS_WheelAngle[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (-46.99 < sasAng && 0 >= sasAng)
		{
			for (i = 501; i <= 550; i++)
			{
				if (floor(RVC_SAS_WheelAngle[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
                else if (0 < sasAng && 49.99 >= sasAng)
                {
                        for (i = 551; i <= 600; i++)
                        {
                                if (floor(RVC_SAS_WheelAngle[i].SteeringAngle) == floor(sasAng))
                                {
                                        tblID = i;
                                        break;
                                }
                        }
                }
		else if (49.99 < sasAng && 147.99 >= sasAng)
		{
			for (i = 601; i <= 700; i++)
			{
				if (floor(RVC_SAS_WheelAngle[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (147.99 < sasAng && 245.99 >= sasAng)
		{
			for (i = 701; i <= 800; i++)
			{
				if (floor(RVC_SAS_WheelAngle[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (245.99 < sasAng && 343.99 >= sasAng)
		{
			for (i = 801; i <= 900; i++)
			{
				if (floor(RVC_SAS_WheelAngle[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (343.99 < sasAng && 442.99 >= sasAng)
		{
			for (i = 901; i <= 1000; i++)
			{
				if (floor(RVC_SAS_WheelAngle[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (442.99 < sasAng && 540.99 >= sasAng)
		{
                        for (i = 1001; i <= 1100; i++)
                        {
                                if (floor(RVC_SAS_WheelAngle[i].SteeringAngle) == floor(sasAng))
                                {
                                        tblID = i;
                                        break;
                                }
                        }
                }
                else if (540.99 < sasAng){
			tblID = 1100;
		}

		// fTyreAngle = RVC_SAS_WheelAngle[tblID].LHWheelAngle;
		tmpAngle = RVC_SAS_WheelAngle[tblID].RHWheelAngle;
		fTyreAngle = -(tmpAngle);
		shiftFactor = tblID + 1; //For dynamic guidelines shift
	}
	else
	{
		fTyreAngle = 0;
		shiftFactor = 0;
	}
	initDynamicOverlayVrtxPts();

	ALOGD("RVCGuidance setTyreAngle -- S220");
}

/**
 * @fn setTyreAngle - S237 Variant
 * @brief
 * This method set the Wheel angle based on steering angle.
 * None
 */
void RvcOverLay::setTyreAngleS237(float tyreAng)
{
	unsigned int i, tblID = 0;
	float sasAng = tyreAng;
	GLfloat tmpAngle = 0;
	if (RVC_OVERLAY_DYNAMIC == mOverlayeType)
	{
		if (-542.00 >= sasAng)
		{
			tblID = 0;
		}
		else if (-541.99 <= sasAng && -441.99 >= sasAng)
		{
			for (i = 0; i <= 100; i++)
			{
				if (floor(RVC_SAS_WheelAngle_S237[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (-441.99 < sasAng && -343.99 >= sasAng)
		{
			for (i = 101; i <= 200; i++)
			{
				if (floor(RVC_SAS_WheelAngle_S237[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (-343.99 < sasAng && -245.99 >= sasAng)
		{
			for (i = 201; i <= 300; i++)
			{
				if (floor(RVC_SAS_WheelAngle_S237[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (-245.99 < sasAng && -146.99 >= sasAng)
		{
			for (i = 301; i <= 400; i++)
			{
				if (floor(RVC_SAS_WheelAngle_S237[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (-146.99 < sasAng && -48.99 >= sasAng)
		{
			for (i = 401; i <= 500; i++)
			{
				if (floor(RVC_SAS_WheelAngle_S237[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (-48.99 < sasAng && 0 >= sasAng)
		{
			for (i = 501; i <= 550; i++)
			{
				if (floor(RVC_SAS_WheelAngle_S237[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
                else if (0 < sasAng && 48.99 >= sasAng)
                {
                        for (i = 551; i <= 600; i++)
                        {
                                if (floor(RVC_SAS_WheelAngle_S237[i].SteeringAngle) == floor(sasAng))
                                {
                                        tblID = i;
                                        break;
                                }
                        }
                }
		else if (48.99 < sasAng && 145.99 >= sasAng)
		{
			for (i = 601; i <= 700; i++)
			{
				if (floor(RVC_SAS_WheelAngle_S237[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (145.99 < sasAng && 242.99 >= sasAng)
		{
			for (i = 701; i <= 800; i++)
			{
				if (floor(RVC_SAS_WheelAngle_S237[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (242.99 < sasAng && 338.99 >= sasAng)
		{
			for (i = 801; i <= 900; i++)
			{
				if (floor(RVC_SAS_WheelAngle_S237[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (338.99 < sasAng && 435.99 >= sasAng)
		{
			for (i = 901; i <= 1000; i++)
			{
				if (floor(RVC_SAS_WheelAngle_S237[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (435.99 < sasAng && 532.99 >= sasAng)
		{
                        for (i = 1001; i <= 1100; i++)
                        {
                                if (floor(RVC_SAS_WheelAngle_S237[i].SteeringAngle) == floor(sasAng))
                                {
                                        tblID = i;
                                        break;
                                }
                        }
                }
                else if (532.99 < sasAng){
			tblID = 1100;
		}

		// fTyreAngle = RVC_SAS_WheelAngle[tblID].LHWheelAngle;
		tmpAngle = RVC_SAS_WheelAngle_S237[tblID].RHWheelAngle;
		fTyreAngle = -(tmpAngle);
		shiftFactor = tblID + 1; //For dynamic guidelines shift
	}
	else
	{
		fTyreAngle = 0;
		shiftFactor = 0;
	}
	initDynamicOverlayVrtxPts();

	ALOGD("RVCGuidance setTyreAngle -- S237");
}

/**
 * @fn setTyreAngle - W502 Variant
 * @brief
 * This method set the Wheel angle based on steering angle.
 * None
 */
void RvcOverLay::setTyreAngleW502(float tyreAng)
{
	unsigned int i, tblID = 0;
	float sasAng = tyreAng;
	GLfloat tmpAngle = 0;
	if (RVC_OVERLAY_DYNAMIC == mOverlayeType)
	{
		if (-582.00 >= sasAng)
		{
			tblID = 0;
		}
		else if (-581.99 <= sasAng && -483.99 >= sasAng)
		{
			for (i = 0; i <= 100; i++)
			{
				if (floor(RVC_SAS_WheelAngle_W502[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (-483.99 < sasAng && -386.99 >= sasAng)
		{
			for (i = 101; i <= 200; i++)
			{
				if (floor(RVC_SAS_WheelAngle_W502[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (-386.99 < sasAng && -289.99 >= sasAng)
		{
			for (i = 201; i <= 300; i++)
			{
				if (floor(RVC_SAS_WheelAngle_W502[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (-289.99 < sasAng && -192.99 >= sasAng)
		{
			for (i = 301; i <= 400; i++)
			{
				if (floor(RVC_SAS_WheelAngle_W502[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (-192.99 < sasAng && -95.99 >= sasAng)
		{
			for (i = 401; i <= 500; i++)
			{
				if (floor(RVC_SAS_WheelAngle_W502[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (-95.99 < sasAng && 0 >= sasAng)
		{
			for (i = 501; i <= 600; i++)
			{
				if (floor(RVC_SAS_WheelAngle_W502[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (0 < sasAng && 90.99 >= sasAng)
		{
			for (i = 601; i <= 700; i++)
			{
				if (floor(RVC_SAS_WheelAngle_W502[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (90.99 < sasAng && 181.99 >= sasAng)
		{
			for (i = 701; i <= 800; i++)
			{
				if (floor(RVC_SAS_WheelAngle_W502[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (181.99 < sasAng && 272.99 >= sasAng)
		{
			for (i = 801; i <= 900; i++)
			{
				if (floor(RVC_SAS_WheelAngle_W502[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (272.99 < sasAng && 363.99 >= sasAng)
		{
			for (i = 901; i <= 1000; i++)
			{
				if (floor(RVC_SAS_WheelAngle_W502[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (363.99 < sasAng && 454.99 >= sasAng)
		{
                        for (i = 1001; i <= 1100; i++)
                        {
                                if (floor(RVC_SAS_WheelAngle_W502[i].SteeringAngle) == floor(sasAng))
                                {
                                        tblID = i;
                                        break;
                                }
                        }
                }
		else if (454.99 < sasAng && 545.99 >= sasAng)
                {
                        for (i = 1101; i <= 1200; i++)
                        {
                                if (floor(RVC_SAS_WheelAngle_W502[i].SteeringAngle) == floor(sasAng))
                                {
                                        tblID = i;
                                        break;
                                }
                        }
                }
                else if (545.99 < sasAng){
			tblID = 1200;
		}

		// fTyreAngle = RVC_SAS_WheelAngle[tblID].LHWheelAngle;
		tmpAngle = RVC_SAS_WheelAngle_W502[tblID].RHWheelAngle;
		fTyreAngle = -(tmpAngle);
		shiftFactor = tblID + 1; //For dynamic guidelines shift
	}
	else
	{
		fTyreAngle = 0;
		shiftFactor = 0;
	}
	initDynamicOverlayVrtxPts();

	ALOGD("RVCGuidance setTyreAngle -- W502");
}
void RvcOverLay::setTyreAngleW618(float tyreAng)
{
	unsigned int i, tblID = 0;
	float sasAng = tyreAng;
	GLfloat tmpAngle = 0;
	if (RVC_OVERLAY_DYNAMIC == mOverlayeType)
	{
		if (-485.00 >= sasAng)
		{
			tblID = 0;
		}
		else if (-484.99 <= sasAng && -386.99 >= sasAng)
		{
			for (i = 0; i <= 100; i++)
			{
				if (floor(RVC_SAS_WheelAngle_W618[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (-386.99 < sasAng && -289.99 >= sasAng)
		{
			for (i = 101; i <= 200; i++)
			{
				if (floor(RVC_SAS_WheelAngle_W618[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (-289.99 < sasAng && -192.99 >= sasAng)
		{
			for (i = 201; i <= 300; i++)
			{
				if (floor(RVC_SAS_WheelAngle_W618[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (-192.99 < sasAng && -95.99 >= sasAng)
		{
			for (i = 301; i <= 400; i++)
			{
				if (floor(RVC_SAS_WheelAngle_W618[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (-95.99 < sasAng && 0 >= sasAng)
		{
			for (i = 401; i <= 500; i++)
			{
				if (floor(RVC_SAS_WheelAngle_W618[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
                else if (0 < sasAng && 94.99 >= sasAng)
                {
                        for (i = 501; i <= 600; i++)
                        {
                                if (floor(RVC_SAS_WheelAngle_W618[i].SteeringAngle) == floor(sasAng))
                                {
                                        tblID = i;
                                        break;
                                }
                        }
                }
		else if (94.99 < sasAng && 189.99 >= sasAng)
		{
			for (i = 601; i <= 700; i++)
			{
				if (floor(RVC_SAS_WheelAngle_W618[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (189.99 < sasAng && 284.99 >= sasAng)
		{
			for (i = 701; i <= 800; i++)
			{
				if (floor(RVC_SAS_WheelAngle_W618[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (284.99 < sasAng && 379.99 >= sasAng)
		{
			for (i = 801; i <= 900; i++)
			{
				if (floor(RVC_SAS_WheelAngle_W618[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (379.99 < sasAng && 472.99 >= sasAng)
		{
			for (i = 901; i <= 1000; i++)
			{
				if (floor(RVC_SAS_WheelAngle_W618[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
                else if (472.99 < sasAng){
			tblID = 1000;
		}

		// fTyreAngle = RVC_SAS_WheelAngle[tblID].LHWheelAngle;
		tmpAngle = RVC_SAS_WheelAngle_W618[tblID].RHWheelAngle;
		fTyreAngle = -(tmpAngle);
		shiftFactor = tblID + 1; //For dynamic guidelines shift
	}
	else
	{
		fTyreAngle = 0;
		shiftFactor = 0;
	}
	initDynamicOverlayVrtxPts();

	ALOGD("RVCGuidance setTyreAngle -- w618");
}
/**
 * @fn setZoneDetectRange
 * @brief
 * This method to handle to display the overlay based on obstacle detect range.
 * None
 */

void RvcOverLay::setZoneDetectRange(int16_t zoneRange)
{
	float vtxPts;
	// Update detected Zone Region.
	uint16_t redMax = 50;
	uint16_t yellowMax = 100;
	uint16_t greenMax = 150;

	// Set the Zone limit bsed on sensor type.
	if (0 == mRearNoSensor)
	{
		redMax = 40;
		yellowMax = 80;
		greenMax = 120;
	}

	if (0 <= zoneRange && redMax >= zoneRange)
	{
		mZone = RVC_ZONE_RED;
	}
	else if (redMax < zoneRange && yellowMax >= zoneRange)
	{
		mZone = RVC_ZONE_YELLOW;
	}
	else if (yellowMax < zoneRange && greenMax >= zoneRange)
	{
		mZone = RVC_ZONE_GREEN;
	}
	else
	{
		mZone = RVC_ZONE_NONE;
	}

	if (zoneRange < 10)
	{
		mZoneRange = 10;
		mSensorZoneRange = 10;
	}
	else
	{
		mZoneRange = zoneRange;
		mSensorZoneRange = zoneRange;
	}

	if ((mZone == RVC_ZONE_RED) && (mSensorZoneRange <= RedZoneLen))
	{
		vtxPts = (float)((mSensorZoneRange / (float)RedZoneLen) * ((float)RedRegionLength));
		if (vtxPts < 0.1)
		{
			mRedRegionPts = 0.1;
		}
		else
		{
			mRedRegionPts = vtxPts;
		}
		blinkTimerFlg = true;
		ZoneDetectRegion = RVC_ZONE_RED;
		mIsDispRedZone = true;
		mIsDispYellowZone = false;
		mIsDispGreenZone = false;
		startBlinkTimerCnt(RedBlkTimer);
	}
	else if ((mZone == RVC_ZONE_YELLOW) && (RedZoneLen < mSensorZoneRange && mSensorZoneRange <= YellowZoneLen))
	{
		vtxPts = (float)((mSensorZoneRange / (float)YellowZoneLen) * ((float)YellowRegionLength));
		if (vtxPts < (mRedRegionPts + 0.07))
		{
			mYellowRegionPts = mRedRegionPts + 0.07;
		}
		else
		{
			mYellowRegionPts = vtxPts;
		}
		blinkTimerFlg = true;
		mRedRegionPts = RedRegionLength;
		ZoneDetectRegion = RVC_ZONE_YELLOW;
		mIsDispRedZone = true;
		mIsDispYellowZone = true;
		mIsDispGreenZone = false;
		startBlinkTimerCnt(YellowBlkTimer);
	}
	else if ((mZone == RVC_ZONE_GREEN) && (YellowZoneLen < mSensorZoneRange && mSensorZoneRange <= GreenZoneLen))
	{
		vtxPts = (float)((mSensorZoneRange / (float)GreenZoneLen) * ((float)GreenRegionLength));
		if (vtxPts < (mYellowRegionPts + 0.07))
		{
			mGreenRegionPts = mYellowRegionPts + 0.07;
		}
		else
		{
			mGreenRegionPts = vtxPts;
		}
		blinkTimerFlg = true;
		mRedRegionPts = RedRegionLength;
		mYellowRegionPts = YellowRegionLength;
		ZoneDetectRegion = RVC_ZONE_GREEN;
		mIsDispRedZone = true;
		mIsDispYellowZone = true;
		mIsDispGreenZone = true;
		startBlinkTimerCnt(GreenBlkTimer);
	}
	else
	{
		mRedRegionPts = RedRegionLength;
		mYellowRegionPts = YellowRegionLength;
		mGreenRegionPts = GreenRegionLength;
		mIsDispRedZone = true;
		mIsDispYellowZone = true;
		mIsDispGreenZone = true;
		ZoneDetectRegion = RVC_ZONE_NONE;
		stopBlinkTimerCnt();
	}
	initDynamicOverlayVrtxPts();
}

/**
 * @fn setRearNoSensor
 * @brief
 * This method to config Overlay range based on Rear sensor no.
 * None
 */

/*
 void RvcOverLay::setRearNoSensor(unsigned short rearNoSensor)
{
//printf( "\n  RvcOverLay::setRearNoSensor rearNoSensor::%d , mRearNoSensor::%d >>>>> \n", rearNoSensor, mRearNoSensor);
	if( rearNoSensor != mRearNoSensor)
	{
		mRearNoSensor = rearNoSensor;
		if( (eRVC_ON == eCurrentRvcState)||(eRVC_VISIBLEON == eCurrentRvcState))
		{
			initOverlayProperties();
		}
	}
}
*/
/**
 * @fn setRvcImageRot
 * @brief
 * This method to display the screen based on rotate type.
 * None
 */
void RvcOverLay::setRvcImageRot(unsigned int /*imgRot*/)
{
	// Need to implement.
}

void RvcOverLay::initRvcCalibrationS220()
{

	TriWidth = 0.035;
	//EdgeHeightZ = 0.07; // old value 0.07  // TriWidth+0.01;
	//EdgeLength = 0.30;
	staticOverlay = 9.0f;
	mBlinkTimerCnt = 0;
	// To be removed.added  for calibaration.
	if (true == bl_calibration_Enabled)
	{
		RedRegionLength = mNormalRedRegionPts;
		YellowRegionLength = mNormalYellowRegionPts;
		GreenRegionLength = mNormalGreenRegionPts;
		if (0 == mRearNoSensor)
		{
			RedZoneLen = 40;
			YellowZoneLen = 80;
			GreenZoneLen = 120;
		}
		else
		{
			RedZoneLen = 50;
			YellowZoneLen = 100;
			GreenZoneLen = 170;
		}
	}
	else
	{
		if (0 == mRearNoSensor)
		{
			RedRegionLength = 0.18f;
			YellowRegionLength = 0.52f;
			GreenRegionLength = 0.91f;
			RedZoneLen = 40;
			YellowZoneLen = 80;
			GreenZoneLen = 120;
		}
		else
		{
			RedRegionLength = 0.37f;
			YellowRegionLength = 1.03f;
			GreenRegionLength = 1.6f;
			RedZoneLen = 50;
			YellowZoneLen = 100;
			GreenZoneLen = 170;
		}
	}
	mRedRegionPts = RedRegionLength;
	mYellowRegionPts = YellowRegionLength;
	mGreenRegionPts = GreenRegionLength;

	mGreenRightExtPts = 5.0f;
	mGreenLeftExtPts = 5.0f;

	mSensorZoneRange = 300;

	RedBlkTimer = 250;
	YellowBlkTimer = 500;
	GreenBlkTimer = 800;

	WHEELBASE = 2.80f;
	VEHICLE_WIDTH = 2.22f;

	REAR_OVERHANG = 1.2;

	CAMERA_HEIGHT = 1.0;
	NEAR = CAMERA_HEIGHT;

	CAMERA_FAR_VIEW = 8.0;
	FAR = CAMERA_FAR_VIEW;

	GL_VIEWPORT_X = 0;

	GL_VIEWPORT_Y = 0;

	centerEdge = 0.38;
	RIGHT_CURVE_START_POS_X = 1.16f;
	LEFT_CURVE_START_POS_X = -1.20f;
	GL_VIEWPORT_WIDTH = 1265;
	GL_VIEWPORT_HEIGHT = 910;
	mSRedRegionPts=0.9f;
	mSYellowRegionRPts=2.0f;
	mSYellowRegionLPts=2.1f;
	mSGreenRegionPts=4.3f;
	mGreenDynExtPts = 5.0f;
	greenRightExtL = 0.016;
	greenLeftExtL = 0.0485;
	greenRightExtR = 0.0445;
	greenLeftExtR = 0.016;
	centerVtxPts = 6;
	innerDSFactorL = -0.18;
	outerDSFactorL = 1.2;
	innerDSFactorR = 0.59;
	outerDSFactorR = 1.6;
	outerXoffsetCalibL = 0.0125;
	innerXoffsetCalibL = 0.007;
	innerXoffsetCalibR = 0.0057;
	outerXoffsetCalibR = 0.011;
	innerCurveCalibL = 0.00023;
	outerCurveCalibL = 0;
	innerCurveCalibR = 0.00023;
	outerCurveCalibR = 0;
	triWidthFactorL = 0.085;
	triWidthFactorR = 0.085;
	edgeHeightRed = 0.01;
	edgeHeightYellow = 0.08;



	xoffsetInner = 1.0;
	xoffsetOuter = 1.0;

	xoffsetInnerCali = 1.0;
	xoffsetOuterCali = 1.0;

	wideView = 0.0;
	offsetView = 1.0;
	rightOverlayFixoffset = 0.05; // old value 0.05 (0.35/5) >> 1.35, Max Z pts:5
	leftOverlayFixoffset = 0.03;  // old value 0.03
	isDisableOverlay = false;

	ALOGD("initRvcCalibration --S220");
}

void RvcOverLay::initRvcCalibrationW502()
{//W502

        TriWidth = 0.035;
        //EdgeHeightZ = 0.07; // old value 0.07  // TriWidth+0.01;
        //EdgeLength = 0.30;
        staticOverlay = 9.0f;
        mBlinkTimerCnt = 0;
        // To be removed.added  for calibaration.
        if (true == bl_calibration_Enabled)
        {
                RedRegionLength = mNormalRedRegionPts;
                YellowRegionLength = mNormalYellowRegionPts;
                GreenRegionLength = mNormalGreenRegionPts;
                if (0 == mRearNoSensor)
                {
                        RedZoneLen = 40;
                        YellowZoneLen = 80;
                        GreenZoneLen = 120;
                }
                else
                {
                        RedZoneLen = 50;
                        YellowZoneLen = 100;
                        GreenZoneLen = 170;
                }
        }
        else
        {
                if (0 == mRearNoSensor)
                {
                        RedRegionLength = 0.18f;
                        YellowRegionLength = 0.52f;
                        GreenRegionLength = 0.91f;
                        RedZoneLen = 40;
                        YellowZoneLen = 80;
                        GreenZoneLen = 120;
                }
                else
                {
                        RedRegionLength = 0.37f;
                        YellowRegionLength = 1.03f;
                        GreenRegionLength = 1.6f;
                        RedZoneLen = 50;
                        YellowZoneLen = 100;
                        GreenZoneLen = 170;
                }
        }
        mRedRegionPts = RedRegionLength;
        mYellowRegionPts = YellowRegionLength;
        mGreenRegionPts = GreenRegionLength;

        mGreenRightExtPts = 5.0f;
        mGreenLeftExtPts = 5.0f;

        mSensorZoneRange = 300;

        RedBlkTimer = 250;
        YellowBlkTimer = 500;
        GreenBlkTimer = 800;

        WHEELBASE = 2.80f;
        VEHICLE_WIDTH = 2.22f;

        REAR_OVERHANG = 1.2;

        CAMERA_HEIGHT = 1.0;
        NEAR = CAMERA_HEIGHT;

        CAMERA_FAR_VIEW = 8.0;
        FAR = CAMERA_FAR_VIEW;

        GL_VIEWPORT_X = 0;

        GL_VIEWPORT_Y = 0;

	if(FVC){ //FVC
            centerEdge = 0.30;
            RIGHT_CURVE_START_POS_X = 0.90f;
            LEFT_CURVE_START_POS_X = -0.83f;
            GL_VIEWPORT_WIDTH = 1260;
            GL_VIEWPORT_HEIGHT = 562;
            mSRedRegionPts=0.1f;
            mSYellowRegionRPts=0.6f;
            mSYellowRegionLPts=0.6f;
            mSGreenRegionPts=1.8f;
            mGreenDynExtPts = 5.0f;
            greenRightExtL = -0.0495;//0.016;
            greenLeftExtL = 0.0367;//0.0485;
            greenRightExtR = 0.0342;//0.0445;
            greenLeftExtR = -0.0495;//0.016;
            centerVtxPts = 2;
            innerDSFactorL = 0.00064;//3.2;//-0.18;
            outerDSFactorL = 0.00093;//5.4;
            innerDSFactorR = 0.00066;//3.3;//0.59;
            outerDSFactorR = 0.00094;//5.2;//1.6;
            outerXoffsetCalibL = 0.045;//0.0125;
            innerXoffsetCalibL = 0.055;//0.007;
            innerXoffsetCalibR = 0.061;//0.0057;
            outerXoffsetCalibR = 0.051;//0.011;
            innerCurveCalibL = 0.0044;//0.00023;
            outerCurveCalibL = 0.00092;//0;
            innerCurveCalibR = 0.0044;//0.00023;
            outerCurveCalibR = 0.00092;//0;
            triWidthFactorL = 0.219;
            triWidthFactorR = 0.219;
            edgeHeightRed = 0.045;
            edgeHeightYellow = 0.06;
	} else { //RVC
	    centerEdge = 0.30;
            RIGHT_CURVE_START_POS_X = 0.89f;
            LEFT_CURVE_START_POS_X = -0.87f;
            GL_VIEWPORT_WIDTH = 1260;
            GL_VIEWPORT_HEIGHT = 710;
            mSRedRegionPts=0.3f;
            mSYellowRegionRPts=0.7f;
            mSYellowRegionLPts=0.7f;
            mSGreenRegionPts=1.7f;
            mGreenDynExtPts = 5.0f;
            greenRightExtL = -0.0437;//0.016;
            greenLeftExtL = 0.0657;//0.0485;
            greenRightExtR = 0.0629;//0.0445;
            greenLeftExtR = -0.0343;//0.016;
            centerVtxPts = 2;
            innerDSFactorL = 2.6;//-0.18;
            outerDSFactorL = 0.9;//1.2;
            innerDSFactorR = 3.0;//0.59;
            outerDSFactorR = 1.0;//1.6;
            outerXoffsetCalibL = 0.0565;//0.0125;
            innerXoffsetCalibL = 0.0583;//0.007;
            innerXoffsetCalibR = 0.0402;//0.0057;
            outerXoffsetCalibR = 0.0357;
            innerCurveCalibL = 0.00031;//0.00023;
            outerCurveCalibL = 0.000048;//0;
            innerCurveCalibR = 0.00045;//0.00023;
            outerCurveCalibR = 0.00021;//0;
            triWidthFactorL = 1;//0.085;
            triWidthFactorR = 1;//0.085;
            edgeHeightRed = 0.05;
            edgeHeightYellow = 0.05;
	}



        xoffsetInner = 1.0;
        xoffsetOuter = 1.0;

        xoffsetInnerCali = 1.0;
        xoffsetOuterCali = 1.0;

        wideView = 0.0;
        offsetView = 1.0;
        rightOverlayFixoffset = 0.05; // old value 0.05 (0.35/5) >> 1.35, Max Z pts:5
        leftOverlayFixoffset = 0.03;  // old value 0.03
        isDisableOverlay = false;

        ALOGD("initRvcCalibration --W502");
}


void RvcOverLay::initRvcCalibrationS237()
{

	TriWidth = 0.035;
	//EdgeHeightZ = 0.07; // old value 0.07  // TriWidth+0.01;
	//EdgeLength = 0.30;
	staticOverlay = 9.0f;
	mBlinkTimerCnt = 0;
	// To be removed.added  for calibaration.
	if (true == bl_calibration_Enabled)
	{
		RedRegionLength = mNormalRedRegionPts;
		YellowRegionLength = mNormalYellowRegionPts;
		GreenRegionLength = mNormalGreenRegionPts;
		if (0 == mRearNoSensor)
		{
			RedZoneLen = 40;
			YellowZoneLen = 80;
			GreenZoneLen = 120;
		}
		else
		{
			RedZoneLen = 50;
			YellowZoneLen = 100;
			GreenZoneLen = 170;
		}
	}
	else
	{
		if (0 == mRearNoSensor)
		{
			RedRegionLength = 0.18f;
			YellowRegionLength = 0.52f;
			GreenRegionLength = 0.91f;
			RedZoneLen = 40;
			YellowZoneLen = 80;
			GreenZoneLen = 120;
		}
		else
		{
			RedRegionLength = 0.37f;
			YellowRegionLength = 1.03f;
			GreenRegionLength = 1.6f;
			RedZoneLen = 50;
			YellowZoneLen = 100;
			GreenZoneLen = 170;
		}
	}
	mRedRegionPts = RedRegionLength;
	mYellowRegionPts = YellowRegionLength;
	mGreenRegionPts = GreenRegionLength;

	mGreenRightExtPts = 5.0f;
	mGreenLeftExtPts = 5.0f;

	mSensorZoneRange = 300;

	RedBlkTimer = 250;
	YellowBlkTimer = 500;
	GreenBlkTimer = 800;

	WHEELBASE = 2.80f;
	VEHICLE_WIDTH = 2.22f;

	REAR_OVERHANG = 1.2;

	CAMERA_HEIGHT = 1.0;
	NEAR = CAMERA_HEIGHT;

	CAMERA_FAR_VIEW = 8.0;
	FAR = CAMERA_FAR_VIEW;

	GL_VIEWPORT_X = 0;

	GL_VIEWPORT_Y = 0;


	centerEdge = 0.30;
	RIGHT_CURVE_START_POS_X = 0.782f;
	LEFT_CURVE_START_POS_X = -0.765f;
	GL_VIEWPORT_WIDTH = 1215;
 	GL_VIEWPORT_HEIGHT = 957;
	mSRedRegionPts=0.300f;
	mSYellowRegionRPts=0.9009f;
	mSYellowRegionLPts=0.8998f;
	mSGreenRegionPts=2.2f;
	mGreenDynExtPts = 4.0f;
	greenRightExtL = 0.016;
	greenLeftExtL = 0.060;
	greenRightExtR = 0.0605;
	greenLeftExtR = 0.014;
	centerVtxPts = 2;
	innerDSFactorL = 0.25;
	outerDSFactorL = 0.6;
	innerDSFactorR = 0.6;
	outerDSFactorR = 1.1;
	outerXoffsetCalibL = 0.0255;
	innerXoffsetCalibL = 0.020;
	innerXoffsetCalibR = 0.0335;
	outerXoffsetCalibR = 0.032;
	innerCurveCalibL = 0.00043;
	outerCurveCalibL = 0.000091;
	innerCurveCalibR = 0.00038;
	outerCurveCalibR = 0.000073;
	triWidthFactorL = 0.085;
	triWidthFactorR = 0.105;
	edgeHeightRed = 0.04;
	edgeHeightYellow = 0.06;

	xoffsetInner = 1.0;
	xoffsetOuter = 1.0;

	xoffsetInnerCali = 1.0;
	xoffsetOuterCali = 1.0;

	wideView = 0.0;
	offsetView = 1.0;
	rightOverlayFixoffset = 0.05; // old value 0.05 (0.35/5) >> 1.35, Max Z pts:5
	leftOverlayFixoffset = 0.03;  // old value 0.03
	isDisableOverlay = false;

	ALOGD("initRvcCalibration --S237");
}
void RvcOverLay::initRvcCalibrationW618()
{

	TriWidth = 0.025;
	EdgeHeightZ = 0.045; // old value 0.07  // TriWidth+0.01;
	//EdgeLength = 0.30;
	staticOverlay = 8.0f;//9.0f;
	mBlinkTimerCnt = 0;
	// To be removed.added  for calibaration.
	if (true == bl_calibration_Enabled)
	{
		RedRegionLength = mNormalRedRegionPts;
		YellowRegionLength = mNormalYellowRegionPts;
		GreenRegionLength = mNormalGreenRegionPts;
		if (0 == mRearNoSensor)
		{
			RedZoneLen = 40;
			YellowZoneLen = 80;
			GreenZoneLen = 120;
		}
		else
		{
			RedZoneLen = 50;
			YellowZoneLen = 100;
			GreenZoneLen = 170;
		}
	}
	else
	{
		if (0 == mRearNoSensor)
		{
			RedRegionLength = 0.18f;
			YellowRegionLength = 0.52f;
			GreenRegionLength = 0.91f;
			RedZoneLen = 40;
			YellowZoneLen = 80;
			GreenZoneLen = 120;
		}
		else
		{
			RedRegionLength = 0.37f;
			YellowRegionLength = 1.03f;
			GreenRegionLength = 1.6f;
			RedZoneLen = 50;
			YellowZoneLen = 100;
			GreenZoneLen = 170;
		}
	}

	YellowRegionLength=0;

	mRedRegionPts = RedRegionLength;
	mYellowRegionPts = YellowRegionLength;
	mGreenRegionPts = GreenRegionLength;

	mGreenRightExtPts = 5.0f;
	mGreenLeftExtPts = 5.0f;

	mSensorZoneRange = 300;

	RedBlkTimer = 250;
	YellowBlkTimer = 500;
	GreenBlkTimer = 800;

	WHEELBASE = 2.80f;
	VEHICLE_WIDTH = 2.22f;

	REAR_OVERHANG = 1.2;

	CAMERA_HEIGHT = 1.0;
	NEAR = CAMERA_HEIGHT;

	CAMERA_FAR_VIEW = 8.0;
	FAR = CAMERA_FAR_VIEW;

	GL_VIEWPORT_X = 0;

	GL_VIEWPORT_Y = 0;

	centerEdge = 0.38;
	RIGHT_CURVE_START_POS_X = 0.868f;
	LEFT_CURVE_START_POS_X = -0.73f;
	GL_VIEWPORT_WIDTH = 1255;
	GL_VIEWPORT_HEIGHT = 840;
	mSRedRegionPts=0.3f;
	mSYellowRegionRPts=1.0f;
	mSYellowRegionLPts=1.1f;
	mSGreenRegionPts=2.35f;
	mGreenDynExtPts = 3.7f;
	greenRightExtL = 0.03;
	greenLeftExtL = 0.035;
	greenRightExtR = 0.040;
	greenLeftExtR = 0.025;
	centerVtxPts = 6;
	innerDSFactorL = 0.95;
	outerDSFactorL = 0.90;
	innerDSFactorR = 1.1;
	outerDSFactorR = 0.9;
	outerXoffsetCalibL = 0.022;
	innerXoffsetCalibL = 0.013;
	innerXoffsetCalibR = 0.032;
	outerXoffsetCalibR = 0.030;
	innerCurveCalibL = 0.00058;
	outerCurveCalibL = 0.00020;
	innerCurveCalibR = 0.00045;
	outerCurveCalibR = 0.00014;
	triWidthFactorL = 0.090;
	triWidthFactorR = 0.090;
	edgeHeightRed = 0.00;
	edgeHeightYellow = 0.00;



	xoffsetInner = 1.0;
	xoffsetOuter = 1.0;

	xoffsetInnerCali = 1.0;
	xoffsetOuterCali = 1.0;

	wideView = 0.0;
	offsetView = 1.0;
	rightOverlayFixoffset = 0.05; // old value 0.05 (0.35/5) >> 1.35, Max Z pts:5
	leftOverlayFixoffset = 0.03;  // old value 0.03
	isDisableOverlay = false;

	ALOGD("initRvcCalibration --W618");
}

/*
void RvcOverLay::setRvcCalibration(unsigned short dataid, unsigned int calibdata)
{
//std::cout<<"RvcOverLay::setRvcCalibration dataid::" <<dataid <<" calibdata::"<< calibdata<<std::endl;
//	TRC_DBG( RvcAppOverlayPts, "RvcOverLay::setRvcCalibration dataid::%d, calibdata::%d ", dataid, calibdata);
	switch(dataid) {
		case RVC_Cali_Oly_TriWidth:
			TriWidth = float(calibdata)/100;
//printf("\n Overlay Triangle Width ::%f \n", TriWidth);
			initStaticOverlayVrtxPts();
			initDynamicOverlayVrtxPts();
		   break;

		case RVC_Cali_Oly_EdgeHeightZ:
			EdgeHeightZ = (float)calibdata/100;
//printf("\n Overlay Edge HeightZ ::%f \n", EdgeHeightZ);
			initDynamicOverlayVrtxPts();
		   break;

		case RVC_Cali_Oly_EdgeLength:
			EdgeLength = (float)calibdata/100;
//printf("\n Overlay Edge Length ::%f \n", EdgeLength);
			initDynamicOverlayVrtxPts();
			break;

		case RVC_Cali_Oly_StaticLength:
			staticOverlay = (float)calibdata/100;
//printf("\n static Overlay Length ::%f \n", staticOverlay);
			initStaticOverlayVrtxPts();
			initDynamicOverlayVrtxPts();
			break;

		case RVC_Cali_Oly_RedRegionLength:
			bl_calibration_Enabled = true;
			RedRegionLength = (float)calibdata/100;
			mRedRegionPts = RedRegionLength;
			if(2 == dispPattern)
			{
				mWideRedRegionPts = mRedRegionPts;
			}
			else
			{
				mNormalRedRegionPts = mRedRegionPts;
			}
//printf("\n Red Region Length ::%f \n", mRedRegionPts);
			initDynamicOverlayVrtxPts();
		   break;

		case RVC_Cali_Oly_YellowRegionLength:
			bl_calibration_Enabled = true;
			YellowRegionLength = (float)calibdata/100;
			mYellowRegionPts = YellowRegionLength;
			if(2 == dispPattern)
			{
				mWideYellowRegionPts = YellowRegionLength;
			}
			else
			{
				mNormalYellowRegionPts = YellowRegionLength;
			}
//printf("\n Yellow Region Length ::%f \n", mYellowRegionPts);
			initDynamicOverlayVrtxPts();
		   break;

		case RVC_Cali_Oly_GreenRegionLength:
			bl_calibration_Enabled = true;
			GreenRegionLength = (float)calibdata/100;
			mGreenRegionPts = GreenRegionLength;
			mGreenRightExtPts = GreenRegionLength;
			mGreenLeftExtPts = GreenRegionLength;
//printf("\n Green Region Length ::%f \n", mGreenRegionPts);
			if(2 == dispPattern)
			{
				mWideGreenRegionPts = GreenRegionLength;
			}
			else
			{
				mNormalGreenRegionPts = GreenRegionLength;
			}
			initDynamicOverlayVrtxPts();
		   break;

		case RVC_Cali_Oly_RightCurveStartPt:
			RIGHT_CURVE_START_POS_X = (float)calibdata/100;
//printf("\n Right Curve start point ::%f \n", RIGHT_CURVE_START_POS_X);
			initDynamicOverlayVrtxPts();
		   break;
		case RVC_Cali_Oly_LeftCurveStartPt:
			LEFT_CURVE_START_POS_X = -((float)calibdata/100);
//printf("\n Left Curve start point ::%f \n", LEFT_CURVE_START_POS_X);
			initDynamicOverlayVrtxPts();
		   break;

		case RVC_Cali_Oly_ObstDtedLength:
			mSensorZoneRange = calibdata;
//printf("\n RVC_ZONE_YELLOW Data::%d \n", calibdata);
			setZoneDetectRange(calibdata);
		   break;

		case RVC_Cali_Oly_ObstRedLength:
		//	RedZoneLen = calibdata;
//printf("\n Red region obstacle length ::%d \n", calibdata);
			setZoneDetectRange(calibdata);
		   break;

		case RVC_Cali_Oly_ObstYellowLength:
//	   		YellowZoneLen = calibdata;
//printf("\n Yellow region obstacle length ::%d \n", YellowZoneLen);
//			setZoneDetectRange(RVC_ZONE_YELLOW, mSensorZoneRange);
			GreenRegionLength = (float)calibdata/100;
			mGreenLeftExtPts = GreenRegionLength;
//printf("\n Green left Region Length ::%f \n", mGreenLeftExtPts);
	initDynamicOverlayVrtxPts();
		   break;

		case RVC_Cali_Oly_ObstGreenLength:
//	   		GreenZoneLen = calibdata;
//printf("\n Green region obstacle length ::%d \n", GreenZoneLen);
//			setZoneDetectRange(RVC_ZONE_GREEN, mSensorZoneRange);
			GreenRegionLength = (float)calibdata/100;
			mGreenRightExtPts = GreenRegionLength;
//printf("\n Green Right Region Length ::%f \n", mGreenRightExtPts);
	initDynamicOverlayVrtxPts();
		   break;

		case RVC_Cali_Oly_RedBlinkTimer:
		//	RedBlkTimer = calibdata;
			xoffsetInnerCali = float(calibdata)/100;
//printf("\n X offset Inner::%f \n", xoffsetInnerCali);
		initDynamicOverlayVrtxPts();
		   break;

		case RVC_Cali_Oly_YellowBlinkTimer:
			//YellowBlkTimer = calibdata;
			xoffsetOuterCali = float(calibdata)/100;
//printf("\n X offset Inner::%f \n", xoffsetOuterCali);
		initDynamicOverlayVrtxPts();
		   break;

		case RVC_Cali_Oly_GreenBlinkTimer:
		//	GreenBlkTimer = calibdata;
//printf("\n Green region RVC_ZONE_GREEN ::%d \n", calibdata);
		setZoneDetectRange(calibdata);
		   break;
///
	   case RVC_Cali_Oly_WHEELBASE:
	//		WHEELBASE = ((float)calibdata/100);
	//		wideView = ((float)calibdata/100);



*/
void RvcOverLay::startBlinkTimerCnt(unsigned int blinkCnt)
{
	mBlinkTimerCnt = blinkCnt;
	timerCntEnableFlg = true;
}

void RvcOverLay::stopBlinkTimerCnt()
{
	timerCnt = 0;
	timerCntEnableFlg = false;
}

void RvcOverLay::deleteResourse()
{
	
		glDeleteProgram(mStaticOverlayPrgObject);
		ALOGD("guidance deleteResourse");
}
