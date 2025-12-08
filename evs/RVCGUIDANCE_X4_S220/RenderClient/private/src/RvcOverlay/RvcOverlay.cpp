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

bool greenRExtFlg = false;
bool greenLExtFlg = false;
float staticOffset = 0.0f;
extern int Variant = 0;//Initializing it here inorder to resolve the linking issue at compile time with SystemRVCAnim. cpp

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
	shiftFactor = 0;
	bl_calibration_Enabled = false;
	mNormalRedRegionPts = 0.37f;
	mNormalYellowRegionPts = 0.85f;
	mNormalGreenRegionPts = 1.6f;
	mWideRedRegionPts = 0.42f;
	mWideYellowRegionPts = 0.92f;
	mWideGreenRegionPts = 1.80f;

	mRearNoSensor = 2;
	mRedRegionPts = 0.45f;
	mYellowRegionPts = 0.90f;
	mGreenRegionPts = 2.60f;

	mGreenRightExtPts = 12.0f;
	mGreenLeftExtPts = 12.0f;

	TriWidth = 0.03;	
	EdgeHeightZ = 0.06; // TriWidth+0.01;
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

	RIGHT_CURVE_START_POS_X = 1.05f; // 1.1- normal
	LEFT_CURVE_START_POS_X = -1.05f;
	rightOverlayFixoffset = 0.05; // old value 0.05 // (0.35/5) >> 1.35, Max Z pts:5
	leftOverlayFixoffset = 0.03;  // old value 0.03
	isDisableOverlay = false;
	// eCurrentRvcState = eRVC_IDLE;
	timerCntEnableFlg = false;
	timerCnt = 0;
	//  init();
	//
	if (Variant==9){
		mWideRedRegionPts = 0.40f;
		mRedRegionPts = 0.43f;
		mGreenRightExtPts = 7.0f;
		mGreenLeftExtPts = 7.0f;

		TriWidth = 0.080;
		EdgeHeightZ = 0.08; // TriWidth+0.01;
		EdgeLength = 0.05;
		RIGHT_CURVE_START_POS_X = 1.1f; // 1.1- normal
		LEFT_CURVE_START_POS_X = -1.1f;
		initRvcCalibration_punch();
	}
	else if (Variant==16 || Variant ==18){
        	mWideRedRegionPts = 0.40f;
                mRedRegionPts = 0.43f;
                mGreenRightExtPts = 7.0f;
                mGreenLeftExtPts = 7.0f;
		initRvcCalibration_tigor();
	}
	else if (Variant==15 || Variant==17){
		mWideRedRegionPts = 0.40f;
                mRedRegionPts = 0.43f;
                mGreenRightExtPts = 7.0f;
                mGreenLeftExtPts = 7.0f;
                initRvcCalibration_tiago();
	}
	else {
		initRvcCalibration();
	}
	ALOGD("rvcoverlay default constructor");
}

void RvcOverLay::initconfigfile(int RvcOverlaytype,int RvcCamcalib)
{
	ALOGD("RVCGuidance initconfigfile");
  configstaticorDynamicGuidance=RvcOverlaytype;
  configRvcCamcalib=RvcCamcalib;
 	ALOGD("RVCGuidance initconfigfile configstaticorDynamicGuidance %d=, configRvcCamcalib%d=",configstaticorDynamicGuidance,configRvcCamcalib);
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

  if (Variant ==9){
	  initRvcCalibration_punch();
	  initStaticOverlayVrtxPts_punch();
	  initDynamicOverlayVrtxPts_punch();
  }
  else if (Variant==16 ||Variant==18){
	  initRvcCalibration_tigor();
	  initStaticOverlayVrtxPts_tigor();
          initDynamicOverlayVrtxPts_tigor();
  }
  else if (Variant==15 || Variant==17){
          initRvcCalibration_tiago();
          initStaticOverlayVrtxPts_tiago();
          initDynamicOverlayVrtxPts_tiago();
  }
  else {
	  initRvcCalibration();
	  initStaticOverlayVrtxPts();
  	  initDynamicOverlayVrtxPts();
	// setZoneDetectRange(mZoneRange);
  }
	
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
	ALOGV("RVCGuidance generateViewMatrix func and initOverlayWindow blend called");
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
	float farviewshift = 0.00f;
	for (i = 0; i < TOTAL_NO_OF_STATIC_POINTS; i++)
	{
		if (line_point > 2.0) {
/*
                        if (farviewshift >= 1.5){
				farviewshift = 1.5;

                        }
                        else {
			*/
				farviewshift += 0.03;
                        //}
                }      

		mCurvepts_Right[i][2] = line_point;
		mCurvepts_Right[i][0] = RIGHT_CURVE_START_POS_X + (rightOverlayFixoffset * mCurvepts_Right[i][2]) - farviewshift;

		mCurvepts_Left[i][2] = line_point;
		mCurvepts_Left[i][0] = LEFT_CURVE_START_POS_X - (leftOverlayFixoffset * mCurvepts_Left[i][2]) + farviewshift;

		// Set the next vertex point z Co-ordinates.
		if (line_point <= staticOverlay)
		{
			mStaticpts++;
			line_point += LINE_RESOLUTION_STAT;
		}

	}
	// Set static overlay vertex points.
	mStRpts = convertTriangleFormat(mCurvepts_Right, mCurveTriange_StaticRight, mStaticpts, false, true ,0);
	mStLpts = convertTriangleFormat(mCurvepts_Left, mCurveTriange_StaticLeft, mStaticpts, false, false,0);

	ALOGV("RVCGuidance called x4 static vertics");
}
void RvcOverLay::initStaticOverlayVrtxPts_tigor()
{
	int i;
	float line_point;

	line_point = 0.00f;

	mStRpts = 0;
	mStLpts = 0;
	mStaticpts = 0;

	GLfloat TriWidthStatic = 0.052;

	memset(mCurvepts_Right, 0, sizeof(mCurvepts_Right));
	memset(mCurvepts_Left, 0, sizeof(mCurvepts_Left));

	memset(mCurveTriange_StaticRight, 0, sizeof(mCurveTriange_StaticRight));
	memset(mCurveTriange_StaticLeft, 0, sizeof(mCurveTriange_StaticLeft));

	/* calculate vertexes points for the curve points */
	float farviewshift = 0.00f;
	for (i = 0; i < TOTAL_NO_OF_STATIC_POINTS; i++)
	{
		if (line_point > 1.5) {
/*
                        if (farviewshift >= 1.5){
				farviewshift = 1.5;

                        }
                        else {
			*/
				//farviewshift += 0.03;
				//farviewshift += 0.0222;
				farviewshift += 0.011;
                        //}
                }

		mCurvepts_Right[i][2] = line_point;
		mCurvepts_Right[i][0] = RIGHT_CURVE_START_POS_X + (rightOverlayFixoffset * mCurvepts_Right[i][2]) - farviewshift;


		mCurvepts_Left[i][2] = line_point;
		mCurvepts_Left[i][0] = (LEFT_CURVE_START_POS_X) - (leftOverlayFixoffset * mCurvepts_Left[i][2]) + farviewshift ;

		// Set the next vertex point z Co-ordinates.
		if (line_point <= staticOverlay)
		{
			mStaticpts++;
			line_point += LINE_RESOLUTION_STAT;
		}

	}
	// Set static overlay vertex points.
	mStRpts = convertTriangleFormat_punch(mCurvepts_Right, mCurveTriange_StaticRight, mStaticpts, false, true ,0,false,TriWidthStatic);
	mStLpts = convertTriangleFormat_punch(mCurvepts_Left, mCurveTriange_StaticLeft, mStaticpts, false, false,0,false,TriWidthStatic);

	ALOGV("RVCGuidance called x4-Tigor static vertics");
}

void RvcOverLay::initStaticOverlayVrtxPts_punch()
{
	//	TRC_DBG( RvcAppOverlayPts, "RvcOverLay::initOverlayVrtxPts_punch is Entered");
	int i;
	float line_point;

	line_point = 0.00f;

	mStRpts = 0;
	mStLpts = 0;
	mStaticpts = 0;

	GLfloat TriWidthStatic = 0.055; 

	memset(mCurvepts_Right, 0, sizeof(mCurvepts_Right));
	memset(mCurvepts_Left, 0, sizeof(mCurvepts_Left));

	memset(mCurveTriange_StaticRight, 0, sizeof(mCurveTriange_StaticRight));
	memset(mCurveTriange_StaticLeft, 0, sizeof(mCurveTriange_StaticLeft));

	/* calculate vertexes points for the curve points */
	float farviewshift = 0.00f;
	for (i = 0; i < TOTAL_NO_OF_STATIC_POINTS; i++)
	{
		if (line_point > 1.5) {
/*
                        if (farviewshift >= 1.5){
				farviewshift = 1.5;

                        }
                        else {
			*/
				//farviewshift += 0.03;
				//farviewshift += 0.0222;
				farviewshift += 0.016;
                        //}
                }      

		mCurvepts_Right[i][2] = line_point;
		mCurvepts_Right[i][0] = RIGHT_CURVE_START_POS_X + (rightOverlayFixoffset * mCurvepts_Right[i][2]) - farviewshift;


		mCurvepts_Left[i][2] = line_point;
		mCurvepts_Left[i][0] = (LEFT_CURVE_START_POS_X-0.01) - (leftOverlayFixoffset * mCurvepts_Left[i][2]) + farviewshift + 0.004;

		// Set the next vertex point z Co-ordinates.
		if (line_point <= staticOverlay)
		{
			mStaticpts++;
			line_point += LINE_RESOLUTION_STAT;
		}

	}
	// Set static overlay vertex points.
	mStRpts = convertTriangleFormat_punch(mCurvepts_Right, mCurveTriange_StaticRight, mStaticpts, false, true ,0,false,TriWidthStatic);
	mStLpts = convertTriangleFormat_punch(mCurvepts_Left, mCurveTriange_StaticLeft, mStaticpts, false, false,0,false,TriWidthStatic);

	ALOGV("RVCGuidance called x4-Punch static vertics");
}

