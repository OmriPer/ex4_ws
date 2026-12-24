/*
 * Exercise 4 - a team of Tutorial 10: "blockers". See blockers.hpp.
 */
#include "blockers.hpp"

namespace argos {

   void CBlockers::Step() {
      if (Stunned()) return;
      Block();
   }

   /* stand in a circle around our flag, robot k at k x 60 degrees */
   void CBlockers::Block() {
      CRadians cAngle = CRadians::TWO_PI * RobotIndex() / 6;
      CVector2 cPlace = Map().Nest[Team()] + CVector2(0.13, cAngle);   /* 13 cm from the flag */
      if ((cPlace - Position()).Length() < 0.03) SetWheels(0, 0);       /* there: stand still */
      else DriveTo(cPlace, true);
   }

   /* This line tells ARGoS that CBlockers is a team */
   REGISTER_CTF_TEAM(CBlockers)
}
