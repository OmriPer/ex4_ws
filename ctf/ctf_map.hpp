/*
 * Exercise 4 - the arena files (arenas/*.map). Don't modify this file.
 *
 * A .map file, one item per line, everything in meters, '#' starts a comment:
 *
 *   arena  x0 y0 width height    the free area: (x0, y0) is its lower-left corner.
 *                                Walls are added around it. The midline x = x0 + width/2
 *                                splits it into the blue half (left) and the red half (right).
 *   nest   blue|red x y          a team's nest: a disc of radius NEST_RADIUS.
 *                                The team's flag starts at its centre.
 *   spawn  blue|red x y          where the team's robots start: a 3 x 2 block around (x, y)
 *   box    cx cy width height    an obstacle: its centre and its size (boxes are not rotated)
 *
 * Your robots get this map (the walls, the boxes and the nests) through Map() in ctf_robot.hpp.
 */
#ifndef CTF_MAP_HPP
#define CTF_MAP_HPP

#include <argos3/core/utility/math/vector2.h>
#include <argos3/core/utility/configuration/argos_exception.h>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace argos {

   enum ETeam { BLUE = 0, RED = 1 };

   inline ETeam Other(ETeam e_team) { return e_team == BLUE ? RED : BLUE; }
   inline const char* TeamName(ETeam e_team) { return e_team == BLUE ? "blue" : "red"; }

   /* An axis-aligned box: centre and size */
   struct SBox {
      CVector2 Centre;
      Real Width = 0, Height = 0;
      bool Contains(const CVector2& c, Real f_margin = 0) const {
         return std::abs(c.GetX() - Centre.GetX()) <= Width / 2 + f_margin &&
                std::abs(c.GetY() - Centre.GetY()) <= Height / 2 + f_margin;
      }
   };

   struct SCtfMap {
      static constexpr Real NEST_RADIUS = 0.25;   /* m */
      static constexpr Real WALL = 0.05;          /* m: thickness of the walls around the arena */

      bool HasArena = false;
      CVector2 Corner;                /* lower-left corner of the free area */
      Real Width = 0, Height = 0;
      CVector2 Nest[2], Spawn[2];     /* indexed by ETeam */
      int Nests[2] = {0, 0}, Spawns[2] = {0, 0};
      std::vector<SBox> Boxes;        /* the obstacles, without the walls */
      std::vector<std::string> Errors;

      /* x of the midline: blue's half is x < MidX(), red's half is x > MidX() */
      Real MidX() const { return Corner.GetX() + Width / 2; }
      /* the half that point c is on */
      ETeam HalfOf(const CVector2& c) const { return c.GetX() < MidX() ? BLUE : RED; }
      bool InNest(ETeam e_team, const CVector2& c) const { return (c - Nest[e_team]).Length() <= NEST_RADIUS; }
      bool Inside(const CVector2& c, Real f_margin = 0) const {
         return c.GetX() >= Corner.GetX() + f_margin && c.GetX() <= Corner.GetX() + Width - f_margin &&
                c.GetY() >= Corner.GetY() + f_margin && c.GetY() <= Corner.GetY() + Height - f_margin;
      }
      /* is c free of every box (grown by f_margin) and inside the arena (shrunk by f_margin)? */
      bool Free(const CVector2& c, Real f_margin = 0) const {
         if (!Inside(c, f_margin)) return false;
         for (const SBox& s : Boxes) if (s.Contains(c, f_margin)) return false;
         return true;
      }
      /* the four walls around the free area, as boxes */
      std::vector<SBox> Walls() const {
         CVector2 cC = Corner + CVector2(Width / 2, Height / 2);
         return {{cC + CVector2(0, Height / 2 + WALL / 2), Width + 2 * WALL, WALL},
                 {cC - CVector2(0, Height / 2 + WALL / 2), Width + 2 * WALL, WALL},
                 {cC + CVector2(Width / 2 + WALL / 2, 0), WALL, Height},
                 {cC - CVector2(Width / 2 + WALL / 2, 0), WALL, Height}};
      }
   };

   inline SCtfMap ReadCtfMap(const std::string& str_map) {
      std::ifstream cFile(str_map);
      if (!cFile) THROW_ARGOSEXCEPTION("cannot open the arena file \"" << str_map << "\"");
      SCtfMap sMap;
      std::string strLine;
      int nLine = 0;
      while (std::getline(cFile, strLine)) {
         ++nLine;
         std::istringstream cLine(strLine.substr(0, strLine.find('#')));
         std::string strKey, strTeam;
         if (!(cLine >> strKey)) continue;
         Real a[4];
         bool bOk = true;
         if (strKey == "arena") {
            bOk = static_cast<bool>(cLine >> a[0] >> a[1] >> a[2] >> a[3]);
            if (bOk) { sMap.HasArena = true; sMap.Corner.Set(a[0], a[1]); sMap.Width = a[2]; sMap.Height = a[3]; }
         } else if (strKey == "nest" || strKey == "spawn") {
            bOk = static_cast<bool>(cLine >> strTeam >> a[0] >> a[1]) && (strTeam == "blue" || strTeam == "red");
            if (bOk) {
               int t = strTeam == "blue" ? BLUE : RED;
               if (strKey == "nest") { sMap.Nest[t].Set(a[0], a[1]); ++sMap.Nests[t]; }
               else                  { sMap.Spawn[t].Set(a[0], a[1]); ++sMap.Spawns[t]; }
            }
         } else if (strKey == "box") {
            bOk = static_cast<bool>(cLine >> a[0] >> a[1] >> a[2] >> a[3]);
            if (bOk) sMap.Boxes.push_back({CVector2(a[0], a[1]), a[2], a[3]});
         } else {
            bOk = false;
         }
         if (!bOk) sMap.Errors.push_back("line " + std::to_string(nLine) + ": \"" + strLine + "\"");
      }
      return sMap;
   }

   /* What is wrong with a map (empty: nothing) */
   inline std::vector<std::string> CheckCtfMap(const SCtfMap& s_map) {
      std::vector<std::string> v = s_map.Errors;
      if (!s_map.HasArena) v.push_back("no 'arena' line");
      for (int t = 0; t < 2; ++t) {
         std::string strT = TeamName(ETeam(t));
         if (s_map.Nests[t] != 1) v.push_back("needs exactly one 'nest " + strT + "' line");
         if (s_map.Spawns[t] != 1) v.push_back("needs exactly one 'spawn " + strT + "' line");
      }
      if (!v.empty()) return v;
      for (int t = 0; t < 2; ++t) {
         std::string strT = TeamName(ETeam(t));
         if (s_map.HalfOf(s_map.Nest[t]) != t) v.push_back("the " + strT + " nest must be on the " + strT + " half");
         if (s_map.HalfOf(s_map.Spawn[t]) != t) v.push_back("the " + strT + " spawn must be on the " + strT + " half");
         if (!s_map.Free(s_map.Nest[t], 0.06)) v.push_back("the " + strT + " nest centre must be free");
      }
      return v;
   }
}

#endif
