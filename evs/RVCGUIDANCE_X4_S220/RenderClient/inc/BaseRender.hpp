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
