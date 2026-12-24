/*
 * Exercise 4 - from LED blobs to robots (Tutorial 9).
 *
 * The camera gives one blob per LED it sees: a color, a distance d and a bearing b (relative to
 * the robot's front). A robot shows 3 to 5 of its 8 ring LEDs (it hides the rest).
 *
 *  1. each blob -> a point in the arena:  p = x + d (cos(psi + b), sin(psi + b))
 *  2. group the points: a blob joins a group of its color if it is within GROUP_DISTANCE of any
 *     blob already in the group (two LEDs of one robot are at most 8 cm apart; the camera's
 *     noise moves each by ~2 cm at 1 m)
 *  3. each group -> one robot. Its centre: the group's nearest blob, pushed one ring radius
 *     (4 cm) further away along its bearing - the LED we see best is the one facing us.
 */
#ifndef SEE_HPP
#define SEE_HPP

#include "ctf_robot.hpp"
#include <vector>

namespace argos {

   struct SSeen {
      CColor Color;
      CVector2 Position;   /* estimated centre, in the arena */
      int Leds = 0;        /* how many blobs the group has */
   };

   static constexpr Real GROUP_DISTANCE = 0.12;   /* m: 8 cm across the ring, + room for noise */

   /* x, psi: the observer's position and heading */
   inline std::vector<SSeen> SeeRobots(const std::vector<CCtfRobot::SBlob>& vec_blobs,
                                       const CVector2& c_x, const CRadians& c_psi,
                                       const std::vector<CColor>& vec_colors) {
      struct SGroup { CColor Color; std::vector<CVector2> Points; const CCtfRobot::SBlob* Nearest; };
      std::vector<SGroup> vecGroups;
      for (const CCtfRobot::SBlob& b : vec_blobs) {
         bool bWanted = false;
         for (const CColor& c : vec_colors) bWanted |= (b.Color == c);
         if (!bWanted) continue;
         CVector2 p = c_x + CVector2(b.Distance, c_psi + b.Bearing);         /* 1. */
         SGroup* psGroup = nullptr;                                          /* 2. */
         for (SGroup& g : vecGroups) {
            if (g.Color != b.Color) continue;
            for (const CVector2& q : g.Points) if ((q - p).Length() < GROUP_DISTANCE) psGroup = &g;
            if (psGroup != nullptr) break;
         }
         if (psGroup == nullptr) { vecGroups.push_back({b.Color, {}, &b}); psGroup = &vecGroups.back(); }
         psGroup->Points.push_back(p);
         if (b.Distance < psGroup->Nearest->Distance) psGroup->Nearest = &b;
      }
      std::vector<SSeen> vecSeen;                                            /* 3. */
      for (const SGroup& g : vecGroups) {
         const CCtfRobot::SBlob& n = *g.Nearest;
         vecSeen.push_back({g.Color, c_x + CVector2(n.Distance + CCtfRobot::LED_RING_RADIUS, c_psi + n.Bearing),
                            static_cast<int>(g.Points.size())});
      }
      return vecSeen;
   }
}

#endif
