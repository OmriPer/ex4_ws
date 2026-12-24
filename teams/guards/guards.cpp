/*
 * Exercise 4 - a staff opponent: "guards". See guards.hpp.
 */
#include "guards.hpp"

namespace argos {

   void CGuards::Setup() {
      m_pcGrid = std::make_unique<CCtfGrid>(Map());
      /* my post: one of six points on a ring of 45 cm around our nest, facing the midline */
      int k = GetId().back() - '0';
      CRadians cFace = Team() == BLUE ? CRadians::ZERO : CRadians::PI;
      CRadians cAngle = cFace + CRadians::PI * (-0.5 + k / 5.0);
      m_cPost = Map().Nest[Team()] + CVector2(0.45, cAngle);
      int x, y; m_pcGrid->NearestFreeCell(m_cPost, x, y);
      m_cPost = m_pcGrid->Centre(x, y);
      m_vecToPost = m_pcGrid->DistanceField(m_cPost);
   }

   void CGuards::Step() {
      if (Stunned()) return;
      /* the nearest enemy robot I see, on our half */
      bool bSeen = false;
      CVector2 cEnemy;
      for (const SBlob& b : Blobs()) {
         if (b.Color != RobotColor(Enemy())) continue;
         /* the blob is an LED on the near side of the robot: its centre is ~4 cm further */
         CVector2 c = Position() + CVector2(b.Distance + LED_RING_RADIUS, Heading() + b.Bearing);
         if (Map().HalfOf(c) == Team() && (!bSeen || (c - Position()).Length() < (cEnemy - Position()).Length())) {
            cEnemy = c; bSeen = true;
         }
      }
      if (bSeen) DriveTo(cEnemy, true);
      else if ((m_cPost - Position()).Length() > 0.03) DriveTo(m_pcGrid->Downhill(m_vecToPost, Position()), false);
      else SetWheels(0, 0);
   }

   void CGuards::DriveTo(const CVector2& c, bool b_ram) {
      CVector2 cTo = c - Position();
      CRadians cErr = (cTo.Angle() - Heading()).SignedNormalize();   /* desired - measured */
      Real fV = MaxWheelSpeed() * std::max<Real>(0.0, Cos(cErr));
      if (!b_ram) fV *= std::min<Real>(1.0, cTo.Length() / 0.1);
      Real fW = 4.0 * cErr.GetValue();                                /* rad/s, counter-clockwise positive */
      SetWheels(fV - fW * 0.0565 / 2, fV + fW * 0.0565 / 2);
   }

   /* This line tells ARGoS that CGuards is a team */
   REGISTER_CTF_TEAM(CGuards)
}
