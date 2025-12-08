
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
 
#ifndef __BASER_RENDER_H__
#define __BASER_RENDER_H__

class BaseRender
{
public:
  /**
   * @fn Default Constructor
   * @brief
   *  The user of this class is intended to construct in the either of
   *  the ways stated above in this file.
   */
  BaseRender();
  /**
   * @fn ~BaseRender
   * @brief
   *  Destructor
   */
  virtual ~BaseRender();
  virtual void init() {}
  virtual void renderFrames() {}
  virtual void deleteResourse() {}

    static bool bAnimationWindowActive;
  static bool bRVCOverlayWindowActive;

  static bool bRevAniEndNtfy;
  static bool bCommLinkUp;
  static bool bDisplayON;
  static bool bReqDisplayState;
  static bool bAnimPending;
  static bool bRevRvcGuiRenderAck;

private:
  /**
   * @fn Copy Constructor
   * @brief
   *  The user of this class is intended to construct in the either of
   *  the ways stated above in this file.
   */
  BaseRender(const BaseRender &);
  /**
   * @fn Assignment operator
   * @brief
   *  The user of this class should not use assignment operator.
   */
  BaseRender &operator=(const BaseRender &);

protected:
};

#endif //__BASER_RENDER_H__
