/*
 * Exercise 4 - a staff opponent: "rushers".
 *
 * All six robots run for the other team's flag and bring it home, along the shortest path.
 * No defense, no radio, no teamwork: each robot plays alone.
 */
#ifndef RUSHERS_HPP
#define RUSHERS_HPP

#include "ctf_robot.hpp"
#include "ctf_grid.hpp"
#include <memory>

namespace argos {

   class CRushers : public CCtfRobot {

   public:

      void Setup() override;
      void Step() override;

   private:

      /* turn towards c and drive; slow down while the heading is far off */
      void DriveTo(const CVector2& c);

      std::unique_ptr<CCtfGrid> m_pcGrid;
      std::vector<Real> m_vecToTheirNest, m_vecToOurNest;   /* distance fields */
   };
}

#endif