void RvcOverLay::initStaticOverlayVrtxPts_tiago()
{
	//	TRC_DBG( RvcAppOverlayPts, "RvcOverLay::initOverlayVrtxPts_punch is Entered");
	int i;
	float line_point;

	line_point = 0.00f;

	mStRpts = 0;
	mStLpts = 0;
	mStaticpts = 0;

	GLfloat TriWidthStatic = 0.055; 

	memset(mCurvepts_Right, 0, sizeof(mCurvepts_Right));
	memset(mCurvepts_Left, 0, sizeof(mCurvepts_Left));

	memset(mCurveTriange_StaticRight, 0, sizeof(mCurveTriange_StaticRight));
	memset(mCurveTriange_StaticLeft, 0, sizeof(mCurveTriange_StaticLeft));

	/* calculate vertexes points for the curve points */
	float farviewshift = 0.00f;
	
	for (i = 0; i < TOTAL_NO_OF_STATIC_POINTS; i++)
	{
		if (line_point > 1.5) {
			farviewshift += 0.010;
                }

		if (line_point > 3.1){
			farviewshift += 0.009;
		}	

		mCurvepts_Right[i][2] = line_point;
		mCurvepts_Right[i][0] = RIGHT_CURVE_START_POS_X + (rightOverlayFixoffset * mCurvepts_Right[i][2]) - farviewshift;


		mCurvepts_Left[i][2] = line_point;
		mCurvepts_Left[i][0] = (LEFT_CURVE_START_POS_X-0.01) - (leftOverlayFixoffset * mCurvepts_Left[i][2]) + farviewshift + 0.010;

		// Set the next vertex point z Co-ordinates.
		if (line_point <= staticOverlay)
		{
			mStaticpts++;
			line_point += LINE_RESOLUTION_STAT;
		}

	}
	// Set static overlay vertex points.
	mStRpts = convertTriangleFormat_punch(mCurvepts_Right, mCurveTriange_StaticRight, mStaticpts, false, true ,0,false,TriWidthStatic);
	mStLpts = convertTriangleFormat_punch(mCurvepts_Left, mCurveTriange_StaticLeft, mStaticpts, false, false,0,false,TriWidthStatic);

	ALOGV("RVCGuidance called x4-Tiago static vertics");
}
void RvcOverLay::initDynamicOverlayVrtxPts_tigor()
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

     //Code to read from file and tune
     /*
     std::ifstream inputFile("/data/res_left.txt");
     // Check if the file opened successfully
     if (!inputFile) {
         std::cerr << "Error opening file!" << std::endl;
         //return 1; // Exit with an error code
     }

     // Declare variables to hold the integers
     float val1,val2,val3,val4;

     // Read integers from the file and assign to variables
     inputFile >> val1>>val2>>val3>>val4;

     // Check if the reading was successful
     if (inputFile.fail()) {
         std::cerr << "Error reading integers from file!" << std::endl;
         //return 1; // Exit with an error code
     }

     // Output the values assigned to variables

     // Close the file
     inputFile.close();

     */

	//Dynamic Guidelines Shift -- Change in Start Postion
	if(shiftFactor > 600){ //  left side
		dynamicShift = ((shiftFactor-600)*2) / 100;
		dynamicShift = -((float)(dynamicShift/100));
		innerdynamicShift = (dynamicShift * 0.30);
		outerdynamicShift = dynamicShift * 0.30;
	        if(shiftFactor > 990){
		    leftFarView = false;
		    rightFarView = true;
		    fVal = 0.085;
		} else {
		    leftFarView = false;
                    rightFarView = false;
		}
	} else {  //  right side
		dynamicShift = ((600-shiftFactor)*2) / 100;
		dynamicShift = (float)(dynamicShift/100);
		innerdynamicShift = dynamicShift * 0.30;
		outerdynamicShift = dynamicShift * 0.30;
		if(shiftFactor < 80){
		    leftFarView = true;
                    rightFarView = false;
		    //fVal = 0.085;
                } else {
                    leftFarView = false;
                    rightFarView = false;
                }
	}

	/* calculate Red region vertexes points for the curve points */
	//ALOGE("Tyre angle is %f",fTyreAngle);
	float line_point = 0.0;
	if (fTyreAngle != 0)
	{
		outerCurveFixoffset = 0; //TBD

		if (fTyreAngle > 0)
		{
			/* if angle is positive, left is the inner curve */
			if(shiftFactor > 600 && shiftFactor < 608){
				fTyreAngle = 0.23378;
				xoffsetRight =  (xoffsetOuter *2.652) ;//- (fTyreAngle-0.17294);//0.553150;//xoffsetRight = xoffsetOuter * (fTyreAngle * 0.011);
				xoffsetLeft = -(xoffsetInner *2.652) ;//+ (fTyreAngle-0.17294);//1.083624;//xoffsetLeft = xoffsetInner * (fTyreAngle * 0.004);
				mGreenRightExtPts = 8.3 - (fTyreAngle * 0.623);
                        	mGreenLeftExtPts = 8.3 - (fTyreAngle * 0.623);
				innerCurveFixoffset = 0;
				outerCurveFixoffset = 0;
			} else if(shiftFactor < 640){
				xoffsetRight = (xoffsetOuter * 1.526) - ((shiftFactor-604)*0.031);//xoffsetOuter * (fTyreAngle * 0.011);
				xoffsetLeft = xoffsetInner * (fTyreAngle * 0.004);
				mGreenRightExtPts = 7.0 - (fTyreAngle * 0.07);//(fTyreAngle * 0.011);
                                mGreenLeftExtPts = 7.0 - (fTyreAngle * 0.127);//(fTyreAngle * 0.004);
				outerCurveFixoffset = (shiftFactor-600) * 0.00022;
                                innerCurveFixoffset = (shiftFactor-600) * 0.00036;
			} else if(shiftFactor < 750){
                                xoffsetRight = (xoffsetOuter *0.26);//xoffsetOuter * (fTyreAngle * 0.011);
                                xoffsetLeft = xoffsetInner * (fTyreAngle * 0.004);
                                mGreenRightExtPts = 7.5 - (fTyreAngle * 0.07);
                                mGreenLeftExtPts = 7.5 - (fTyreAngle * 0.127);
                                innerCurveFixoffset = (shiftFactor-600) * 0.00036;
				outerCurveFixoffset = (shiftFactor-600) * 0.00022;
                        } else if(shiftFactor < 900){
                                xoffsetRight = (xoffsetOuter *0.26);// - ((shiftFactor-645)*0.03);//xoffsetOuter * (fTyreAngle * 0.011);
                                xoffsetLeft = xoffsetInner * (fTyreAngle * 0.0065);
                                mGreenRightExtPts = 7.5 - (fTyreAngle * 0.07);
                                mGreenLeftExtPts = 7.5 - (fTyreAngle * 0.127);
                                innerCurveFixoffset = (shiftFactor-600) * 0.00036;
				outerCurveFixoffset = (shiftFactor-600) * 0.00022;
			} else if(shiftFactor < 1000){
                                xoffsetRight = (xoffsetOuter *0.26);//xoffsetOuter * (fTyreAngle * 0.011);
                                xoffsetLeft = xoffsetInner * (fTyreAngle * 0.0077);
                                mGreenRightExtPts = 7.5 - (fTyreAngle * 0.07);
                                mGreenLeftExtPts = 7.35 - (fTyreAngle * 0.127);
                                innerCurveFixoffset = (shiftFactor-600) * 0.00036;
				outerCurveFixoffset = (shiftFactor-600) * 0.00022;
                        } else {
				xoffsetRight = (xoffsetOuter *0.26);//xoffsetOuter * (fTyreAngle * 0.011);
                                xoffsetLeft = xoffsetInner * (fTyreAngle * 0.0073);
                                mGreenRightExtPts = 8.1 - (fTyreAngle * 0.07);
                                mGreenLeftExtPts = 7.58 - (fTyreAngle * 0.126);
                                innerCurveFixoffset = (shiftFactor-600) * 0.00030;
                                outerCurveFixoffset = (shiftFactor-600) * 0.00022;
			}
		}

		else
		{
			if(shiftFactor <= 600 && shiftFactor > 592){

				fTyreAngle = -0.18481;
                                xoffsetRight =  (xoffsetOuter *2.652) ;//- (fTyreAngle-0.17294);//0.553150;//xoffsetRight = xoffsetOuter * (fTyreAngle * 0.011);
                                xoffsetLeft = -(xoffsetInner *2.652) ;//+ (fTyreAngle-0.17294);//1.083624;//xoffsetLeft = xoffsetInner * (fTyreAngle * 0.004);
                                mGreenRightExtPts = 8.3 + (fTyreAngle * 0.623);
                                mGreenLeftExtPts = 8.3 + (fTyreAngle * 0.623);
				innerCurveFixoffset = 0;
				outerCurveFixoffset = 0;
                        } else if(shiftFactor > 570){
				xoffsetRight = xoffsetInner * (fTyreAngle * 0.007);
                                xoffsetLeft = -((xoffsetOuter *1.326) - ((595-shiftFactor)*0.034));//xoffsetOuter * (fTyreAngle * 0.011);
                                mGreenRightExtPts = 7.0 + (fTyreAngle * 0.128);
                                mGreenLeftExtPts = 7.0 + (fTyreAngle * 0.07);
				outerCurveFixoffset = (600-shiftFactor) * 0.0001;
				innerCurveFixoffset = (600-shiftFactor) * 0.00025;
                        } else if(shiftFactor > 400){
                                xoffsetRight = xoffsetInner * (fTyreAngle * 0.007);
                                xoffsetLeft = -((xoffsetOuter *0.313));//xoffsetOuter * (fTyreAngle * 0.011);
                                mGreenRightExtPts = 7.5 + (fTyreAngle * 0.128);
                                mGreenLeftExtPts = 7.5 + (fTyreAngle * 0.07);
                                innerCurveFixoffset = (600-shiftFactor) * 0.00025;
				outerCurveFixoffset = (600-shiftFactor) * 0.000189;
                        } else if(shiftFactor > 300){
				xoffsetRight = xoffsetInner * (fTyreAngle * 0.007);
                                xoffsetLeft = -((xoffsetOuter *0.313));//xoffsetOuter * (fTyreAngle * 0.011);
                                mGreenRightExtPts = 7.5 + (fTyreAngle * 0.128);
                                mGreenLeftExtPts = 7.5 + (fTyreAngle * 0.07);
				innerCurveFixoffset = (600-shiftFactor) * 0.00025;
				outerCurveFixoffset = (600-shiftFactor) * 0.000189;
			} else if(shiftFactor > 200){
				xoffsetRight = xoffsetInner * (fTyreAngle * 0.007);
                                xoffsetLeft = -((xoffsetOuter *0.313));//xoffsetOuter * (fTyreAngle * 0.011);
                                mGreenRightExtPts = 7.5 + (fTyreAngle * 0.128);
                                mGreenLeftExtPts = 7.5 + (fTyreAngle * 0.07);
                                innerCurveFixoffset = (600-shiftFactor) * 0.00025;
                                outerCurveFixoffset = (600-shiftFactor) * 0.000189;

                        } else {
				xoffsetRight = xoffsetInner * (fTyreAngle * 0.0073);
                                xoffsetLeft = -((xoffsetOuter *0.310));//xoffsetOuter * (fTyreAngle * 0.011);
                                mGreenRightExtPts = 7.5 + (fTyreAngle * 0.128);
                                mGreenLeftExtPts = 8.0 + (fTyreAngle * 0.07);
                                innerCurveFixoffset = (600-shiftFactor) * 0.00025;
                                outerCurveFixoffset = (600-shiftFactor) * 0.000189;


                        }

		}
		//ALOGE("Tyre angle is %f ",fTyreAngle);
		//ALOGE("XOffset Left %f Right %f ",xoffsetLeft,xoffsetRight);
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

			if (fTyreAngle < 0 )
			{

				/* compensate for negative angles */
				mCurvepts_DynRight[i][2] = -mCurvepts_DynRight[i][2];
				mCurvepts_DynLeft[i][2] = -mCurvepts_DynLeft[i][2];

				mCurvepts_DynRight[i][0] = (RIGHT_CURVE_START_POS_X+innerdynamicShift) + mCurvepts_DynRight[i][0];
				mCurvepts_DynLeft[i][0] = (LEFT_CURVE_START_POS_X+outerdynamicShift) + mCurvepts_DynLeft[i][0];
				//if(mCurvepts_DynRight[i][0] > 3.0){
				mCurvepts_DynRight[i][0] = mCurvepts_DynRight[i][0] + ((rightOverlayFixoffset +innerCurveFixoffset) * mCurvepts_DynRight[i][2]); //- staticOffset;
				mCurvepts_DynLeft[i][0] = mCurvepts_DynLeft[i][0] - ((leftOverlayFixoffset-outerCurveFixoffset/*0.06*/) * mCurvepts_DynLeft[i][2]); //- staticOffset;
				//} else {
				//mCurvepts_DynRight[i][0] = mCurvepts_DynRight[i][0] + ((rightOverlayFixoffset +innerCurveFixoffset) * mCurvepts_DynRight[i][2]);
                                //mCurvepts_DynLeft[i][0] = mCurvepts_DynLeft[i][0] - (leftOverlayFixoffset * mCurvepts_DynLeft[i][2]);
				//}
			}
			else
			{
				mCurvepts_DynRight[i][0] = (RIGHT_CURVE_START_POS_X+outerdynamicShift) - mCurvepts_DynRight[i][0];
				mCurvepts_DynLeft[i][0] = (LEFT_CURVE_START_POS_X+innerdynamicShift) - mCurvepts_DynLeft[i][0];
				//if(mCurvepts_DynRight[i][0] > 3.0){
				mCurvepts_DynRight[i][0] = mCurvepts_DynRight[i][0] + ((rightOverlayFixoffset - outerCurveFixoffset /*0.07*/) * mCurvepts_DynRight[i][2]); //- staticOffset;
				mCurvepts_DynLeft[i][0] = mCurvepts_DynLeft[i][0] - ((leftOverlayFixoffset  + innerCurveFixoffset)* mCurvepts_DynLeft[i][2]); //- staticOffset;
				//} else {
				//mCurvepts_DynRight[i][0] = mCurvepts_DynRight[i][0] + (rightOverlayFixoffset * mCurvepts_DynRight[i][2]);
                                //mCurvepts_DynLeft[i][0] = mCurvepts_DynLeft[i][0] - ((leftOverlayFixoffset  + innerCurveFixoffset)* mCurvepts_DynLeft[i][2]);
				//}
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
				//line_point +=LINE_RESOLUTION;
			}
		}
	}
	initDynamicRegionPts_tigor();

	ALOGV("RVCGuidance initDynamicOverlayVrtxPts_tigor");
}

