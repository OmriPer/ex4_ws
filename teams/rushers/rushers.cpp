/*
 * Exercise 4 - a staff opponent: "rushers". See rushers.hpp.
 */
#include "rushers.hpp"

namespace argos {

   void CRushers::Setup() {
      m_pcGrid = std::make_unique<CCtfGrid>(Map());
      m_vecToTheirNest = m_pcGrid->DistanceField(Map().Nest[Enemy()]);
      m_vecToOurNest = m_pcGrid->DistanceField(Map().Nest[Team()]);
   }

   void CRushers::Step() {
      if (Stunned()) return;
      if (Carrying() == CARRY_THEIR_FLAG) {             /* got it: home */
         DriveTo(m_pcGrid->Downhill(m_vecToOurNest, Position()));
         return;
      }
      /* their flag, if the camera sees it */
      bool bSeen = false;
      CVector2 cFlag;
      for (const SBlob& b : Blobs()) {
         if (b.Color == FlagColor(Enemy()) && (!bSeen || b.Distance < (cFlag - Position()).Length())) {
            cFlag = Position() + CVector2(b.Distance, Heading() + b.Bearing);
            bSeen = true;
         }
      }
      /* a teammate's LED right next to the flag: a teammate carries it. Go home with it. */
      bool bOurs = false;
      for (const SBlob& b : Blobs())
         if (bSeen && b.Color == RobotColor(Team()) &&
             (Position() + CVector2(b.Distance, Heading() + b.Bearing) - cFlag).Length() < 0.06) bOurs = true;
      if (bOurs) { DriveTo(m_pcGrid->Downhill(m_vecToOurNest, Position())); return; }
      /* else: straight at the flag if we see it, else to their nest */
      if (bSeen && (cFlag - Position()).Length() < FLAG_REACH) PickUp();
      DriveTo(bSeen ? cFlag : m_pcGrid->Downhill(m_vecToTheirNest, Position()));
   }

   void CRushers::DriveTo(const CVector2& c) {
      CVector2 cTo = c - Position();
      CRadians cErr = (cTo.Angle() - Heading()).SignedNormalize();   /* desired - measured */
      Real fV = MaxWheelSpeed() * std::max<Real>(0.0, Cos(cErr));
      Real fW = 4.0 * cErr.GetValue();                                /* rad/s, counter-clockwise positive */
      /* a teammate or a wall right in front: veer away from it */
      if (Rangefinders()[0] < 0.04 || Rangefinders()[7] < 0.04) { fV *= 0.3; fW += Rangefinders()[0] < Rangefinders()[7] ? 2.0 : -2.0; }
      SetWheels(fV - fW * 0.0565 / 2, fV + fW * 0.0565 / 2);
   }

   /* This line tells ARGoS that CRushers is a team */
   REGISTER_CTF_TEAM(CRushers)
}
