/*
 * Exercise 4 - a grid over the map, and distances on it. Don't modify this file.
 * You may use it (you don't have to).
 *
 *    CCtfGrid grid(Map());                        // 5 cm cells; a cell is free if a robot fits there
 *    std::vector<Real> d = grid.DistanceField(goal);   // Dijkstra from the goal: d[cell] = path
 *                                                 // length (m) from that cell to the goal
 *    CVector2 next = grid.Downhill(d, Position()); // a point a few cells along the shortest path
 *
 * This is Tutorial 6's grid search, run once from the goal instead of once per start: afterwards
 * every robot, from anywhere, can read its distance to the goal and the way there.
 */
#ifndef CTF_GRID_HPP
#define CTF_GRID_HPP

#include "ctf_map.hpp"
#include <cmath>
#include <limits>
#include <queue>
#include <vector>

namespace argos {

   class CCtfGrid {

   public:

      static constexpr Real INF = std::numeric_limits<Real>::infinity();

      /* f_cell: the cell size; f_margin: how far a free cell's centre stays from every obstacle */
      explicit CCtfGrid(const SCtfMap& s_map, Real f_cell = 0.05, Real f_margin = 0.06) :
         m_sMap(s_map), m_fCell(f_cell),
         m_nW(static_cast<int>(std::ceil(s_map.Width / f_cell))),
         m_nH(static_cast<int>(std::ceil(s_map.Height / f_cell))),
         m_vecFree(m_nW * m_nH) {
         for (int y = 0; y < m_nH; ++y)
            for (int x = 0; x < m_nW; ++x)
               m_vecFree[Index(x, y)] = s_map.Free(Centre(x, y), f_margin);
      }

      int Width() const { return m_nW; }
      int Height() const { return m_nH; }
      Real CellSize() const { return m_fCell; }
      int Index(int x, int y) const { return y * m_nW + x; }
      bool InGrid(int x, int y) const { return x >= 0 && y >= 0 && x < m_nW && y < m_nH; }
      bool Free(int x, int y) const { return InGrid(x, y) && m_vecFree[Index(x, y)]; }
      CVector2 Centre(int x, int y) const {
         return m_sMap.Corner + CVector2((x + 0.5) * m_fCell, (y + 0.5) * m_fCell);
      }
      /* the cell that point c is in (clamped to the grid) */
      void CellOf(const CVector2& c, int& x, int& y) const {
         x = std::min(m_nW - 1, std::max(0, static_cast<int>((c.GetX() - m_sMap.Corner.GetX()) / m_fCell)));
         y = std::min(m_nH - 1, std::max(0, static_cast<int>((c.GetY() - m_sMap.Corner.GetY()) / m_fCell)));
      }
      /* the free cell nearest to c (a robot may stand in a cell that is not free: too near a wall) */
      void NearestFreeCell(const CVector2& c, int& x, int& y) const {
         CellOf(c, x, y);
         if (Free(x, y)) return;
         for (int r = 1; r < m_nW + m_nH; ++r)
            for (int dy = -r; dy <= r; ++dy)
               for (int dx = -r; dx <= r; ++dx)
                  if (std::max(std::abs(dx), std::abs(dy)) == r && Free(x + dx, y + dy)) { x += dx; y += dy; return; }
      }

      /* Dijkstra (8 neighbours) from the goals: the path length, in meters, from every cell to
         the nearest goal; INF where no path exists */
      std::vector<Real> DistanceField(const std::vector<CVector2>& vec_goals) const {
         std::vector<Real> d(m_nW * m_nH, INF);
         using TItem = std::pair<Real, int>;
         std::priority_queue<TItem, std::vector<TItem>, std::greater<TItem>> q;
         for (const CVector2& g : vec_goals) {
            int x, y; NearestFreeCell(g, x, y);
            d[Index(x, y)] = 0; q.push({0, Index(x, y)});
         }
         while (!q.empty()) {
            auto [fD, i] = q.top(); q.pop();
            if (fD > d[i]) continue;
            int x = i % m_nW, y = i / m_nW;
            for (int dy = -1; dy <= 1; ++dy) {
               for (int dx = -1; dx <= 1; ++dx) {
                  if ((dx == 0 && dy == 0) || !Free(x + dx, y + dy)) continue;
                  if (dx != 0 && dy != 0 && (!Free(x + dx, y) || !Free(x, y + dy))) continue;   /* no corner cutting */
                  Real fN = fD + m_fCell * ((dx != 0 && dy != 0) ? M_SQRT2 : 1.0);
                  int j = Index(x + dx, y + dy);
                  if (fN < d[j]) { d[j] = fN; q.push({fN, j}); }
               }
            }
         }
         return d;
      }
      std::vector<Real> DistanceField(const CVector2& c_goal) const { return DistanceField(std::vector<CVector2>{c_goal}); }

      /* the field's value at point c */
      Real At(const std::vector<Real>& vec_field, const CVector2& c) const {
         int x, y; NearestFreeCell(c, x, y);
         return vec_field[Index(x, y)];
      }

      /* Follow the field downhill from c for n_steps cells; returns where that ends */
      CVector2 Downhill(const std::vector<Real>& vec_field, const CVector2& c, int n_steps = 4) const {
         int x, y; NearestFreeCell(c, x, y);
         for (int s = 0; s < n_steps; ++s) {
            int bx = x, by = y;
            for (int dy = -1; dy <= 1; ++dy)
               for (int dx = -1; dx <= 1; ++dx)
                  if (Free(x + dx, y + dy) && vec_field[Index(x + dx, y + dy)] < vec_field[Index(bx, by)]) { bx = x + dx; by = y + dy; }
            if (bx == x && by == y) break;
            x = bx; y = by;
         }
         return Centre(x, y);
      }

   private:

      const SCtfMap& m_sMap;
      Real m_fCell;
      int m_nW, m_nH;
      std::vector<bool> m_vecFree;
   };
}

#endif
