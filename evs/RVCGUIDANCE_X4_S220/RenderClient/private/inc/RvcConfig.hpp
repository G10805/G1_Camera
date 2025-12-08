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
 
 
#ifndef _RVCCONFIG_H_
#define _RVCCONFIG_H_

#define DISPLAY_HEIGHT (600)

/* width of the display */
#define DISPLAY_WIDTH

#define DISTANCE_MARKER_RED_HEIGHT (0.3)

/* height of distance marker Yellow
 * to be calibrated depending upon distance information from RPAS module */
#define DISTANCE_MARKER_YELLOW_HEIGHT (0.5)

/* height of distance marker Green
 * to be calibrated depending upon distance information from RPAS module */
#define DISTANCE_MARKER_GREEN_HEIGHT (1.1)

/* height of distance marker Blue
 * to be calibrated depending upon the requirements */
#define DISTANCE_MARKER_BLUE_HEIGHT (5.0 - DISTANCE_MARKER_RED_HEIGHT - \
                                     DISTANCE_MARKER_YELLOW_HEIGHT - DISTANCE_MARKER_GREEN_HEIGHT)

/* colour intensity of distance marker
 * this will control the intensity of all colours */
#define DISTANCE_MARKER_INTENSITY (0.4)

/* transparency of distance marker
 * this will control the transparency of all colours */
#define DISTANCE_MARKER_TRANSPARENCY (0.5)

/* width of guidelines */
#define GUIDELINE_WIDTH (12.0)

/* colour and transparency of guidelines */
#define GUIDELINE_COLOUR_RED (1.0)
#define GUIDELINE_COLOUR_GREEN (0.7)
#define GUIDELINE_COLOUR_BLUE (0.0)
#define GUIDELINE_ALPHA (1.0)

/* maximum angle till which sweep curve will be calculated; this will control
 * the depth of curve; lesser the value, lesser will be the depth.
 * curve will be drawn from 0 till MAX_SWEEP_ANGLE. To be configured
 * separately for inner and outer curves
 * This shall not exceed 90 degrees */
#define MAX_SWEEP_ANGLE_INNER (90)
#define MAX_SWEEP_ANGLE_OUTER (90)

/* curve resolution; controls the number of vertexes in curve
 * lesser the resolution, greater will be the accuracy but more CPU load
 * 1.0 is quite sufficient */
#define CURVE_RESOLUTION (0.2)

#define CURVE_REGIONRESOLUTION (0.4)
/* line resolution; controls the number of vertexes in straight line
 * lesser the resolution, greater will be the accuracy but more CPU load
 * 1.0 is quite sufficient */
#define LINE_RESOLUTION (0.10f)
#define LINE_RESOLUTION_STAT (1.0f)
#define LINE_RESOLUTION_DYN (1.00f)

/* gluLookAt() parameters */

/* camera position parameters */
#define CAMERA_X_POS (0.0)
#define CAMERA_Y_POS (-CAMERA_HEIGHT)
#define CAMERA_Z_POS (-CAMERA_HEIGHT)

/* object position parameters */
#define OBJECT_X_POS (0.0)
#define OBJECT_Y_POS (FAR)
#define OBJECT_Z_POS (FAR)

#define UP_VIEW_Y (-1.0) /* this should not be changed */

/* gluPerspective() parameters */

/* camera properties */
#define CAMERA_VERTICAL_FIED_OF_VIEW (113.0)
#define CAMERA_HORIZONTAL_FIED_OF_VIEW (150.0)

// extern struct window;

#endif // RVCCONFIG_H_