void RvcOverLay::initDynamicOverlayVrtxPts_punch()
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

	//Dynamic Guidelines Shift -- Change in Start Postion
	if(shiftFactor > 600){ //  left side
		dynamicShift = ((shiftFactor-600)*2) / 100;
		dynamicShift = -((float)(dynamicShift/100));
		innerdynamicShift = (dynamicShift * 0.4);
		outerdynamicShift = dynamicShift * 0.24;
	        if(shiftFactor > 990){
		    leftFarView = false;
		    rightFarView = true;
		    fVal = 0.085;
		} else {
		    leftFarView = false;
                    rightFarView = false;
		}
	} else {  //  right side
		dynamicShift = ((600-shiftFactor)*2) / 100;
		dynamicShift = (float)(dynamicShift/100);
		innerdynamicShift = dynamicShift * 0.55;
		outerdynamicShift = dynamicShift * 0.15;
		if(shiftFactor < 80){
		    leftFarView = true;
                    rightFarView = false;
		    fVal = 0.085;
                } else {
                    leftFarView = false;
                    rightFarView = false;
                }
	}

	/* calculate Red region vertexes points for the curve points */
	float line_point = 0.0;
	if (fTyreAngle != 0)
	{
		outerCurveFixoffset = 0; //TBD

		if (fTyreAngle > 0)
		{
			/* if angle is positive, left is the inner curve */
			if(shiftFactor > 600 && shiftFactor < 608){
				fTyreAngle = 0.23378;
				xoffsetRight =  (xoffsetOuter *2.652) ;//- (fTyreAngle-0.17294);//0.553150;//xoffsetRight = xoffsetOuter * (fTyreAngle * 0.011);
				xoffsetLeft = -(xoffsetInner *2.652) ;//+ (fTyreAngle-0.17294);//1.083624;//xoffsetLeft = xoffsetInner * (fTyreAngle * 0.004);
				mGreenRightExtPts = 7.3 - (fTyreAngle * 0.623);
                        	mGreenLeftExtPts = 7.3 - (fTyreAngle * 0.623);
				innerCurveFixoffset = 0;
				outerCurveFixoffset = 0;
			} else if(shiftFactor < 640){
				xoffsetRight = (xoffsetOuter * 1.526) - ((shiftFactor-604)*0.031);//xoffsetOuter * (fTyreAngle * 0.011);
				xoffsetLeft = xoffsetInner * (fTyreAngle * 0.004);
				mGreenRightExtPts = 7.0 - (fTyreAngle * 0.07);//(fTyreAngle * 0.011);
                                mGreenLeftExtPts = 7.0 - (fTyreAngle * 0.127);//(fTyreAngle * 0.004);
				outerCurveFixoffset = (shiftFactor-600) * 0.000116;
                                innerCurveFixoffset = (shiftFactor-600) * 0.00026;
			} else if(shiftFactor < 750){
                                xoffsetRight = (xoffsetOuter *0.313);//xoffsetOuter * (fTyreAngle * 0.011);
                                xoffsetLeft = xoffsetInner * (fTyreAngle * 0.004);
                                mGreenRightExtPts = 7.5 - (fTyreAngle * 0.07);
                                mGreenLeftExtPts = 7.5 - (fTyreAngle * 0.127);
                                innerCurveFixoffset = (shiftFactor-600) * 0.00026;
				outerCurveFixoffset = (shiftFactor-600) * 0.000116;
                        } else if(shiftFactor < 900){
                                xoffsetRight = (xoffsetOuter *0.32);// - ((shiftFactor-645)*0.03);//xoffsetOuter * (fTyreAngle * 0.011);
                                xoffsetLeft = xoffsetInner * (fTyreAngle * 0.0065);
                                mGreenRightExtPts = 7.5 - (fTyreAngle * 0.07);
                                mGreenLeftExtPts = 7.5 - (fTyreAngle * 0.127);
                                innerCurveFixoffset = (shiftFactor-600) * 0.00026;
				outerCurveFixoffset = (shiftFactor-600) * 0.000128;
			} else if(shiftFactor < 1000){
                                xoffsetRight = (xoffsetOuter *0.335);//xoffsetOuter * (fTyreAngle * 0.011);
                                xoffsetLeft = xoffsetInner * (fTyreAngle * 0.0077);
                                mGreenRightExtPts = 7.5 - (fTyreAngle * 0.07);
                                mGreenLeftExtPts = 7.2 - (fTyreAngle * 0.127);
                                innerCurveFixoffset = (shiftFactor-600) * 0.00026;
				outerCurveFixoffset = (shiftFactor-600) * 0.000137;
                        } else {
				xoffsetRight = (xoffsetOuter *0.35);//xoffsetOuter * (fTyreAngle * 0.011);
                                xoffsetLeft = xoffsetInner * (fTyreAngle * 0.0090);
                                mGreenRightExtPts = 8.0 - (fTyreAngle * 0.07);
                                mGreenLeftExtPts = 7.3 - (fTyreAngle * 0.129);
                                innerCurveFixoffset = (shiftFactor-600) * 0.000255;
                                outerCurveFixoffset = (shiftFactor-600) * 0.000142;
			}
		}
		else
		{
			if(shiftFactor <= 600 && shiftFactor > 592){
				
				fTyreAngle = -0.18481;
                                xoffsetRight =  (xoffsetOuter *2.652) ;//- (fTyreAngle-0.17294);//0.553150;//xoffsetRight = xoffsetOuter * (fTyreAngle * 0.011);
                                xoffsetLeft = -(xoffsetInner *2.652) ;//+ (fTyreAngle-0.17294);//1.083624;//xoffsetLeft = xoffsetInner * (fTyreAngle * 0.004);
                                mGreenRightExtPts = 7.3 + (fTyreAngle * 0.623);
                                mGreenLeftExtPts = 7.3 + (fTyreAngle * 0.623);
				innerCurveFixoffset = 0;
				outerCurveFixoffset = 0;
                        } else if(shiftFactor > 570){
				xoffsetRight = xoffsetInner * (fTyreAngle * 0.007);
                                xoffsetLeft = -((xoffsetOuter *1.326) - ((595-shiftFactor)*0.034));//xoffsetOuter * (fTyreAngle * 0.011);
                                mGreenRightExtPts = 7.0 + (fTyreAngle * 0.128);
                                mGreenLeftExtPts = 7.0 + (fTyreAngle * 0.07);
				outerCurveFixoffset = (600-shiftFactor) * 0.0001;
				innerCurveFixoffset = (600-shiftFactor) * 0.00022;
                        } else if(shiftFactor > 400){
                                xoffsetRight = xoffsetInner * (fTyreAngle * 0.007);
                                xoffsetLeft = -((xoffsetOuter *0.313));//xoffsetOuter * (fTyreAngle * 0.011);
                                mGreenRightExtPts = 7.5 + (fTyreAngle * 0.128);
                                mGreenLeftExtPts = 7.5 + (fTyreAngle * 0.07);
                                innerCurveFixoffset = (600-shiftFactor) * 0.00022;
				outerCurveFixoffset = (600-shiftFactor) * 0.0001;
                        } else if(shiftFactor > 300){
				xoffsetRight = xoffsetInner * (fTyreAngle * 0.007);
                                xoffsetLeft = -((xoffsetOuter *0.313));//xoffsetOuter * (fTyreAngle * 0.011);
                                mGreenRightExtPts = 7.5 + (fTyreAngle * 0.128);
                                mGreenLeftExtPts = 7.5 + (fTyreAngle * 0.07);
				innerCurveFixoffset = (600-shiftFactor) * 0.00022;
				outerCurveFixoffset = (600-shiftFactor) * 0.00017;
			} else if(shiftFactor > 200){
				xoffsetRight = xoffsetInner * (fTyreAngle * 0.007);
                                xoffsetLeft = -((xoffsetOuter *0.313));//xoffsetOuter * (fTyreAngle * 0.011);
                                mGreenRightExtPts = 7.5 + (fTyreAngle * 0.128);
                                mGreenLeftExtPts = 7.5 + (fTyreAngle * 0.07);
                                innerCurveFixoffset = (600-shiftFactor) * 0.00022;
                                outerCurveFixoffset = (600-shiftFactor) * 0.00017;

                        } else {
				xoffsetRight = xoffsetInner * (fTyreAngle * 0.0073);
                                xoffsetLeft = -((xoffsetOuter *0.313));//xoffsetOuter * (fTyreAngle * 0.011);
                                mGreenRightExtPts = 7.5 + (fTyreAngle * 0.128);
                                mGreenLeftExtPts = 8.0 + (fTyreAngle * 0.07);
                                innerCurveFixoffset = (600-shiftFactor) * 0.00024;
                                outerCurveFixoffset = (600-shiftFactor) * 0.000165;


                        }

		}
		ALOGE("Tyre angle is %f ",fTyreAngle);
		ALOGE("XOffset Left %f Right %f ",xoffsetLeft,xoffsetRight); 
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

			if (fTyreAngle < 0 )
			{

				/* compensate for negative angles */
				mCurvepts_DynRight[i][2] = -mCurvepts_DynRight[i][2];
				mCurvepts_DynLeft[i][2] = -mCurvepts_DynLeft[i][2];

				mCurvepts_DynRight[i][0] = (RIGHT_CURVE_START_POS_X+innerdynamicShift) + mCurvepts_DynRight[i][0];
				mCurvepts_DynLeft[i][0] = (LEFT_CURVE_START_POS_X+outerdynamicShift) + mCurvepts_DynLeft[i][0];
				//if(mCurvepts_DynRight[i][0] > 3.0){
				mCurvepts_DynRight[i][0] = mCurvepts_DynRight[i][0] + ((rightOverlayFixoffset +innerCurveFixoffset) * mCurvepts_DynRight[i][2]); //- staticOffset;
				mCurvepts_DynLeft[i][0] = mCurvepts_DynLeft[i][0] - ((leftOverlayFixoffset-outerCurveFixoffset/*0.06*/) * mCurvepts_DynLeft[i][2]); //- staticOffset;
				//} else {
				//mCurvepts_DynRight[i][0] = mCurvepts_DynRight[i][0] + ((rightOverlayFixoffset +innerCurveFixoffset) * mCurvepts_DynRight[i][2]);
                                //mCurvepts_DynLeft[i][0] = mCurvepts_DynLeft[i][0] - (leftOverlayFixoffset * mCurvepts_DynLeft[i][2]);
				//}
			}
			else
			{
				mCurvepts_DynRight[i][0] = (RIGHT_CURVE_START_POS_X+outerdynamicShift) - mCurvepts_DynRight[i][0];
				mCurvepts_DynLeft[i][0] = (LEFT_CURVE_START_POS_X+innerdynamicShift) - mCurvepts_DynLeft[i][0];
				//if(mCurvepts_DynRight[i][0] > 3.0){
				mCurvepts_DynRight[i][0] = mCurvepts_DynRight[i][0] + ((rightOverlayFixoffset - outerCurveFixoffset /*0.07*/) * mCurvepts_DynRight[i][2]); //- staticOffset;
				mCurvepts_DynLeft[i][0] = mCurvepts_DynLeft[i][0] - ((leftOverlayFixoffset  + innerCurveFixoffset)* mCurvepts_DynLeft[i][2]); //- staticOffset;
				//} else {
				//mCurvepts_DynRight[i][0] = mCurvepts_DynRight[i][0] + (rightOverlayFixoffset * mCurvepts_DynRight[i][2]);
                                //mCurvepts_DynLeft[i][0] = mCurvepts_DynLeft[i][0] - ((leftOverlayFixoffset  + innerCurveFixoffset)* mCurvepts_DynLeft[i][2]);
				//}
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
				//line_point +=LINE_RESOLUTION;
			}
		}
	}
	initDynamicRegionPts_punch();

	ALOGV("RVCGuidance initDynamicOverlayVrtxPts_punch");
}

