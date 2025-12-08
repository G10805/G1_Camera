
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

#ifndef zone_PDC_HPP_
#define zone_PDC_HPP_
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

using namespace std;

class pdcRender;


class pdczone
{
public:
  
  virtual ~pdczone();
  /**
   * @fn Copy Constructor
   * @brief
   *  The user of this class is intended to construct in the either of
   *  the ways stated above in this file.
   */
  pdczone(const pdczone &);
  /**
   * @fn Assignment operator
   * @brief
   *  The user of this class should not use assignment operator.
   */
  pdczone &operator=(const pdczone &);
  /**
   * @fn getInstance
   * @brief
   *  This method returns an instance of SystemRVCAnim.
   * @return An instance of SystemRVCAnim
   */
  static pdczone *getInstance();

  void pdcwindowinit(/*ANativeWindow*/ EGLNativeWindowType window, string PDC_varient);

  // void testPDC(int senState1,int senState2,int senState3,int senState4);

  void Draw4RearsensorPDC(int senState1, int senState2, int senState3, int senState4);

  void Draw3RearsensorPDC(int senState1, int senState2, int senState3);

  void Draw2RearsensorPDC(int senState1, int senState2,int pdcrearfault,int pdcfrontfault);

  void Draw4RearS_2Fronts(int senState1, int senState2, int senState3, int senState4, int FsenState1, int FsenState2);

  void Draw3RearS_2Fronts(int senState1, int senState2, int senState3, int FsenState1, int FsenState2);

  void Draw2RearS_2Fronts(int senState1, int senState2, int FsenState1, int FsenState2,int pdcrearfault,int pdcfrontfault);

  void RenderThread();

  void pdclibtest();
  
  void releaseresource();

private:
  /**
   * @fn Default private Constructor
   * @brief
   *  The user of this class is intended to construct in the either of
   *  the ways stated above in this file.
   */
  pdczone();

  static pdczone *OBJzone;
};
#endif /* SYSTEM_RVC_ANIM_HPP_ */
