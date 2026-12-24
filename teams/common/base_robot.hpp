/*
 * Exercise 4 - the helpers of Tutorials 9 and 10, which the tutorial teams build on. To use them in
 * your team: #include "base_robot.hpp", and derive your class from CBaseRobot.
 *
 *   RobotIndex()    this robot's number, 0..5 (from its id: blue0..blue5, red0..red5)
 *   DriveTo(c)      turn towards point c and drive: go-to-point (Tutorial 4); veer away from
 *                   anything right in front (the rangefinders, Exercise 1) unless b_ram is set
 *   GoTo(c)         drive along the shortest path to c, around the boxes: the grid (Tutorial 6)
 *   BlobPoint(b)    where a blob is in the arena: p = x + d (cos(psi + b), sin(psi + b))
 *   Grid()          the grid itself
 */
#ifndef BASE_ROBOT_HPP
#define BASE_ROBOT_HPP

#include "ctf_robot.hpp"
#include "ctf_grid.hpp"
#include <map>
#include <memory>

namespace argos {

   class CBaseRobot : public CCtfRobot {

   protected:

      int RobotIndex() const { return GetId().back() - '0'; }

      /* where a blob is, in the arena */
      CVector2 BlobPoint(const SBlob& s_blob) const {
         return Position() + CVector2(s_blob.Distance, Heading() + s_blob.Bearing);
      }

      /* turn towards c and drive; slow down when the heading is far off; stop at c */
      void DriveTo(const CVector2& c, bool b_ram = false) {
         CVector2 cTo = c - Position();
         CRadians cErr = (cTo.Angle() - Heading()).SignedNormalize();     /* desired - measured */
         Real fV = MaxWheelSpeed() * std::max<Real>(0.0, Cos(cErr)) * std::min<Real>(1.0, cTo.Length() / 0.05);
         Real fW = 4.0 * cErr.GetValue();                                 /* counter-clockwise positive */
         /* something right in front (front-right: 0, front-left: 7): slow down, turn away from it */
         Real fRight = Rangefinders()[0], fLeft = Rangefinders()[7];
         if (!b_ram && std::min(fRight, fLeft) < 0.05) {
            fV *= 0.3;
            fW += fRight < fLeft ? 2.5 : -2.5;
         }
         SetWheels(fV - fW * 0.0565 / 2, fV + fW * 0.0565 / 2);
      }

      /* the arena's grid (made the first time it is needed) */
      const CCtfGrid& Grid() {
         if (!m_pcGrid) m_pcGrid = std::make_unique<CCtfGrid>(Map());
         return *m_pcGrid;
      }

      /* along the shortest path on the grid (one Dijkstra per goal cell, kept) */
      void GoTo(const CVector2& c, bool b_ram = false) {
         Grid();
         int x, y; m_pcGrid->NearestFreeCell(c, x, y);
         int nKey = m_pcGrid->Index(x, y);
         auto it = m_mapFields.find(nKey);
         if (it == m_mapFields.end()) {
            if (m_mapFields.size() > 40) m_mapFields.clear();        /* a moving goal: don't keep them all */
            it = m_mapFields.emplace(nKey, m_pcGrid->DistanceField(c)).first;
         }
         if ((c - Position()).Length() < 0.1) DriveTo(c, b_ram);
         else DriveTo(m_pcGrid->Downhill(it->second, Position()), b_ram);
      }

   private:

      std::unique_ptr<CCtfGrid> m_pcGrid;
      std::map<int, std::vector<Real>> m_mapFields;
   };
}

#endif