void RvcOverLay::initDynamicOverlayVrtxPts_tiago()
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

	//Dynamic Guidelines Shift -- Change in Start Postion
	if(shiftFactor > 600){ //  left side
		dynamicShift = ((shiftFactor-600)*2) / 100;
		dynamicShift = -((float)(dynamicShift/100));
		innerdynamicShift = (dynamicShift * 0.8);
		outerdynamicShift = dynamicShift * 0.25;
	        if(shiftFactor > 990){
		    leftFarView = false;
		    rightFarView = true;
		    fVal = 0.085;
		} else {
		    leftFarView = false;
                    rightFarView = false;
		}
	} else {  //  right side
		dynamicShift = ((600-shiftFactor)*2) / 100;
		dynamicShift = (float)(dynamicShift/100);
		innerdynamicShift = dynamicShift * 0.83;
		outerdynamicShift = dynamicShift * 0.1;
		if(shiftFactor < 80){
		    leftFarView = true;
                    rightFarView = false;
		    fVal = 0.085;
                } else {
                    leftFarView = false;
                    rightFarView = false;
                }
	}

	/* calculate Red region vertexes points for the curve points */
	float line_point = 0.0;
	if (fTyreAngle != 0)
	{

		outerCurveFixoffset = 0; //TBD
		if (fTyreAngle > 0)
		{
			/* if angle is positive, left is the inner curve */
			if(shiftFactor > 600 && shiftFactor < 608){
				fTyreAngle = 0.23378;
				xoffsetRight =  (xoffsetOuter *2.652) ;//- (fTyreAngle-0.17294);//0.553150;//xoffsetRight = xoffsetOuter * (fTyreAngle * 0.011);
				xoffsetLeft = -(xoffsetInner *2.652) ;//+ (fTyreAngle-0.17294);//1.083624;//xoffsetLeft = xoffsetInner * (fTyreAngle * 0.004);
				mGreenRightExtPts = 10.5 - (fTyreAngle * 0.623);
                        	mGreenLeftExtPts = 10.5 - (fTyreAngle * 0.623);
				innerCurveFixoffset = 0;
				outerCurveFixoffset = 0;
			} else if(shiftFactor < 640){
				xoffsetRight = (xoffsetOuter * 1.526) - ((shiftFactor-604)*0.031);//xoffsetOuter * (fTyreAngle * 0.011);
				xoffsetLeft = xoffsetInner * (fTyreAngle * 0.0058);
				mGreenRightExtPts = 9.2 - (fTyreAngle * 0.07);//(fTyreAngle * 0.011);
                                mGreenLeftExtPts = 9.2 - (fTyreAngle * 0.127);//(fTyreAngle * 0.004);
				innerCurveFixoffset = (shiftFactor-600) * 0.00025;
                                outerCurveFixoffset = (shiftFactor-600) * 0.00025;

			} else if(shiftFactor < 750){
                                xoffsetRight = (xoffsetOuter *0.170);//xoffsetOuter * (fTyreAngle * 0.011);
                                xoffsetLeft = xoffsetInner * (fTyreAngle * 0.0058);
                                mGreenRightExtPts = 8.5 - (fTyreAngle * 0.07);
                                mGreenLeftExtPts = 8.5 - (fTyreAngle * 0.127);
				innerCurveFixoffset = (shiftFactor-600) * 0.00025;
                                outerCurveFixoffset = (shiftFactor-600) * 0.00025;

                        } else if(shiftFactor < 900){
                                xoffsetRight = (xoffsetOuter *0.170);// - ((shiftFactor-645)*0.03);//xoffsetOuter * (fTyreAngle * 0.011);
                                xoffsetLeft = xoffsetInner * (fTyreAngle * 0.0058);
                                mGreenRightExtPts = 7.5 - (fTyreAngle * 0.07);
                                mGreenLeftExtPts = 7.5 - (fTyreAngle * 0.127);
				innerCurveFixoffset = (shiftFactor-600) * 0.00025;
                                outerCurveFixoffset = (shiftFactor-600) * 0.00025;

			} else if(shiftFactor < 1000){
                                xoffsetRight = (xoffsetOuter *0.170);//xoffsetOuter * (fTyreAngle * 0.011);
                                xoffsetLeft = xoffsetInner * (fTyreAngle * 0.0058);
                                mGreenRightExtPts = 7.5 - (fTyreAngle * 0.07);
                                mGreenLeftExtPts = 7.2 - (fTyreAngle * 0.127);
                                innerCurveFixoffset = (shiftFactor-600) * 0.00025;
				outerCurveFixoffset = (shiftFactor-600) * 0.00025;
                        } else {
				xoffsetRight = (xoffsetOuter *0.170);//xoffsetOuter * (fTyreAngle * 0.011);
                                xoffsetLeft = xoffsetInner * (fTyreAngle * 0.0058);
                                mGreenRightExtPts = 8.0 - (fTyreAngle * 0.07);
                                mGreenLeftExtPts = 7.6 - (fTyreAngle * 0.127);
                                innerCurveFixoffset = (shiftFactor-600) * 0.00025;
                                outerCurveFixoffset = (shiftFactor-600) * 0.00025;
			}
		}
		else
		{
			if(shiftFactor <= 600 && shiftFactor > 592){
				
				fTyreAngle = -0.18481;
                                xoffsetRight =  (xoffsetOuter *2.652) ;//- (fTyreAngle-0.17294);//0.553150;//xoffsetRight = xoffsetOuter * (fTyreAngle * 0.011);
                                xoffsetLeft = -(xoffsetInner *2.652) ;//+ (fTyreAngle-0.17294);//1.083624;//xoffsetLeft = xoffsetInner * (fTyreAngle * 0.004);
                                mGreenRightExtPts = 10.5 + (fTyreAngle * 0.623);
                                mGreenLeftExtPts = 10.5 + (fTyreAngle * 0.623);
				innerCurveFixoffset = 0;
				outerCurveFixoffset = 0;
                        } else if(shiftFactor > 570){
				xoffsetRight = xoffsetInner * (fTyreAngle * 0.0047);
                                xoffsetLeft = -((xoffsetOuter *1.326) - ((595-shiftFactor)*0.034));//xoffsetOuter * (fTyreAngle * 0.011);
                                mGreenRightExtPts = 9.2 + (fTyreAngle * 0.132);
                                mGreenLeftExtPts = 9.2 + (fTyreAngle * 0.07);
				outerCurveFixoffset = (600-shiftFactor) * 0.00025;
				innerCurveFixoffset = (600-shiftFactor) * 0.000255;
                        } else if(shiftFactor > 400){
                                xoffsetRight = xoffsetInner * (fTyreAngle * 0.0047);
                                xoffsetLeft = -((xoffsetOuter *0.140));//xoffsetOuter * (fTyreAngle * 0.011);
                                mGreenRightExtPts = 8.5 + (fTyreAngle * 0.132);
                                mGreenLeftExtPts = 8.5 + (fTyreAngle * 0.07);
                                innerCurveFixoffset = (600-shiftFactor) * 0.000255;
				outerCurveFixoffset = (600-shiftFactor) * 0.00025;
                        } else if(shiftFactor > 300){
				xoffsetRight = xoffsetInner * (fTyreAngle * 0.0047);
                                xoffsetLeft = -((xoffsetOuter *0.140));//xoffsetOuter * (fTyreAngle * 0.011);
                                mGreenRightExtPts = 7.5 + (fTyreAngle * 0.132);
                                mGreenLeftExtPts = 7.5 + (fTyreAngle * 0.07);
				innerCurveFixoffset = (600-shiftFactor) * 0.000255;
				outerCurveFixoffset = (600-shiftFactor) * 0.00025;
			} else if(shiftFactor > 200){
				xoffsetRight = xoffsetInner * (fTyreAngle * 0.0047);
                                xoffsetLeft = -((xoffsetOuter *0.140));//xoffsetOuter * (fTyreAngle * 0.011);
                                mGreenRightExtPts = 7.5 + (fTyreAngle * 0.132);
                                mGreenLeftExtPts = 7.5 + (fTyreAngle * 0.07);
                                innerCurveFixoffset = (600-shiftFactor) * 0.000255;
                                outerCurveFixoffset = (600-shiftFactor) * 0.00025;

                        } else {
				xoffsetRight = xoffsetInner * (fTyreAngle * 0.0047);
                                xoffsetLeft = -((xoffsetOuter *0.140));//xoffsetOuter * (fTyreAngle * 0.011);
                                mGreenRightExtPts = 8.0 + (fTyreAngle * 0.132);
                                mGreenLeftExtPts = 8.0 + (fTyreAngle * 0.07);
                                innerCurveFixoffset = (600-shiftFactor) * 0.000255;
                                outerCurveFixoffset = (600-shiftFactor) * 0.00025;

                        }

		}
		ALOGE("Tyre angle is %f ",fTyreAngle);
		ALOGE("XOffset Left %f Right %f ",xoffsetLeft,xoffsetRight); 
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

			if (fTyreAngle < 0 )
			{

				/* compensate for negative angles */
				mCurvepts_DynRight[i][2] = -mCurvepts_DynRight[i][2];
				mCurvepts_DynLeft[i][2] = -mCurvepts_DynLeft[i][2];

				mCurvepts_DynRight[i][0] = (RIGHT_CURVE_START_POS_X+innerdynamicShift) + mCurvepts_DynRight[i][0];
				mCurvepts_DynLeft[i][0] = (LEFT_CURVE_START_POS_X+outerdynamicShift) + mCurvepts_DynLeft[i][0];
				//if(mCurvepts_DynRight[i][0] > 3.0){
				mCurvepts_DynRight[i][0] = mCurvepts_DynRight[i][0] + ((rightOverlayFixoffset +innerCurveFixoffset) * mCurvepts_DynRight[i][2]); //- staticOffset;
				mCurvepts_DynLeft[i][0] = mCurvepts_DynLeft[i][0] - ((leftOverlayFixoffset-outerCurveFixoffset/*0.06*/) * mCurvepts_DynLeft[i][2]); //- staticOffset;
				//} else {
				//mCurvepts_DynRight[i][0] = mCurvepts_DynRight[i][0] + ((rightOverlayFixoffset +innerCurveFixoffset) * mCurvepts_DynRight[i][2]);
                                //mCurvepts_DynLeft[i][0] = mCurvepts_DynLeft[i][0] - (leftOverlayFixoffset * mCurvepts_DynLeft[i][2]);
				//}
			}
			else
			{
				mCurvepts_DynRight[i][0] = (RIGHT_CURVE_START_POS_X+outerdynamicShift) - mCurvepts_DynRight[i][0];
				mCurvepts_DynLeft[i][0] = (LEFT_CURVE_START_POS_X+innerdynamicShift) - mCurvepts_DynLeft[i][0];
				//if(mCurvepts_DynRight[i][0] > 3.0){
				mCurvepts_DynRight[i][0] = mCurvepts_DynRight[i][0] + ((rightOverlayFixoffset - outerCurveFixoffset /*0.07*/) * mCurvepts_DynRight[i][2]); //- staticOffset;
				mCurvepts_DynLeft[i][0] = mCurvepts_DynLeft[i][0] - ((leftOverlayFixoffset  + innerCurveFixoffset)* mCurvepts_DynLeft[i][2]); //- staticOffset;
				//} else {
				//mCurvepts_DynRight[i][0] = mCurvepts_DynRight[i][0] + (rightOverlayFixoffset * mCurvepts_DynRight[i][2]);
                                //mCurvepts_DynLeft[i][0] = mCurvepts_DynLeft[i][0] - ((leftOverlayFixoffset  + innerCurveFixoffset)* mCurvepts_DynLeft[i][2]);
				//}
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
				//line_point +=LINE_RESOLUTION;
			}
		}
	}
	initDynamicRegionPts_tiago();

	ALOGV("RVCGuidance initDynamicOverlayVrtxPts_tiago");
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

	//Dynamic Guidelines Shift -- Change in Start Postion
	if(shiftFactor > 600){ //  left side
		dynamicShift = ((shiftFactor-600)*2) / 100;
		dynamicShift = -((float)(dynamicShift/100));
		innerdynamicShift = (dynamicShift * 0.6);
		outerdynamicShift = dynamicShift * 0.55;
	        if(shiftFactor > 990){
		    leftFarView = false;
		    rightFarView = true;
		    fVal = 0.085;
		} else {
		    leftFarView = false;
                    rightFarView = false;
		}
	} else {  //  right side
		dynamicShift = ((600-shiftFactor)*2) / 100;
		dynamicShift = (float)(dynamicShift/100);
		innerdynamicShift = dynamicShift * 0.75;
		outerdynamicShift = dynamicShift * 0.65;
		if(shiftFactor < 80){
		    leftFarView = true;
                    rightFarView = false;
		    fVal = 0.085;
                } else {
                    leftFarView = false;
                    rightFarView = false;
                }
	}

	/* calculate Red region vertexes points for the curve points */
	float line_point = 0.0;
	if (fTyreAngle != 0)
	{
		outerCurveFixoffset = 0; //TBD

		if (fTyreAngle > 0)
		{
			/* if angle is positive, left is the inner curve */
			if(shiftFactor > 600 && shiftFactor < 608){
				fTyreAngle = 0.23378;
				xoffsetRight =  (xoffsetOuter *2.652) ;//- (fTyreAngle-0.17294);//0.553150;//xoffsetRight = xoffsetOuter * (fTyreAngle * 0.011);
				xoffsetLeft = -(xoffsetInner *2.652) ;//+ (fTyreAngle-0.17294);//1.083624;//xoffsetLeft = xoffsetInner * (fTyreAngle * 0.004);
				mGreenRightExtPts = 12.0 - (fTyreAngle * 0.623);
                        	mGreenLeftExtPts = 12.0 - (fTyreAngle * 0.623);
				innerCurveFixoffset = 0;
				outerCurveFixoffset = 0;
			} else if(shiftFactor < 640){
				xoffsetRight = (xoffsetOuter * 1.526) - ((shiftFactor-604)*0.031);//xoffsetOuter * (fTyreAngle * 0.011);
				xoffsetLeft = xoffsetInner * (fTyreAngle * 0.004);
				mGreenRightExtPts = 12.0 - (fTyreAngle * 0.07);//(fTyreAngle * 0.011);
                                mGreenLeftExtPts = 12.0 - (fTyreAngle * 0.127);//(fTyreAngle * 0.004);
				outerCurveFixoffset = (shiftFactor-600) * 0.000116;
                                innerCurveFixoffset = (shiftFactor-600) * 0.00026;
			} else if(shiftFactor < 750){
                                xoffsetRight = (xoffsetOuter *0.313);//xoffsetOuter * (fTyreAngle * 0.011);
                                xoffsetLeft = xoffsetInner * (fTyreAngle * 0.004);
                                mGreenRightExtPts = 10.0 - (fTyreAngle * 0.07);
                                mGreenLeftExtPts = 10.0 - (fTyreAngle * 0.127);
                                innerCurveFixoffset = (shiftFactor-600) * 0.00026;
				outerCurveFixoffset = (shiftFactor-600) * 0.000116;
                        } else if(shiftFactor < 900){
                                xoffsetRight = (xoffsetOuter *0.313);// - ((shiftFactor-645)*0.03);//xoffsetOuter * (fTyreAngle * 0.011);
                                xoffsetLeft = xoffsetInner * (fTyreAngle * 0.004);
                                mGreenRightExtPts = 9.0 - (fTyreAngle * 0.07);
                                mGreenLeftExtPts = 9.0 - (fTyreAngle * 0.127);
                                innerCurveFixoffset = (shiftFactor-600) * 0.00026;
				outerCurveFixoffset = (shiftFactor-600) * 0.000116;
                        } else if(shiftFactor < 1000){
                                xoffsetRight = (xoffsetOuter *0.313);//xoffsetOuter * (fTyreAngle * 0.011);
                                xoffsetLeft = xoffsetInner * (fTyreAngle * 0.004);
                                mGreenRightExtPts = 8.5 - (fTyreAngle * 0.07);
                                mGreenLeftExtPts = 8.5 - (fTyreAngle * 0.127);
                                innerCurveFixoffset = (shiftFactor-600) * 0.00026;
				outerCurveFixoffset = (shiftFactor-600) * 0.000116;
                        } else {
				xoffsetRight = (xoffsetOuter *0.313);
                                xoffsetLeft = xoffsetInner * (fTyreAngle * 0.004);
                                mGreenRightExtPts = 8.0 - (fTyreAngle * 0.066);
                                mGreenLeftExtPts = 8.0 - (fTyreAngle * 0.127);
                                innerCurveFixoffset = (shiftFactor-600) * 0.00026;
				outerCurveFixoffset = (shiftFactor-600) * 0.000116;
			}

		}
		else
		{
			if(shiftFactor <= 600 && shiftFactor > 592){
				
				fTyreAngle = -0.18481;
                                xoffsetRight =  (xoffsetOuter *2.652) ;//- (fTyreAngle-0.17294);//0.553150;//xoffsetRight = xoffsetOuter * (fTyreAngle * 0.011);
                                xoffsetLeft = -(xoffsetInner *2.652) ;//+ (fTyreAngle-0.17294);//1.083624;//xoffsetLeft = xoffsetInner * (fTyreAngle * 0.004);
                                mGreenRightExtPts = 12.0 + (fTyreAngle * 0.623);
                                mGreenLeftExtPts = 12.0 + (fTyreAngle * 0.623);
				innerCurveFixoffset = 0;
				outerCurveFixoffset = 0;
                        } else if(shiftFactor > 570){
				xoffsetRight = xoffsetInner * (fTyreAngle * 0.007);
                                xoffsetLeft = -((xoffsetOuter *1.326) - ((595-shiftFactor)*0.034));//xoffsetOuter * (fTyreAngle * 0.011);
                                mGreenRightExtPts = 12.0 + (fTyreAngle * 0.128);
                                mGreenLeftExtPts = 12.0 + (fTyreAngle * 0.07);
				outerCurveFixoffset = (600-shiftFactor) * 0.0001;
				innerCurveFixoffset = (600-shiftFactor) * 0.00022;
                        } else if(shiftFactor > 400){
                                xoffsetRight = xoffsetInner * (fTyreAngle * 0.007);
                                xoffsetLeft = -((xoffsetOuter *0.313));//xoffsetOuter * (fTyreAngle * 0.011);
                                mGreenRightExtPts = 9.0 + (fTyreAngle * 0.128);
                                mGreenLeftExtPts = 9.0 + (fTyreAngle * 0.07);
                                innerCurveFixoffset = (600-shiftFactor) * 0.00022;
				outerCurveFixoffset = (600-shiftFactor) * 0.0001;
                        } else if(shiftFactor > 300){
				xoffsetRight = xoffsetInner * (fTyreAngle * 0.007);
                                xoffsetLeft = -((xoffsetOuter *0.313));//xoffsetOuter * (fTyreAngle * 0.011);
                                mGreenRightExtPts = 9.0 + (fTyreAngle * 0.128);
                                mGreenLeftExtPts = 9.0 + (fTyreAngle * 0.07);
				innerCurveFixoffset = (600-shiftFactor) * 0.00022;
				outerCurveFixoffset = (600-shiftFactor) * 0.0001;
                        } else if(shiftFactor > 200){
				xoffsetRight = xoffsetInner * (fTyreAngle * 0.007);
                                xoffsetLeft = -((xoffsetOuter *0.313));//xoffsetOuter * (fTyreAngle * 0.011);
                                mGreenRightExtPts = 8.5 + (fTyreAngle * 0.128);
                                mGreenLeftExtPts = 8.5 + (fTyreAngle * 0.07);
				innerCurveFixoffset = (600-shiftFactor) * 0.00022;
				outerCurveFixoffset = (600-shiftFactor) * 0.0001;
                        } else {

				xoffsetRight = xoffsetInner * (fTyreAngle * 0.009);
				xoffsetLeft = -((xoffsetOuter *0.329));
                                mGreenRightExtPts = 8.0 + (fTyreAngle * 0.128);
				mGreenLeftExtPts = 8.0 + (fTyreAngle * 0.066);
				innerCurveFixoffset = (600-shiftFactor) * 0.00022;
				outerCurveFixoffset = (600-shiftFactor) * 0.0001;
                        }

		}
		ALOGE("Tyre angle is %f ",fTyreAngle);
		ALOGE("XOffset Left %f Right %f ",xoffsetLeft,xoffsetRight); 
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

			if (fTyreAngle < 0 )
			{

				/* compensate for negative angles */
				mCurvepts_DynRight[i][2] = -mCurvepts_DynRight[i][2];
				mCurvepts_DynLeft[i][2] = -mCurvepts_DynLeft[i][2];

				mCurvepts_DynRight[i][0] = (RIGHT_CURVE_START_POS_X+innerdynamicShift) + mCurvepts_DynRight[i][0];
				mCurvepts_DynLeft[i][0] = (LEFT_CURVE_START_POS_X+outerdynamicShift) + mCurvepts_DynLeft[i][0];
				//if(mCurvepts_DynRight[i][0] > 3.0){
				mCurvepts_DynRight[i][0] = mCurvepts_DynRight[i][0] + ((rightOverlayFixoffset +innerCurveFixoffset) * mCurvepts_DynRight[i][2]); //- staticOffset;
				mCurvepts_DynLeft[i][0] = mCurvepts_DynLeft[i][0] - ((leftOverlayFixoffset-outerCurveFixoffset/*0.06*/) * mCurvepts_DynLeft[i][2]); //- staticOffset;
				//} else {
				//mCurvepts_DynRight[i][0] = mCurvepts_DynRight[i][0] + ((rightOverlayFixoffset +innerCurveFixoffset) * mCurvepts_DynRight[i][2]);
                                //mCurvepts_DynLeft[i][0] = mCurvepts_DynLeft[i][0] - (leftOverlayFixoffset * mCurvepts_DynLeft[i][2]);
				//}
			}
			else
			{
				mCurvepts_DynRight[i][0] = (RIGHT_CURVE_START_POS_X+outerdynamicShift) - mCurvepts_DynRight[i][0];
				mCurvepts_DynLeft[i][0] = (LEFT_CURVE_START_POS_X+innerdynamicShift) - mCurvepts_DynLeft[i][0];
				//if(mCurvepts_DynRight[i][0] > 3.0){
				mCurvepts_DynRight[i][0] = mCurvepts_DynRight[i][0] + ((rightOverlayFixoffset - outerCurveFixoffset /*0.07*/) * mCurvepts_DynRight[i][2]); //- staticOffset;
				mCurvepts_DynLeft[i][0] = mCurvepts_DynLeft[i][0] - ((leftOverlayFixoffset  + innerCurveFixoffset)* mCurvepts_DynLeft[i][2]); //- staticOffset;
				//} else {
				//mCurvepts_DynRight[i][0] = mCurvepts_DynRight[i][0] + (rightOverlayFixoffset * mCurvepts_DynRight[i][2]);
                                //mCurvepts_DynLeft[i][0] = mCurvepts_DynLeft[i][0] - ((leftOverlayFixoffset  + innerCurveFixoffset)* mCurvepts_DynLeft[i][2]);
				//}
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
				//line_point +=LINE_RESOLUTION;
			}
		}
	}
	initDynamicRegionPts();

	ALOGV("RVCGuidance initDynamicOverlayVrtxPts");
}
void RvcOverLay::initDynamicRegionPts_tigor()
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
	/*bool*/ greenRExtFlg = false;
	/*bool*/ greenLExtFlg = false;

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
			mCurvepts_GreenRightExtPts[m][0] = mCurvepts_DynRight[i][0] ;
			mCurvepts_GreenRightExtPts[m][2] = mCurvepts_DynRight[i][2] ;
			mGLExtpts++;
			m++;
			 //if (staticFarView)
                         //       mCurvepts_GreenLeftExtPts[m][0]-=2.0;
		}
		else if (true == redRFlg && true == yellowRFlg && greenRFlg == true && false == greenRExtFlg)
		{
			greenRExtFlg = true;
			//mCurvepts_GreenRightExtPts[m][0] = mCurvepts_DynRight[i][0];
			mCurvepts_GreenRightExtPts[m][0] = getRegionXPts(mGreenRightExtPts, true);
			mCurvepts_GreenRightExtPts[m][2] = mGreenRightExtPts;
			mGLExtpts++;
			//if (staticFarView){
                        //      mCurvepts_GreenLeftExtPts[m][0]-=2.0;
			//}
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
			//if (staticFarView)
			//	mCurvepts_GreenLeftExtPts[u][0]+=0.8;
		}
		else if (true == redLFlg && true == yellowLFlg && greenLFlg == true && false == greenLExtFlg)
		{
			greenLExtFlg = true;
			// mCurvepts_GreenLeftExtPts[u][0] = mCurvepts_DynLeft[x][0];
			mCurvepts_GreenLeftExtPts[u][0] = getRegionXPts(mGreenLeftExtPts, false);
			mCurvepts_GreenLeftExtPts[u][2] = mGreenLeftExtPts;
			mGLExtpts++;
			//if (staticFarView){
                        //      mCurvepts_GreenLeftExtPts[u][0]+=0.05;
			//}
		}
	}

	// Convert the triangle points for Red regions both left and right overlays.
	mRedRtpts = convertTriangleFormat_punch(mCurvepts_RedRight, mCurveTriange_RedRight, l + 1, true,true,1,false,TriWidth);
	mRedLtpts = convertTriangleFormat_punch(mCurvepts_RedLeft, mCurveTriange_RedLeft, v + 1, true,false,1,false,TriWidth) ;
	// Convert the triangle points for yellow regions both left and right overlays.
	mYellowRtpts = convertTriangleFormat_punch(mCurvepts_YellowRight, mCurveTriange_YellowRight, j + 1, true,true,2,false,TriWidth);
	mYellowLtpts = convertTriangleFormat_punch(mCurvepts_YellowLeft, mCurveTriange_YellowLeft, y + 1, true,false,2,false,TriWidth);
	// Convert the triangle points for green regions both left and right overlays.
	mGreenRtpts = convertTriangleFormat_punch(mCurvepts_GreenRight, mCurveTriange_GreenRight, k + 1, true,true,3,false,TriWidth); // k++;
	mGreenLtpts = convertTriangleFormat_punch(mCurvepts_GreenLeft, mCurveTriange_GreenLeft, z + 1, true,false,3,false,TriWidth);
	// Convert the triangle points for green Extension both left and right overlays.
	mGreenRtExtpts = convertTriangleFormat_punch(mCurvepts_GreenRightExtPts, mCurveTriange_GreenRightExtPts, m + 1, false, true, 0,true,TriWidth); // k++;
	mGreenLtExtpts = convertTriangleFormat_punch(mCurvepts_GreenLeftExtPts, mCurveTriange_GreenLeftExtPts, u + 1, false, false, 0,true,TriWidth);


		createCenterBar_punch(mCurveTriange_RedLeft, mCurveTriange_RedRight, mCurveCenter_Red, mRedLtpts, mRedRtpts, true);

		/*if (fTyreAngle>0){
                centerEdge = 0.0013889*fTyreAngle +0.62;
                }
                else {
                        centerEdge = -0.0013889*fTyreAngle +0.52;
                }
		*/
		createCenterBar_punch(mCurveTriange_YellowLeft, mCurveTriange_YellowRight, mCurveCenter_Yellow, mYellowLtpts, mYellowRtpts, true);
		/*if (fTyreAngle>0){
		centerEdge = 0.004722*fTyreAngle +0.60;
		}
		else {
			centerEdge = -0.004722*fTyreAngle +0.60;
		}
		*/


		createCenterBar_punch(mCurveTriange_GreenLeft, mCurveTriange_GreenRight, mCurveCenter_Green, mGreenLtpts, mGreenRtpts, true);
}

