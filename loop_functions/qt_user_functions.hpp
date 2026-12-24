/*
 * Exercise 4 - what the ARGoS window draws. Don't modify.
 *   - the midline, and each nest as a disc of its team's color
 *   - every robot on a disc of its team's color (white while stunned), with a ring while immune
 *   - the reach of every flag lying on the ground
 *   - the clock, and the winner once there is one
 */
#ifndef CTF_QT_USER_FUNCTIONS_HPP
#define CTF_QT_USER_FUNCTIONS_HPP

#include <argos3/plugins/simulator/visualizations/qt-opengl/qtopengl_user_functions.h>

namespace argos {

   class CCtfReferee;

   class CCtfQTUserFunctions : public CQTOpenGLUserFunctions {
   public:
      CCtfQTUserFunctions();
      void DrawInWorld() override;
   private:
      CCtfReferee& m_cReferee;
   };
}

#endif
