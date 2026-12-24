/*
 * Exercise 4 - YOUR TEAM.  Team ID: ____  Student IDs: __________, __________
 *
 * Every robot of your team runs its own CMyTeam. See ctf/ctf_robot.hpp for what a robot can
 * sense and do, and the README for the rules.
 */
#ifndef MY_TEAM_HPP
#define MY_TEAM_HPP

#include "ctf_robot.hpp"
#include "ctf_grid.hpp"

namespace argos {

   class CMyTeam : public CCtfRobot {

   public:

      void Setup() override;
      void Step() override;

   private:

      /* your state here */
   };
}

#endif