void RvcOverLay::initDynamicRegionPts_punch()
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
	/*bool*/ greenRExtFlg = false;
	/*bool*/ greenLExtFlg = false;

	for (i = 0; i < TOTAL_CURVE_POINTS; i++)
	{
		if ((mCurvepts_DynRight[i][2] < 0.45/*mRedRegionPts*/) && (false == redRFlg))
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
			mCurvepts_RedRight[l][0] = getRegionXPts(0.45/*mRedRegionPts*/, true);
			mCurvepts_RedRight[l][2] = 0.45/*mRedRegionPts*/;
			mCurvepts_YellowRight[0][0] = mCurvepts_RedRight[l][0];
			mCurvepts_YellowRight[0][2] = mCurvepts_RedRight[l][2];
			mRLpts++;
		}

		if (true == redRFlg && mCurvepts_DynRight[i][2] < 1.17/*mYellowRegionPts*/ && false == yellowRFlg)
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
			mCurvepts_YellowRight[j][0] = getRegionXPts(1.17/*mYellowRegionPts*/, true);
			mCurvepts_YellowRight[j][2] = 1.17/*mYellowRegionPts*/;
			mCurvepts_GreenRight[0][0] = mCurvepts_YellowRight[j][0];
			mCurvepts_GreenRight[0][2] = mCurvepts_YellowRight[j][2];
			mYRpts++;
		}

		if (true == redRFlg && true == yellowRFlg && mCurvepts_DynRight[i][2] < 2.0/*mGreenRegionPts*/ && false == greenRFlg)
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
			mCurvepts_GreenRight[k][0] = getRegionXPts(2.0/*mGreenRegionPts*/, true);
			mCurvepts_GreenRight[k][2] = 2.0/*mGreenRegionPts*/;
			mCurvepts_GreenRightExtPts[0][0] = mCurvepts_GreenRight[k][0];
			mCurvepts_GreenRightExtPts[0][2] = mCurvepts_GreenRight[k][2];
			mGRpts++;
		}

		if ((true == redRFlg) && (true == yellowRFlg) && (greenRFlg == true) && (mCurvepts_DynRight[i][2] < mGreenRightExtPts) && (false == greenRExtFlg) && (0 != mCurvepts_DynRight[i][2]))
		{
			mCurvepts_GreenRightExtPts[m][0] = mCurvepts_DynRight[i][0] ;
			mCurvepts_GreenRightExtPts[m][2] = mCurvepts_DynRight[i][2] ;
			mGLExtpts++;
			m++;
			 //if (staticFarView)
                         //       mCurvepts_GreenLeftExtPts[m][0]-=2.0;
		}
		else if (true == redRFlg && true == yellowRFlg && greenRFlg == true && false == greenRExtFlg)
		{
			greenRExtFlg = true;
			//mCurvepts_GreenRightExtPts[m][0] = mCurvepts_DynRight[i][0];
			mCurvepts_GreenRightExtPts[m][0] = getRegionXPts(mGreenRightExtPts, true);
			mCurvepts_GreenRightExtPts[m][2] = mGreenRightExtPts;
			mGLExtpts++;
			//if (staticFarView){
                        //      mCurvepts_GreenLeftExtPts[m][0]-=2.0;
			//}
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
			//if (staticFarView)
			//	mCurvepts_GreenLeftExtPts[u][0]+=0.8;
		}
		else if (true == redLFlg && true == yellowLFlg && greenLFlg == true && false == greenLExtFlg)
		{
			greenLExtFlg = true;
			// mCurvepts_GreenLeftExtPts[u][0] = mCurvepts_DynLeft[x][0];
			mCurvepts_GreenLeftExtPts[u][0] = getRegionXPts(mGreenLeftExtPts, false);
			mCurvepts_GreenLeftExtPts[u][2] = mGreenLeftExtPts;
			mGLExtpts++;
			//if (staticFarView){
                        //      mCurvepts_GreenLeftExtPts[u][0]+=0.05;
			//}
		}
	}

	// Convert the triangle points for Red regions both left and right overlays.
	mRedRtpts = convertTriangleFormat_punch(mCurvepts_RedRight, mCurveTriange_RedRight, l + 1, true,true,1,false,TriWidth);
	mRedLtpts = convertTriangleFormat_punch(mCurvepts_RedLeft, mCurveTriange_RedLeft, v + 1, true,false,1,false,TriWidth) ;
	// Convert the triangle points for yellow regions both left and right overlays.
	mYellowRtpts = convertTriangleFormat_punch(mCurvepts_YellowRight, mCurveTriange_YellowRight, j + 1, true,true,2,false,TriWidth+0.005);
	mYellowLtpts = convertTriangleFormat_punch(mCurvepts_YellowLeft, mCurveTriange_YellowLeft, y + 1, true,false,2,false,TriWidth);
	// Convert the triangle points for green regions both left and right overlays.
	mGreenRtpts = convertTriangleFormat_punch(mCurvepts_GreenRight, mCurveTriange_GreenRight, k + 1, true,true,3,false,TriWidth+0.005); // k++;
	mGreenLtpts = convertTriangleFormat_punch(mCurvepts_GreenLeft, mCurveTriange_GreenLeft, z + 1, true,false,3,false,TriWidth);
	// Convert the triangle points for green Extension both left and right overlays.
	mGreenRtExtpts = convertTriangleFormat_punch(mCurvepts_GreenRightExtPts, mCurveTriange_GreenRightExtPts, m + 1, false, true, 0,true,TriWidth+0.005); // k++;
	mGreenLtExtpts = convertTriangleFormat_punch(mCurvepts_GreenLeftExtPts, mCurveTriange_GreenLeftExtPts, u + 1, false, false, 0,true,TriWidth);

	
		createCenterBar_punch(mCurveTriange_RedLeft, mCurveTriange_RedRight, mCurveCenter_Red, mRedLtpts, mRedRtpts, true);
	
		/*if (fTyreAngle>0){
                centerEdge = 0.0013889*fTyreAngle +0.62;
                }
                else {
                        centerEdge = -0.0013889*fTyreAngle +0.52;
                }
		*/
		createCenterBar_punch(mCurveTriange_YellowLeft, mCurveTriange_YellowRight, mCurveCenter_Yellow, mYellowLtpts, mYellowRtpts, true);
		/*if (fTyreAngle>0){
		centerEdge = 0.004722*fTyreAngle +0.60;
		}
		else {
			centerEdge = -0.004722*fTyreAngle +0.60;
		}
		*/


		createCenterBar_punch(mCurveTriange_GreenLeft, mCurveTriange_GreenRight, mCurveCenter_Green, mGreenLtpts, mGreenRtpts, true);
  
}

