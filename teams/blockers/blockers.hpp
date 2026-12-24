/*
 * Exercise 4 - a team of Tutorial 10: "blockers".
 *
 * All six robots stand in a circle around our flag. Nobody attacks: the best result is a draw.
 */
#ifndef BLOCKERS_HPP
#define BLOCKERS_HPP

#include "base_robot.hpp"

namespace argos {

   class CBlockers : public CBaseRobot {

   public:

      void Step() override;

   private:

      /* stand in a circle around our flag, robot k at k x 60 degrees */
      void Block();
   };
}

#endif
