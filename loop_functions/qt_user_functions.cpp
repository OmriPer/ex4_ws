/*
 * Exercise 4 - what the ARGoS window draws. Don't modify. See qt_user_functions.hpp.
 */
#include "qt_user_functions.hpp"
#include "ctf_referee.hpp"
#include <argos3/core/simulator/simulator.h>
#include <argos3/core/utility/math/ray3.h>
#include <argos3/plugins/robots/pi-puck/simulator/pipuck_entity.h>
#include <iomanip>
#include <sstream>

namespace argos {

   CCtfQTUserFunctions::CCtfQTUserFunctions() :
      m_cReferee(dynamic_cast<CCtfReferee&>(CSimulator::GetInstance().GetLoopFunctions())) {}

   void CCtfQTUserFunctions::DrawInWorld() {
      if (!m_cReferee.Legal()) return;
      const SCtfMap& sMap = m_cReferee.Map();
      const CColor cTeam[2] = {CColor(120, 150, 255), CColor(255, 130, 130)};
      /* midline */
      DrawRay(CRay3(CVector3(sMap.MidX(), sMap.Corner.GetY(), 0.002),
                    CVector3(sMap.MidX(), sMap.Corner.GetY() + sMap.Height, 0.002)), CColor::GRAY50, 2.0);
      /* nests */
      for (int t = 0; t < 2; ++t)
         DrawCircle(CVector3(sMap.Nest[t].GetX(), sMap.Nest[t].GetY(), 0.002), CQuaternion(),
                    SCtfMap::NEST_RADIUS, cTeam[t], true);
      /* every robot on a disc of its team's color: white while stunned, ringed while immune */
      Real fNow = m_cReferee.Now();
      for (const auto& s : m_cReferee.Robots()) {
         CVector3 c = s.LastPos; c.SetZ(0.003);
         DrawCircle(c, CQuaternion(), 0.055, fNow < s.StunUntil ? CColor::WHITE : (s.Team == BLUE ? CColor::BLUE : CColor::RED), true);
         if (fNow >= s.StunUntil && fNow < s.ImmuneUntil) DrawCircle(c, CQuaternion(), 0.07, CColor::GRAY40, false);
      }
      /* flags on the ground: their reach */
      for (int t = 0; t < 2; ++t) {
         const auto& f = m_cReferee.Flag(ETeam(t));
         if (f.CarriedBy < 0)
            DrawCircle(CVector3(f.Position.GetX(), f.Position.GetY(), 0.004), CQuaternion(),
                       CCtfReferee::FLAG_REACH, t == BLUE ? CColor::CYAN : CColor::MAGENTA, false);
      }
      /* the clock */
      std::ostringstream c;
      c << std::fixed << std::setprecision(1) << fNow << " s   " << m_cReferee.TeamLabel(BLUE) << " (blue) vs "
        << m_cReferee.TeamLabel(RED) << " (red)";
      if (m_cReferee.Winner() >= 0) c << "   -> " << TeamName(ETeam(m_cReferee.Winner())) << " wins";
      DrawText(CVector3(sMap.Corner.GetX(), sMap.Corner.GetY() + sMap.Height + 0.12, 0.01), c.str(), CColor::BLACK);
   }

   REGISTER_QTOPENGL_USER_FUNCTIONS(CCtfQTUserFunctions, "ctf_qt_user_functions")
}
