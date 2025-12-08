/******************************************************************************
 *                      Copyright Statement
 *              CONFIDENTIAL VISTEON CORPORATION
 *
 *  This is an unpublished work of authorship, which contains trade secrets,
 *  created in 2017. Visteon Corporation owns all rights to this work and
 *  intends to maintain it in confuiDataIdence to preserve its trade secret status.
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
 *  Module:             BaseRender.cpp
 *  Description:        This file contains implementation for shader and render
 *
 *
 *  Author:             chethan TC-->ctc@visteon.com
 *  Compiler/Assembler:
 *  Target Hardware:
 *  Date:               06-03-2023
 *
 ******************************************************************************
 *  History:
 ******************************************************************************
 *  06-03-2023     v0.01   ctc      Initial version
 ******************************************************************************/

/******************************************************************************
 *                                 System Includes                            *
 ******************************************************************************/
#include <unistd.h>
/******************************************************************************
 *                                 Project Includes                           *
 ******************************************************************************/
#include "BaseRender.hpp"

/******************************************************************************
 *                                 Namespace Declarations                     *
 ******************************************************************************/
/******************************************************************************
 *                                 Macro Definitions                          *
 ******************************************************************************/
/******************************************************************************
 *                                 Enumeration Declaration                    *
 ******************************************************************************/
/******************************************************************************
 *                                 Type Declaration                           *
 ******************************************************************************/
/******************************************************************************
 *                               Application Implementation                  *
 ******************************************************************************/
bool BaseRender::bAnimationWindowActive = false;
bool BaseRender::bRVCOverlayWindowActive = false;
bool BaseRender::bRevAniEndNtfy = false;
bool BaseRender::bCommLinkUp = false;
bool BaseRender::bDisplayON = false;
bool BaseRender::bReqDisplayState = false;
bool BaseRender::bAnimPending = false;
bool BaseRender::bRevRvcGuiRenderAck = false;

/**
 * \fn Default Constructor
 * \brief
 *  The user of this class is intended to construct in the either of
 *  the ways stated above in this file.
 */
BaseRender::BaseRender()
{
}

/**
 * \fn Copy Constructor
 * \brief
 *  The user of this class is intended to construct in the either of
 *  the ways stated above in this file.
 */
BaseRender::BaseRender(const BaseRender &)
{
}

/**
 * \fn BaseRender operator
 * \brief
 *  The user of this class should not use assignment operator.
 */
BaseRender &BaseRender::operator=(const BaseRender &)
{
   BaseRender *pBaseRenderInstance = NULL;
   return *pBaseRenderInstance;
}

/**
 * @fn ~BaseShader
 * @brief
 *  Destructor
 */
BaseRender::~BaseRender()
{
}
