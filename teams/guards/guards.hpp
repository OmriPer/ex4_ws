/*
 * Exercise 4 - a staff opponent: "guards".
 *
 * Pure defense. Every robot has a post on a ring around its own nest. It leaves its post to
 * chase an enemy robot it sees on its own half (home advantage!), and goes back when it
 * loses sight of it. It never attacks, so the best it can get is a draw.
 */
#ifndef GUARDS_HPP
#define GUARDS_HPP

#include "ctf_robot.hpp"
#include "ctf_grid.hpp"
#include <memory>

namespace argos {

   class CGuards : public CCtfRobot {

   public:

      void Setup() override;
      void Step() override;

   private:

      /* turn towards c and drive; b_ram: at full speed until the end, else slow down near c */
      void DriveTo(const CVector2& c, bool b_ram);

      std::unique_ptr<CCtfGrid> m_pcGrid;
      CVector2 m_cPost;                  /* where I stand guard */
      std::vector<Real> m_vecToPost;     /* distance field */
   };
}

#endif