void RvcOverLay::initDynamicRegionPts_tiago()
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
	/*bool*/ greenRExtFlg = false;
	/*bool*/ greenLExtFlg = false;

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
			mCurvepts_GreenRightExtPts[m][0] = mCurvepts_DynRight[i][0] ;
			mCurvepts_GreenRightExtPts[m][2] = mCurvepts_DynRight[i][2] ;
			mGLExtpts++;
			m++;
			 //if (staticFarView)
                         //       mCurvepts_GreenLeftExtPts[m][0]-=2.0;
		}
		else if (true == redRFlg && true == yellowRFlg && greenRFlg == true && false == greenRExtFlg)
		{
			greenRExtFlg = true;
			//mCurvepts_GreenRightExtPts[m][0] = mCurvepts_DynRight[i][0];
			mCurvepts_GreenRightExtPts[m][0] = getRegionXPts(mGreenRightExtPts, true);
			mCurvepts_GreenRightExtPts[m][2] = mGreenRightExtPts;
			mGLExtpts++;
			//if (staticFarView){
                        //      mCurvepts_GreenLeftExtPts[m][0]-=2.0;
			//}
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
			//if (staticFarView)
			//	mCurvepts_GreenLeftExtPts[u][0]+=0.8;
		}
		else if (true == redLFlg && true == yellowLFlg && greenLFlg == true && false == greenLExtFlg)
		{
			greenLExtFlg = true;
			// mCurvepts_GreenLeftExtPts[u][0] = mCurvepts_DynLeft[x][0];
			mCurvepts_GreenLeftExtPts[u][0] = getRegionXPts(mGreenLeftExtPts, false);
			mCurvepts_GreenLeftExtPts[u][2] = mGreenLeftExtPts;
			mGLExtpts++;
			//if (staticFarView){
                        //      mCurvepts_GreenLeftExtPts[u][0]+=0.05;
			//}
		}
	}

	// Convert the triangle points for Red regions both left and right overlays.
	mRedRtpts = convertTriangleFormat_punch(mCurvepts_RedRight, mCurveTriange_RedRight, l + 1, true,true,1,false,TriWidth);
	mRedLtpts = convertTriangleFormat_punch(mCurvepts_RedLeft, mCurveTriange_RedLeft, v + 1, true,false,1,false,TriWidth) ;
	// Convert the triangle points for yellow regions both left and right overlays.
	mYellowRtpts = convertTriangleFormat_punch(mCurvepts_YellowRight, mCurveTriange_YellowRight, j + 1, true,true,2,false,TriWidth+0.005);
	mYellowLtpts = convertTriangleFormat_punch(mCurvepts_YellowLeft, mCurveTriange_YellowLeft, y + 1, true,false,2,false,TriWidth);
	// Convert the triangle points for green regions both left and right overlays.
	mGreenRtpts = convertTriangleFormat_punch(mCurvepts_GreenRight, mCurveTriange_GreenRight, k + 1, true,true,3,false,TriWidth+0.005); // k++;
	mGreenLtpts = convertTriangleFormat_punch(mCurvepts_GreenLeft, mCurveTriange_GreenLeft, z + 1, true,false,3,false,TriWidth);
	// Convert the triangle points for green Extension both left and right overlays.
	mGreenRtExtpts = convertTriangleFormat_punch(mCurvepts_GreenRightExtPts, mCurveTriange_GreenRightExtPts, m + 1, false, true, 0,true,TriWidth+0.005); // k++;
	mGreenLtExtpts = convertTriangleFormat_punch(mCurvepts_GreenLeftExtPts, mCurveTriange_GreenLeftExtPts, u + 1, false, false, 0,true,TriWidth);

	
		createCenterBar_punch(mCurveTriange_RedLeft, mCurveTriange_RedRight, mCurveCenter_Red, mRedLtpts, mRedRtpts, true);
		createCenterBar_punch(mCurveTriange_YellowLeft, mCurveTriange_YellowRight, mCurveCenter_Yellow, mYellowLtpts, mYellowRtpts, true);
		createCenterBar_punch(mCurveTriange_GreenLeft, mCurveTriange_GreenRight, mCurveCenter_Green, mGreenLtpts, mGreenRtpts, true);
  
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
	/*bool*/ greenRExtFlg = false;
	/*bool*/ greenLExtFlg = false;

	for (i = 0; i < TOTAL_CURVE_POINTS; i++)
	{
		if ((mCurvepts_DynRight[i][2] < 0.6/*mRedRegionPts*/) && (false == redRFlg))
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
			mCurvepts_RedRight[l][0] = getRegionXPts(0.6/*mRedRegionPts*/, true);
			mCurvepts_RedRight[l][2] = 0.6/*mRedRegionPts*/;
			mCurvepts_YellowRight[0][0] = mCurvepts_RedRight[l][0];
			mCurvepts_YellowRight[0][2] = mCurvepts_RedRight[l][2];
			mRLpts++;
		}

		if (true == redRFlg && mCurvepts_DynRight[i][2] < 1.6/*mYellowRegionPts*/ && false == yellowRFlg)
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
			mCurvepts_YellowRight[j][0] = getRegionXPts(1.6/*mYellowRegionPts*/, true);
			mCurvepts_YellowRight[j][2] = 1.6/*mYellowRegionPts*/;
			mCurvepts_GreenRight[0][0] = mCurvepts_YellowRight[j][0];
			mCurvepts_GreenRight[0][2] = mCurvepts_YellowRight[j][2];
			mYRpts++;
		}

		if (true == redRFlg && true == yellowRFlg && mCurvepts_DynRight[i][2] < 2.7/*mGreenRegionPts*/ && false == greenRFlg)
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
			mCurvepts_GreenRight[k][0] = getRegionXPts(2.7/*mGreenRegionPts*/, true);
			mCurvepts_GreenRight[k][2] = 2.7/*mGreenRegionPts*/;
			mCurvepts_GreenRightExtPts[0][0] = mCurvepts_GreenRight[k][0];
			mCurvepts_GreenRightExtPts[0][2] = mCurvepts_GreenRight[k][2];
			mGRpts++;
		}

		if ((true == redRFlg) && (true == yellowRFlg) && (greenRFlg == true) && (mCurvepts_DynRight[i][2] < mGreenRightExtPts) && (false == greenRExtFlg) && (0 != mCurvepts_DynRight[i][2]))
		{
			mCurvepts_GreenRightExtPts[m][0] = mCurvepts_DynRight[i][0] ;
			mCurvepts_GreenRightExtPts[m][2] = mCurvepts_DynRight[i][2] ;
			mGLExtpts++;
			m++;
			 //if (staticFarView)
                         //       mCurvepts_GreenLeftExtPts[m][0]-=2.0;
		}
		else if (true == redRFlg && true == yellowRFlg && greenRFlg == true && false == greenRExtFlg)
		{
			greenRExtFlg = true;
			//mCurvepts_GreenRightExtPts[m][0] = mCurvepts_DynRight[i][0];
			mCurvepts_GreenRightExtPts[m][0] = getRegionXPts(mGreenRightExtPts, true);
			mCurvepts_GreenRightExtPts[m][2] = mGreenRightExtPts;
			mGLExtpts++;
			//if (staticFarView){
                        //      mCurvepts_GreenLeftExtPts[m][0]-=2.0;
			//}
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
			//if (staticFarView)
			//	mCurvepts_GreenLeftExtPts[u][0]+=0.8;
		}
		else if (true == redLFlg && true == yellowLFlg && greenLFlg == true && false == greenLExtFlg)
		{
			greenLExtFlg = true;
			// mCurvepts_GreenLeftExtPts[u][0] = mCurvepts_DynLeft[x][0];
			mCurvepts_GreenLeftExtPts[u][0] = getRegionXPts(mGreenLeftExtPts, false);
			mCurvepts_GreenLeftExtPts[u][2] = mGreenLeftExtPts;
			mGLExtpts++;
			//if (staticFarView){
                        //      mCurvepts_GreenLeftExtPts[u][0]+=0.05;
			//}
		}
	}

	// Convert the triangle points for Red regions both left and right overlays.
	mRedRtpts = convertTriangleFormat(mCurvepts_RedRight, mCurveTriange_RedRight, l + 1, true,true,1);
	mRedLtpts = convertTriangleFormat(mCurvepts_RedLeft, mCurveTriange_RedLeft, v + 1, true,false,1);
	// Convert the triangle points for yellow regions both left and right overlays.
	mYellowRtpts = convertTriangleFormat(mCurvepts_YellowRight, mCurveTriange_YellowRight, j + 1, true,true,2);
	mYellowLtpts = convertTriangleFormat(mCurvepts_YellowLeft, mCurveTriange_YellowLeft, y + 1, true,false,2);
	// Convert the triangle points for green regions both left and right overlays.
	mGreenRtpts = convertTriangleFormat(mCurvepts_GreenRight, mCurveTriange_GreenRight, k + 1, true,true,3); // k++;
	mGreenLtpts = convertTriangleFormat(mCurvepts_GreenLeft, mCurveTriange_GreenLeft, z + 1, true,false,3);
	// Convert the triangle points for green Extension both left and right overlays.
	mGreenRtExtpts = convertTriangleFormat(mCurvepts_GreenRightExtPts, mCurveTriange_GreenRightExtPts, m + 1, false, true, 0,true); // k++;
	mGreenLtExtpts = convertTriangleFormat(mCurvepts_GreenLeftExtPts, mCurveTriange_GreenLeftExtPts, u + 1, false, false, 0,true);

	
		createCenterBar(mCurveTriange_RedLeft, mCurveTriange_RedRight, mCurveCenter_Red, mRedLtpts, mRedRtpts, true);
		
		if (fTyreAngle>0){
                centerEdge = 0.0013889*fTyreAngle +0.95;
                }
                else {
                        centerEdge = -0.0013889*fTyreAngle +0.95;
                }

		createCenterBar(mCurveTriange_YellowLeft, mCurveTriange_YellowRight, mCurveCenter_Yellow, mYellowLtpts, mYellowRtpts, true);
		if (fTyreAngle>0){
		centerEdge = 0.004722*fTyreAngle +0.9;
		}
		else {
			centerEdge = -0.004722*fTyreAngle +0.9;
		}

		createCenterBar(mCurveTriange_GreenLeft, mCurveTriange_GreenRight, mCurveCenter_Green, mGreenLtpts, mGreenRtpts, true);
  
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

		/*if (staticFarView && greenRExtFlg){
			CurveStPos -= 0.2;
		}*/
		if (fTyreAngle < 0)
		{
			// regZvpt = CurveStPos + regZvpt;
			regZvpt = (CurveStPos + regZvpt + innerdynamicShift) + ((rightOverlayFixoffset +innerCurveFixoffset) * regZPt);
		}
		else
		{
			// regZvpt = CurveStPos - regZvpt;
			regZvpt = (CurveStPos - regZvpt + outerdynamicShift) + ((rightOverlayFixoffset- outerCurveFixoffset /*0.07*/) * regZPt);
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

		/*if (staticFarView && greenLExtFlg){
                        CurveStPos += 0.2;
                }*/

		if (fTyreAngle < 0)
		{
			// regZvpt = CurveStPos + regZvpt;
			regZvpt = (CurveStPos + regZvpt + outerdynamicShift) - ((leftOverlayFixoffset - outerCurveFixoffset /*0.06*/) * regZPt);
		}
		else
		{
			// regZvpt = CurveStPos - regZvpt;
			regZvpt = (CurveStPos - regZvpt + innerdynamicShift) - ((leftOverlayFixoffset+ innerCurveFixoffset) * regZPt);
		}
	}
	return regZvpt;
}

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
unsigned int RvcOverLay::convertTriangleFormat_punch(GLfloat srcCurvePoint[][3], GLfloat destCurvePoint[][3], unsigned int size, bool isEdgeEnable, bool isRightOverlay, int edge_region,bool /*isWoffset*/,GLfloat TriWidth)
{
	//	TRC_DBG( RvcAppOverlayPts, "RvcOverLay::convertTriangleFormat_punch is Entered");
	unsigned int i = 0;
	unsigned int totalPts = 0;
	unsigned int edgePts = 0;
	//	GLfloat TriWidth = 0.03;
	//	GLfloat edgeZHt = TriWidth + 0.01;
	// if(true == isWoffset)	TriWidth = TriWidth+ 0.008;
	// else TriWidth = 0.05;
	unsigned int triPts = 0;

	if (edge_region == 1){
		EdgeHeightZ = 0.08;
	}
	else if (edge_region == 2) {
		EdgeHeightZ = 0.12;
	}
	else if (edge_region ==3){
		EdgeHeightZ = 0.20;
	}
	else {
		EdgeHeightZ = 0.12;
	}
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
	
		// Triangle points for Zone edge region points.
		if (true == isEdgeEnable)
		{
			edgePts = totalPts;

			destCurvePoint[edgePts][0] = destCurvePoint[edgePts - 4][0]; // Point 1.
			destCurvePoint[edgePts][2] = destCurvePoint[edgePts - 4][2];

			//  destCurvePoint[edgePts+1][0] = destCurvePoint[edgePts][0];  // Point 2.
			destCurvePoint[edgePts + 1][0] = getRegionXPts((destCurvePoint[edgePts][2] - EdgeHeightZ), isRightOverlay); // Point 2.
			destCurvePoint[edgePts + 1][2] = destCurvePoint[edgePts][2] - EdgeHeightZ;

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
	

	ALOGV("RVCGuidance convert two point 6 point and draw line");

	return totalPts;
}


unsigned int RvcOverLay::convertTriangleFormat(GLfloat srcCurvePoint[][3], GLfloat destCurvePoint[][3], unsigned int size, bool isEdgeEnable, bool isRightOverlay, int edge_region,bool /*isWoffset*/)
{
	//	TRC_DBG( RvcAppOverlayPts, "RvcOverLay::convertTriangleFormat is Entered");
	unsigned int i = 0;
	unsigned int totalPts = 0;
	unsigned int edgePts = 0;
	//	GLfloat TriWidth = 0.03;
	//	GLfloat edgeZHt = TriWidth + 0.01;
	// if(true == isWoffset)	TriWidth = TriWidth+ 0.008;
	// else TriWidth = 0.05;
	unsigned int triPts = 0;

	if (edge_region == 1){
		EdgeHeightZ = 0.12;
	}
	else if (edge_region == 2) {
		EdgeHeightZ = 0.18;
	}
	else if (edge_region ==3){
		EdgeHeightZ = 0.26;
	}
	else {
		EdgeHeightZ = 0.14;
	}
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
	
		// Triangle points for Zone edge region points.
		if (true == isEdgeEnable)
		{
			edgePts = totalPts;

			destCurvePoint[edgePts][0] = destCurvePoint[edgePts - 4][0]; // Point 1.
			destCurvePoint[edgePts][2] = destCurvePoint[edgePts - 4][2];

			//  destCurvePoint[edgePts+1][0] = destCurvePoint[edgePts][0];  // Point 2.
			destCurvePoint[edgePts + 1][0] = getRegionXPts((destCurvePoint[edgePts][2] - EdgeHeightZ), isRightOverlay); // Point 2.
			destCurvePoint[edgePts + 1][2] = destCurvePoint[edgePts][2] - EdgeHeightZ;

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
	

	ALOGV("RVCGuidance convert two point 6 point and draw line");

	return totalPts;
}
void RvcOverLay::createCenterBar_punch(GLfloat srcLeftPoint[][3], GLfloat srcRightPoint[][3], GLfloat destCenterPoint[][3], int lSz, int rSz, bool /*isBlink*/)
{

	//	float centerEdge = 0.3;
	destCenterPoint[0][0] = srcLeftPoint[lSz - 3][0] + centerEdge /*-0.1*/;
	destCenterPoint[0][2] = srcLeftPoint[lSz - 3][2] /*-0.1*/ ;

	destCenterPoint[1][0] = srcLeftPoint[lSz - 1][0] + centerEdge /*-0.1*/;
	destCenterPoint[1][2] = srcLeftPoint[lSz - 1][2] /*-0.1*/;

	destCenterPoint[2][0] = srcRightPoint[rSz - 3][0] - centerEdge;
	destCenterPoint[2][2] = srcRightPoint[rSz - 3][2];

	destCenterPoint[3][0] = destCenterPoint[2][0];
	destCenterPoint[3][2] = destCenterPoint[2][2];

	destCenterPoint[4][0] = destCenterPoint[1][0];
	destCenterPoint[4][2] = destCenterPoint[1][2];

	destCenterPoint[5][0] = srcRightPoint[rSz - 1][0] - centerEdge ;
	destCenterPoint[5][2] = srcRightPoint[rSz - 1][2] ;

	ALOGV("RVCGuidance x4 center bar punch");
}


void RvcOverLay::createCenterBar(GLfloat srcLeftPoint[][3], GLfloat srcRightPoint[][3], GLfloat destCenterPoint[][3], int lSz, int rSz, bool /*isBlink*/)
{

	//	float centerEdge = 0.3;
	destCenterPoint[0][0] = srcLeftPoint[lSz - 3][0] + centerEdge -0.1;
	destCenterPoint[0][2] = srcLeftPoint[lSz - 3][2] -0.1 ;

	destCenterPoint[1][0] = srcLeftPoint[lSz - 1][0] + centerEdge -0.1;
	destCenterPoint[1][2] = srcLeftPoint[lSz - 1][2] -0.1;

	destCenterPoint[2][0] = srcRightPoint[rSz - 3][0] - centerEdge;
	destCenterPoint[2][2] = srcRightPoint[rSz - 3][2];

	destCenterPoint[3][0] = destCenterPoint[2][0];
	destCenterPoint[3][2] = destCenterPoint[2][2];

	destCenterPoint[4][0] = destCenterPoint[1][0];
	destCenterPoint[4][2] = destCenterPoint[1][2];

	destCenterPoint[5][0] = srcRightPoint[rSz - 1][0] - centerEdge ;
	destCenterPoint[5][2] = srcRightPoint[rSz - 1][2] ;

	ALOGV("RVCGuidance x4 center bar ");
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
		DrawVertexPoints(mCurveTriange_GreenRightExtPts, mCurveTriange_GreenLeftExtPts, mGreenRtExtpts, mGreenLtExtpts,  greenColour); // Draw both left and right Green region dynamic overlays.
	}
	// Display Green Region.
	if ((true == mIsDispGreenZone))
	{
		if ((RVC_ZONE_GREEN == ZoneDetectRegion) && (false == blinkTimerFlg))
		{
			DrawVertexPoints(mCurveTriange_GreenRight, mCurveTriange_GreenLeft, mGreenRtpts - 6, mGreenLtpts - 6, greenColour ); // Draw both left and right Green region dynamic overlays.
	    DrawCenterVertexBar(mCurveCenter_Green, 6, greenColour);
  	}
		else
		{
			DrawVertexPoints(mCurveTriange_GreenRight, mCurveTriange_GreenLeft, mGreenRtpts, mGreenLtpts,  greenColour ); // Draw both left and right Green region dynamic overlays.
			DrawCenterVertexBar(mCurveCenter_Green, 6, greenColour);
		}
	}

	// Display Yellow Region.
	if (true == mIsDispYellowZone)
	{
		if ((RVC_ZONE_YELLOW == ZoneDetectRegion) && (true == blinkTimerFlg))
		{
			
		  DrawVertexPoints(mCurveTriange_YellowRight, mCurveTriange_YellowLeft, mYellowRtpts, mYellowLtpts,  yellowColour ); // Draw both left and right Yellow region dynamic overlays.
		  DrawCenterVertexBar(mCurveCenter_Yellow, 6, yellowColour);
		}
		else if ((RVC_ZONE_YELLOW == ZoneDetectRegion) && (false == blinkTimerFlg))
		{
    
		  DrawVertexPoints(mCurveTriange_YellowRight, mCurveTriange_YellowLeft, mYellowRtpts - 6, mYellowLtpts - 6, yellowColour ); // Draw both left and right Yellow region dynamic overlays.
		  DrawCenterVertexBar(mCurveCenter_Yellow, 6, yellowColour);
		}
		else
		{
   
		  DrawVertexPoints(mCurveTriange_YellowRight, mCurveTriange_YellowLeft, mYellowRtpts, mYellowLtpts, yellowColour); // Draw both left and right Yellow region dynamic overlays.
      	  DrawCenterVertexBar(mCurveCenter_Yellow, 6, yellowColour);
		}
	}

	// Display Red Region.
	if (true == mIsDispRedZone)
	{
		if ((RVC_ZONE_RED == ZoneDetectRegion) && (true == blinkTimerFlg))
		{
   
		DrawVertexPoints(mCurveTriange_RedRight, mCurveTriange_RedLeft, mRedRtpts, mRedLtpts,  redColour); // Draw both left and right red region dynamic overlays.
        DrawCenterVertexBar(mCurveCenter_Red, 6, redColour);
		}
		else if ((RVC_ZONE_RED == ZoneDetectRegion) && (false == blinkTimerFlg))
		{
   
		DrawVertexPoints(mCurveTriange_RedRight, mCurveTriange_RedLeft, mRedRtpts, mRedLtpts,redColour);
        DrawCenterVertexBar(mCurveCenter_Red, 6, redColour);
		}else{
        DrawVertexPoints(mCurveTriange_RedRight, mCurveTriange_RedLeft, mRedRtpts, mRedLtpts,  redColour); 
        DrawCenterVertexBar(mCurveCenter_Red, 6, redColour);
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
 if (configstaticorDynamicGuidance == 0){
	setStaticOverlayVrtxPts();
  ALOGD("only static guidance is shown based on config");
  }else if(configstaticorDynamicGuidance == 1){
  	setStaticOverlayVrtxPts();
	setDynamicOverlayVrtxPts();
  ALOGD("static & dynamic guidance is shown based on config");
  }else{
  ALOGD("config paramter is not set to know whether its static/dynamic guidance");
  }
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
	glEnable(GL_TEXTURE_2D);
	glEnable(GL_LINE_SMOOTH);
  glEnable(GL_MULTISAMPLE); 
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

	ALOGV("RVCGuidance DrawVertexPoints of left and right curve ");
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
	ALOGV("RVCGuidance DrawCenterVertexBar of x4");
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

	ALOGV("shader init callled initShaderUniforms");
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

	ALOGV("generateViewMatrix for projection called");
}
/**
 * @fn setTyreAngle
 * @brief
 * This method set the Wheel angle based on steering angle.
 * None
 */
void RvcOverLay::setTyreAngle_punch(float tyreAng)
{
	 unsigned int i, tblID = 0;
	float sasAng = tyreAng;
	GLfloat tmpAngle = 0;
	if (RVC_OVERLAY_DYNAMIC == mOverlayeType)
	{
		if (-552.99 >= sasAng)
		{
			tblID = 0;
		}
		else if (-552.99 <= sasAng && -459.99 >= sasAng)
		{
			for (i = 0; i <= 100; i++)
			{
				if (floor(RVC_SAS_WheelAngle_punch[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (-459.99 < sasAng && -367.9999 >= sasAng)
		{
			for (i = 101; i <= 200; i++)
			{
				if (floor(RVC_SAS_WheelAngle_punch[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (-367.9999 < sasAng && -275.99 >= sasAng)
		{
			for (i = 201; i <= 300; i++)
			{
				if (floor(RVC_SAS_WheelAngle_punch[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (-275.99 < sasAng && -183.99 >= sasAng)
		{
			for (i = 301; i <= 400; i++)
			{
				if (floor(RVC_SAS_WheelAngle_punch[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (-183.99 < sasAng && -91.99 >= sasAng)
		{
			for (i = 401; i <= 500; i++)
			{
				if (floor(RVC_SAS_WheelAngle_punch[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (-91.99 < sasAng && 0 >= sasAng)
		{
			for (i = 501; i <= 600; i++)
			{
				if (floor(RVC_SAS_WheelAngle_punch[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (0 < sasAng && 92.99 >= sasAng)
		{
			for (i = 601; i <= 700; i++)
			{
				if (floor(RVC_SAS_WheelAngle_punch[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (92.99 < sasAng && 184.99 >= sasAng)
		{
			for (i = 701; i <= 800; i++)
			{
				if (floor(RVC_SAS_WheelAngle_punch[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (184.99 < sasAng && 276.99 >= sasAng)
		{
			for (i = 801; i <= 900; i++)
			{
				if (floor(RVC_SAS_WheelAngle_punch[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (276.99 < sasAng && 369.99 >= sasAng)
		{
			for (i = 901; i <= 1000; i++)
			{
				if (floor(RVC_SAS_WheelAngle_punch[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (369.99 < sasAng && 461.99 >= sasAng)
		{
            		for (i = 1001; i <= 1100; i++)
      			{
       				if (floor(RVC_SAS_WheelAngle_punch[i].SteeringAngle) == floor(sasAng))
        			{
         			tblID = i;
         			break;
        			}
     		 	}
   		}
	        else if (461.99 < sasAng && 553.99 >= sasAng)
                {
            		for (i = 1101; i <= 1200; i++)
                	{
                        	if (floor(RVC_SAS_WheelAngle_punch[i].SteeringAngle) == floor(sasAng))
                        	{
                                tblID = i;
                                break;
                        	}
                	}
                }

    		else if (553.99 < sasAng){
			tblID = 1200;
		}
		
		tmpAngle = RVC_SAS_WheelAngle_punch[tblID].RHWheelAngle;
		fTyreAngle = -(tmpAngle);
		shiftFactor = tblID + 1; //For dynamic guidelines shift
	}

	else
	{
		fTyreAngle = 0; 
	
	}
	initDynamicOverlayVrtxPts();

	ALOGD("RVCGuidance setTyreAngle Punch ");
}
void RvcOverLay::setTyreAngle_tiago(float tyreAng)
{
	 unsigned int i, tblID = 0;
	float sasAng = tyreAng;
	GLfloat tmpAngle = 0;
	if (RVC_OVERLAY_DYNAMIC == mOverlayeType)
	{
		if (-552.99 >= sasAng)
		{
			tblID = 0;
		}
		else if (-552.99 <= sasAng && -459.99 >= sasAng)
		{
			for (i = 0; i <= 100; i++)
			{
				if (floor(RVC_SAS_WheelAngle_tiago[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (-459.99 < sasAng && -367.9999 >= sasAng)
		{
			for (i = 101; i <= 200; i++)
			{
				if (floor(RVC_SAS_WheelAngle_tiago[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (-367.9999 < sasAng && -275.99 >= sasAng)
		{
			for (i = 201; i <= 300; i++)
			{
				if (floor(RVC_SAS_WheelAngle_tiago[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (-275.99 < sasAng && -183.99 >= sasAng)
		{
			for (i = 301; i <= 400; i++)
			{
				if (floor(RVC_SAS_WheelAngle_tiago[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (-183.99 < sasAng && -91.99 >= sasAng)
		{
			for (i = 401; i <= 500; i++)
			{
				if (floor(RVC_SAS_WheelAngle_tiago[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (-91.99 < sasAng && 0 >= sasAng)
		{
			for (i = 501; i <= 600; i++)
			{
				if (floor(RVC_SAS_WheelAngle_tiago[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (0 < sasAng && 93.99 >= sasAng)
		{
			for (i = 601; i <= 700; i++)
			{
				if (floor(RVC_SAS_WheelAngle_tiago[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (93.99 < sasAng && 187.99 >= sasAng)
		{
			for (i = 701; i <= 800; i++)
			{
				if (floor(RVC_SAS_WheelAngle_tiago[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (187.99 < sasAng && 281.99 >= sasAng)
		{
			for (i = 801; i <= 900; i++)
			{
				if (floor(RVC_SAS_WheelAngle_tiago[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (281.99 < sasAng && 375.99 >= sasAng)
		{
			for (i = 901; i <= 1000; i++)
			{
				if (floor(RVC_SAS_WheelAngle_tiago[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (375.99 < sasAng && 469.99 >= sasAng)
		{
            		for (i = 1001; i <= 1100; i++)
      			{
       				if (floor(RVC_SAS_WheelAngle_tiago[i].SteeringAngle) == floor(sasAng))
        			{
         			tblID = i;
         			break;
        			}
     		 	}
   		}
	        else if (469.99 < sasAng && 562.99 >= sasAng)
                {
            		for (i = 1101; i <= 1200; i++)
                	{
                        	if (floor(RVC_SAS_WheelAngle_tiago[i].SteeringAngle) == floor(sasAng))
                        	{
                                tblID = i;
                                break;
                        	}
                	}
                }

    		else if (562.99 < sasAng){
			tblID = 1200;
		}
		
		tmpAngle = RVC_SAS_WheelAngle_tiago[tblID].RHWheelAngle;
		fTyreAngle = -(tmpAngle);
		shiftFactor = tblID + 1; //For dynamic guidelines shift
	}

	else
	{
		fTyreAngle = 0; 
	
	}
	initDynamicOverlayVrtxPts();

	ALOGD("RVCGuidance setTyreAngle Tiago ");
}
void RvcOverLay::setTyreAngle(float tyreAng)
{
	unsigned int i, tblID = 0;
	float sasAng = tyreAng;
	GLfloat tmpAngle = 0;
	if (RVC_OVERLAY_DYNAMIC == mOverlayeType)
	{
		if (-598.00 >= sasAng)
		{
			tblID = 0;
		}
		else if (-597.99 <= sasAng && -496.99 >= sasAng)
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
		else if (-496.99 < sasAng && -397.9999 >= sasAng)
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
		else if (-397.9999 < sasAng && -297.99 >= sasAng)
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
		else if (-297.99 < sasAng && -198.99 >= sasAng)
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
		else if (-198.99 < sasAng && -98.99 >= sasAng)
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
		else if (-98.99 < sasAng && 0 >= sasAng)
		{
			for (i = 501; i <= 600; i++)
			{
				if (floor(RVC_SAS_WheelAngle[i].SteeringAngle) == floor(sasAng))
				{
					tblID = i;
					break;
				}
			}
		}
		else if (0 < sasAng && 97.99 >= sasAng)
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
		else if (97.99 < sasAng && 194.99 >= sasAng)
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
		else if (194.99 < sasAng && 291.99 >= sasAng)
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
		else if (291.99 < sasAng && 388.99 >= sasAng)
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
		else if (388.99 < sasAng && 486.99 >= sasAng)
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
	        else if (486.99 < sasAng && 583.99 >= sasAng)
                {
            for (i = 1101; i <= 1200; i++)
                {
                        if (floor(RVC_SAS_WheelAngle[i].SteeringAngle) == floor(sasAng))
                        {
                                tblID = i;
                                break;
                        }
                 }
                }

    	else if (584 < sasAng){
			tblID = 1200;
		}
		tmpAngle = RVC_SAS_WheelAngle[tblID].RHWheelAngle;
		fTyreAngle = -(tmpAngle);
		shiftFactor = tblID + 1; //For dynamic guidelines shift
	}

	else
	{
		fTyreAngle = 0; 
	
	}
	initDynamicOverlayVrtxPts();

	ALOGD("RVCGuidance setTyreAngle");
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
	uint16_t redMax = 40;
	uint16_t yellowMax = 80;
	uint16_t greenMax = 125;

	// Set the Zone limit bsed on sensor type.
	if (0 == mRearNoSensor)
	{
		redMax = 40;
		yellowMax = 80;
		greenMax = 125;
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
      	    mRedRegionPts=0.1;
		}
		else
		{
			mRedRegionPts = vtxPts;
    
		}
		ZoneDetectRegion = RVC_ZONE_RED;
		mIsDispRedZone = true;
		mIsDispYellowZone = false;
		mIsDispGreenZone = false;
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
		mRedRegionPts = RedRegionLength;
		ZoneDetectRegion = RVC_ZONE_YELLOW;
		mIsDispRedZone = true;
		mIsDispYellowZone = true;
		mIsDispGreenZone = false;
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
		mRedRegionPts = RedRegionLength;
		mYellowRegionPts = YellowRegionLength;
		ZoneDetectRegion = RVC_ZONE_GREEN;
		mIsDispRedZone = true;
		mIsDispYellowZone = true;
		mIsDispGreenZone = true;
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
	}
	if (Variant ==9){
		initDynamicOverlayVrtxPts_punch();
	}
	else if (Variant==16 || Variant==18){
		initDynamicOverlayVrtxPts_tigor();
	}
	else if (Variant == 15 || Variant==17 ){
             /* mRedRegionPts = RedRegionLength;
                mYellowRegionPts = YellowRegionLength;
                mGreenRegionPts = GreenRegionLength;
               	mIsDispRedZone = true;
                mIsDispYellowZone = true;
                mIsDispGreenZone = true;
                ZoneDetectRegion = RVC_ZONE_NONE;*/
		initDynamicOverlayVrtxPts_tiago();
	}
	else {
		initDynamicOverlayVrtxPts();
	}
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
void RvcOverLay::initRvcCalibration_tigor()
{
	TriWidth = 0.070;	// old value 0.06
	EdgeHeightZ = 0.01; // old value 0.07  // TriWidth+0.01;
	EdgeLength = 0.15;
	staticOverlay = 8.5f;
	centerEdge = 0.40;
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
			RedZoneLen = 40;
			YellowZoneLen = 80;
			GreenZoneLen = 120;
		}
	}
	else
	{
		if (0 == mRearNoSensor)
		{
			RedRegionLength = 0.14f;
			YellowRegionLength = 0.72f;
			GreenRegionLength = 0.91f;
			RedZoneLen = 40;
			YellowZoneLen = 80;
			GreenZoneLen = 120;
		}
		else
		{
			RedRegionLength = 0.50f;
			YellowRegionLength = 1.2f;
			GreenRegionLength = 2.05f;
			RedZoneLen = 40;
			YellowZoneLen = 80;
			GreenZoneLen = 120;
		}
	}
	mRedRegionPts = RedRegionLength;
	mYellowRegionPts = YellowRegionLength;
	mGreenRegionPts = GreenRegionLength;

	mGreenRightExtPts =7.0f;
	mGreenLeftExtPts = 7.0f;

     //Read from file and tune
     /*std::ifstream inputFile("/data/res_tigor.txt");

     // Check if the file opened successfully
     if (!inputFile) {
         std::cerr << "Error opening file!" << std::endl;
         //return 1; // Exit with an error code
     }

     // Declare variables to hold the integers
     int num1, num2 ;
     float num3, num4 ;

     // Read integers from the file and assign to variables
     inputFile >> num1 >> num2 >> num3 >> num4;

     // Check if the reading was successful
     if (inputFile.fail()) {
         std::cerr << "Error reading integers from file!" << std::endl;
         //return 1; // Exit with an error code
     }

     // Output the values assigned to variables
     std::cout << "Read numbers: " << num1 << ", " << num2 << ", "
               << num3 << ", " << num4 <<std::endl;

     // Close the file
     inputFile.close();
     */


	RIGHT_CURVE_START_POS_X = 0.672/*num3*/;//0.65f; // 1.1- normal
        LEFT_CURVE_START_POS_X = -0.565/*num4*/;//-0.65;

	mSensorZoneRange = 300;

	RedBlkTimer = 250;
	YellowBlkTimer = 500;
	GreenBlkTimer = 800;

	WHEELBASE = 2.80f;
	VEHICLE_WIDTH = 2.22f;

	REAR_OVERHANG = 1.2;

	CAMERA_HEIGHT = 1.0;
	
	CAMERA_FAR_VIEW = 8.0;
	
	GL_VIEWPORT_X = 0;

	GL_VIEWPORT_Y = 0;

	GL_VIEWPORT_WIDTH = 1285/*num1*/;//1290;
        GL_VIEWPORT_HEIGHT = 613/*num2*/;//630;

	xoffsetInner = 1.0;
	xoffsetOuter = 1.0;

	xoffsetInnerCali = 1.0;
	xoffsetOuterCali = 1.0;

	wideView = 0.0;
	offsetView = 1.0;
	rightOverlayFixoffset = 0.05; //(0.35/5) >> 1.35, Max Z pts:5
	leftOverlayFixoffset = 0.03;
	isDisableOverlay = false;

	ALOGD("initRvcCalibration tigor");
}
void RvcOverLay::initRvcCalibration_punch()
{

	TriWidth = 0.060;	// old value 0.06
	EdgeHeightZ = 0.01; // old value 0.07  // TriWidth+0.01;
	EdgeLength = 0.15;
	staticOverlay = 7.0f;
	centerEdge = 0.40;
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
			RedZoneLen = 40;
			YellowZoneLen = 80;
			GreenZoneLen = 120;
		}
	}
	else
	{
		if (0 == mRearNoSensor)
		{
			RedRegionLength = 0.14f;
			YellowRegionLength = 0.72f;
			GreenRegionLength = 0.91f;
			RedZoneLen = 40;
			YellowZoneLen = 80;
			GreenZoneLen = 120;
		}
		else
		{
			RedRegionLength = 0.47f;
			YellowRegionLength = 1.17f;
			GreenRegionLength = 2.0f;
			RedZoneLen = 40;
			YellowZoneLen = 80;
			GreenZoneLen = 120;
		}
	}
	mRedRegionPts = RedRegionLength;
	mYellowRegionPts = YellowRegionLength;
	mGreenRegionPts = GreenRegionLength;

	mGreenRightExtPts =7.0f;
	mGreenLeftExtPts = 7.0f;

	RIGHT_CURVE_START_POS_X = 0.63f; // 1.1- normal
        LEFT_CURVE_START_POS_X = -0.65;

	mSensorZoneRange = 300;

	RedBlkTimer = 250;
	YellowBlkTimer = 500;
	GreenBlkTimer = 800;

	WHEELBASE = 2.80f;
	VEHICLE_WIDTH = 2.22f;

	REAR_OVERHANG = 1.2;

	CAMERA_HEIGHT = 1.0;
	
	CAMERA_FAR_VIEW = 8.0;
	
	GL_VIEWPORT_X = 0;

	GL_VIEWPORT_Y = 0;

	GL_VIEWPORT_WIDTH = 1300;
        GL_VIEWPORT_HEIGHT = 600;
	
	xoffsetInner = 1.0;
	xoffsetOuter = 1.0;

	xoffsetInnerCali = 1.0;
	xoffsetOuterCali = 1.0;

	wideView = 0.0;
	offsetView = 1.0;
	rightOverlayFixoffset = 0.05; //(0.35/5) >> 1.35, Max Z pts:5
	leftOverlayFixoffset = 0.03;  
	isDisableOverlay = false;
 
	ALOGD("initRvcCalibration punch");
}

void RvcOverLay::initRvcCalibration_tiago()
{

	TriWidth = 0.07;	// old value 0.06
	EdgeHeightZ = 0.01; // old value 0.07  // TriWidth+0.01;
	EdgeLength = 0.15;
	staticOverlay = 18.0f;
	centerEdge = 0.40;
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
			RedZoneLen = 40;
			YellowZoneLen = 80;
			GreenZoneLen = 120;
		}
	}
	else
	{
		if (0 == mRearNoSensor)
		{
			RedRegionLength = 0.14f;
			YellowRegionLength = 0.72f;
			GreenRegionLength = 0.91f;
			RedZoneLen = 40;
			YellowZoneLen = 80;
			GreenZoneLen = 120;
		}
		else
		{
			RedRegionLength = 0.12f;
			YellowRegionLength = 0.97f;
			GreenRegionLength = 1.92;
			RedZoneLen = 40;
			YellowZoneLen = 80;
			GreenZoneLen = 120;
		}
	}
	mRedRegionPts = RedRegionLength;
	mYellowRegionPts = YellowRegionLength;
	mGreenRegionPts = GreenRegionLength;

	mGreenRightExtPts =7.0f;
	mGreenLeftExtPts = 7.0f;

     //Read file and calibrate 
     /*
     std::ifstream inputFile("/data/res.txt");
     // Check if the file opened successfully
     if (!inputFile) {
         std::cerr << "Error opening file!" << std::endl;
         //return 1; // Exit with an error code
     }
 
     // Declare variables to hold the integers
     int num1, num2 ,enum1,enum2;
     float num3, num4 , enum3 ,enum4;
 
     // Read integers from the file and assign to variables
     inputFile >> num1 >> num2 >> num3 >> num4 >> enum1 >> enum2 >> enum3 >> enum4;
 
     // Check if the reading was successful
     if (inputFile.fail()) {
         std::cerr << "Error reading integers from file!" << std::endl;
         //return 1; // Exit with an error code
     }
 
     // Output the values assigned to variables
     std::cout << "Read numbers: " << num1 << ", " << num2 << ", "
               << num3 << ", " << num4 << enum1 <<enum2<<enum3<<enum4<<std::endl;
 
     // Close the file
     inputFile.close();
     */
 	
	RIGHT_CURVE_START_POS_X = 0.672/*num3*/;//0.685f; // 1.1- normal
        LEFT_CURVE_START_POS_X = -0.635/*num4*/;//-0.66;
	if (Variant ==17){
		 RIGHT_CURVE_START_POS_X = 0.688/*enum3*/;//0.685f; // 1.1- normal
        	 LEFT_CURVE_START_POS_X = -0.650/*enum4*/;//-0.66;
	}
	mSensorZoneRange = 300;

	RedBlkTimer = 250;
	YellowBlkTimer = 500;
	GreenBlkTimer = 800;

	WHEELBASE = 2.80f;
	VEHICLE_WIDTH = 2.22f;

	REAR_OVERHANG = 1.2;

	CAMERA_HEIGHT = 1.0;

	CAMERA_FAR_VIEW = 8.0;

	GL_VIEWPORT_X = 0;
	GL_VIEWPORT_Y = 0;


	
	GL_VIEWPORT_WIDTH = 1318/*num1*/;
        GL_VIEWPORT_HEIGHT = 550/*num2*/;

	if (Variant ==17){
		GL_VIEWPORT_WIDTH = 1320/*enum1*/;
                GL_VIEWPORT_HEIGHT = 543/*enum2*/;
        }

	xoffsetInner = 1.0;
	xoffsetOuter = 1.0;

	xoffsetInnerCali = 1.0;
	xoffsetOuterCali = 1.0;

	wideView = 0.0;
	offsetView = 1.0;
	rightOverlayFixoffset = 0.05; //(0.35/5) >> 1.35, Max Z pts:5
	leftOverlayFixoffset = 0.03;
	isDisableOverlay = false;

	ALOGD("initRvcCalibration tiago");
}
void RvcOverLay::initRvcCalibration()
{

	TriWidth = 0.09;	// old value 0.06
	EdgeHeightZ = 0.14; // old value 0.07  // TriWidth+0.01;
	EdgeLength = 0.30;
	staticOverlay = 12.0f;
	centerEdge = 0.9;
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
			RedZoneLen = 40;
			YellowZoneLen = 80;
			GreenZoneLen = 120;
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
			RedRegionLength = 0.7f;
			YellowRegionLength = 1.7f;
			GreenRegionLength = 2.8f;
			RedZoneLen = 40;
			YellowZoneLen = 80;
			GreenZoneLen = 120;
		}
	}
	mRedRegionPts = RedRegionLength;
	mYellowRegionPts = YellowRegionLength;
	mGreenRegionPts = GreenRegionLength;

	mGreenRightExtPts = 12.0f;
	mGreenLeftExtPts = 12.0f;

	RIGHT_CURVE_START_POS_X = 0.80f;//05f; // 1.1- normal
	LEFT_CURVE_START_POS_X = -0.82f; //-1.05f;
	mSensorZoneRange = 300;

	RedBlkTimer = 250;
	YellowBlkTimer = 500;
	GreenBlkTimer = 800;

	WHEELBASE = 2.80f;
	VEHICLE_WIDTH = 2.22f;

	REAR_OVERHANG = 1.2;

	CAMERA_HEIGHT = 1.0;
	
	CAMERA_FAR_VIEW = 8.0;

	GL_VIEWPORT_X = 0;

	GL_VIEWPORT_Y = 0;

	GL_VIEWPORT_WIDTH = 1290;
	GL_VIEWPORT_HEIGHT = 510;
	xoffsetInner = 1.0;
	xoffsetOuter = 1.0;

	xoffsetInnerCali = 1.0;
	xoffsetOuterCali = 1.0;

	wideView = 0.0;
	offsetView = 1.0;
	rightOverlayFixoffset = 0.05; //(0.35/5) >> 1.35, Max Z pts:5
	leftOverlayFixoffset = 0.03;  
	isDisableOverlay = false;
 
	ALOGD("initRvcCalibration");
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
