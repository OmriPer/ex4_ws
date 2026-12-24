/*
 * Exercise 4 - the capture-the-flag referee. Don't modify. See ctf_referee.hpp.
 */
#include "ctf_referee.hpp"
#include <argos3/core/simulator/simulator.h>
#include <argos3/core/simulator/physics_engine/physics_engine.h>
#include <argos3/core/utility/logging/argos_log.h>
#include <argos3/plugins/simulator/entities/box_entity.h>
#include <argos3/plugins/simulator/entities/light_entity.h>
#include <argos3/plugins/simulator/entities/led_equipped_entity.h>
#include <argos3/plugins/robots/pi-puck/simulator/pipuck_entity.h>
#include <algorithm>
#include <iomanip>
#include <sstream>

/* The one referee of this run, for ctf_link() */
static argos::CCtfReferee* g_pcReferee = nullptr;

extern "C" __attribute__((visibility("default")))
argos::SCtfLink* ctf_link(const char* str_robot_id) {
   return g_pcReferee == nullptr ? nullptr : g_pcReferee->Link(str_robot_id);
}

namespace argos {

   CCtfReferee::CCtfReferee() { g_pcReferee = this; }
   CCtfReferee::~CCtfReferee() { if (g_pcReferee == this) g_pcReferee = nullptr; }

   SCtfLink* CCtfReferee::Link(const std::string& str_id) {
      for (SRobot& s : m_vecRobots) if (s.Entity->GetId() == str_id) return &s.Link;
      return nullptr;
   }

   Real CCtfReferee::Now() const { return m_unSteps * CPhysicsEngine::GetSimulationClockTick(); }

   CVector2 CCtfReferee::Pos(int i) const {
      const CVector3& c = m_vecRobots[i].Entity->GetEmbodiedEntity().GetOriginAnchor().Position;
      return CVector2(c.GetX(), c.GetY());
   }

   void CCtfReferee::Event(const std::string& str) {
      std::ostringstream c;
      c << std::fixed << std::setprecision(1) << "t=" << Now() << " " << str;
      m_vecEvents.push_back(c.str());
      LOG << "[ctf] " << c.str() << std::endl;
   }

   /****************************************/
   /****************************************/

   void CCtfReferee::Init(TConfigurationNode& t_tree) {
      GetNodeAttribute(t_tree, "map", m_strMapFile);
      GetNodeAttributeOrDefault(t_tree, "result", m_strResult, m_strResult);
      GetNodeAttributeOrDefault(t_tree, "trace", m_strTrace, m_strTrace);
      m_strTeam[BLUE] = "blue"; m_strTeam[RED] = "red";
      GetNodeAttributeOrDefault(t_tree, "blue_team", m_strTeam[BLUE], m_strTeam[BLUE]);
      GetNodeAttributeOrDefault(t_tree, "red_team", m_strTeam[RED], m_strTeam[RED]);
      m_sMap = ReadCtfMap(m_strMapFile);
      m_vecIllegal = CheckCtfMap(m_sMap);
      m_pcRNG = CRandom::CreateRNG("argos");

      /* the robots: blue0..blue5, red0..red5 */
      for (int t = 0; t < 2; ++t) {
         for (int k = 0; k < TEAM_SIZE; ++k) {
            std::string strId = std::string(TeamName(ETeam(t))) + std::to_string(k);
            SRobot s;
            try { s.Entity = &dynamic_cast<CPiPuckEntity&>(GetSpace().GetEntity(strId)); }
            catch (...) { THROW_ARGOSEXCEPTION("capture the flag needs the Pi-pucks blue0..blue5 and red0..red5; missing " << strId); }
            s.Team = ETeam(t);
            s.Link.Team = t;
            s.Link.Map = &m_sMap;
            m_vecRobots.push_back(s);
         }
      }
      /* the flags */
      for (int t = 0; t < 2; ++t) {
         std::string strId = std::string("flag_") + TeamName(ETeam(t));
         try { m_arrFlags[t].Light = &dynamic_cast<CLightEntity&>(GetSpace().GetEntity(strId)); }
         catch (...) { THROW_ARGOSEXCEPTION("capture the flag needs the light " << strId); }
         m_arrFlags[t].Team = ETeam(t);
      }

      if (!Legal()) {
         LOGERR << "[ctf] " << m_strMapFile << " is not a legal arena:" << std::endl;
         for (const std::string& s : m_vecIllegal) LOGERR << "[ctf]   - " << s << std::endl;
         return;
      }

      /* the robots first, so that no box is added on top of them */
      Restart();
      int nBox = 0;
      auto AddBox = [&](const SBox& s_box) {
         AddEntity(*new CBoxEntity("box" + std::to_string(nBox++),
                                   CVector3(s_box.Centre.GetX(), s_box.Centre.GetY(), 0.0),
                                   CQuaternion(), false, CVector3(s_box.Width, s_box.Height, BOX_HEIGHT)));
      };
      for (const SBox& s : m_sMap.Walls()) AddBox(s);
      for (const SBox& s : m_sMap.Boxes) AddBox(s);

      if (!m_strTrace.empty()) {
         m_cTrace.open(m_strTrace);
         m_cTrace << "t,id,team,x,y,heading,stunned,carrying\n";
      }
   }

   /****************************************/
   /****************************************/

   /* Everyone back to the start */
   void CCtfReferee::Restart() {
      m_unSteps = 0; m_nWinner = -1; m_nDuels = 0;
      m_nStuns[0] = m_nStuns[1] = m_nPickUps[0] = m_nPickUps[1] = 0;
      m_mapContact.clear();
      m_vecEvents.clear();
      for (int t = 0; t < 2; ++t) {
         /* a 2 x 3 block around the spawn point, facing the other half */
         CRadians cHeading = (t == BLUE) ? CRadians::ZERO : CRadians::PI;
         for (int k = 0; k < TEAM_SIZE; ++k) {
            SRobot& s = m_vecRobots[t * TEAM_SIZE + k];
            CVector2 c = m_sMap.Spawn[t] + CVector2((k % 2 == 0 ? -0.1 : 0.1), 0.2 * (k / 2 - 1));
            s.LastPos.Set(c.GetX(), c.GetY(), 0);
            s.LastOrient.FromAngleAxis(cHeading, CVector3::Z);
            s.Entity->GetEmbodiedEntity().MoveTo(s.LastPos, s.LastOrient, false, true);
            s.StunUntil = s.ImmuneUntil = -1;
            s.Carrying = -1;
            s.Trail.clear();
         }
         m_arrFlags[t].CarriedBy = -1;
         PutFlag(ETeam(t), m_sMap.Nest[t]);
      }
      for (SRobot& s : m_vecRobots) {
         CLEDEquippedEntity& cLEDs = s.Entity->GetLEDEquippedEntity();
         for (UInt32 i = 0; i < cLEDs.GetLEDs().size(); ++i)
            cLEDs.SetLEDColor(i, i < 8 ? (s.Team == BLUE ? CColor::BLUE : CColor::RED) : CColor::BLACK);
      }
   }

   void CCtfReferee::Reset() {
      if (!Legal()) return;
      Restart();
      if (m_cTrace.is_open()) { m_cTrace.close(); m_cTrace.open(m_strTrace); m_cTrace << "t,id,team,x,y,heading,stunned,carrying\n"; }
   }

   /****************************************/
   /****************************************/

   void CCtfReferee::PutFlag(ETeam e_flag, const CVector2& c_pos) {
      SFlag& f = m_arrFlags[e_flag];
      if (f.CarriedBy >= 0) m_vecRobots[f.CarriedBy].Carrying = -1;
      f.CarriedBy = -1;
      f.Position = c_pos;
      f.Light->SetPosition(CVector3(c_pos.GetX(), c_pos.GetY(), FLAG_Z));
   }

   void CCtfReferee::Stun(int i, const std::string& str_why) {
      SRobot& s = m_vecRobots[i];
      Real t = Now();
      s.StunUntil = t + STUN_TIME;
      s.ImmuneUntil = t + STUN_TIME + IMMUNE_TIME;
      ++m_nStuns[s.Team];
      std::string strFlag;
      if (s.Carrying >= 0) {
         strFlag = std::string(", drops the ") + TeamName(ETeam(s.Carrying)) + " flag";
         PutFlag(ETeam(s.Carrying), Pos(i));
      }
      Event(s.Entity->GetId() + " stunned (" + str_why + ")" + strFlag);
   }

   /****************************************/
   /****************************************/

   void CCtfReferee::PreStep() {
      if (!Legal()) return;
      Real t = Now();
      for (SRobot& s : m_vecRobots) {
         SCtfLink& l = s.Link;
         l.Time = t;
         l.Stunned = t < s.StunUntil;
         l.StunLeft = l.Stunned ? s.StunUntil - t : 0;
         l.Immune = t < s.ImmuneUntil;
         l.Carrying = s.Carrying < 0 ? CARRY_NOTHING : (s.Carrying == s.Team ? CARRY_OUR_FLAG : CARRY_THEIR_FLAG);
         l.MaxWheelSpeed = l.Stunned ? 0 : (s.Carrying >= 0 ? CARRY_SPEED : MAX_SPEED);
      }
   }

   /****************************************/
   /****************************************/

   void CCtfReferee::PostStep() {
      if (!Legal() || m_nWinner >= 0) return;
      ++m_unSteps;
      const Real fDt = CPhysicsEngine::GetSimulationClockTick();
      const Real t = Now();
      const int nRobots = m_vecRobots.size();

      /* 1. stunned robots stay put; carriers move at most CARRY_SPEED */
      std::vector<CVector2> vecBefore(nRobots);
      for (int i = 0; i < nRobots; ++i) {
         SRobot& s = m_vecRobots[i];
         CEmbodiedEntity& cBody = s.Entity->GetEmbodiedEntity();
         vecBefore[i].Set(s.LastPos.GetX(), s.LastPos.GetY());
         bool bStunned = t - fDt < s.StunUntil;
         if (bStunned) {
            cBody.MoveTo(s.LastPos, s.LastOrient, false, true);   /* even if a pusher is there now: physics separates them next step */
         } else if (s.Carrying >= 0) {
            CVector3 cMove = cBody.GetOriginAnchor().Position - s.LastPos;
            cMove.SetZ(0);
            Real fMax = CARRY_SPEED * fDt * 1.05;
            if (cMove.Length() > fMax)
               cBody.MoveTo(s.LastPos + cMove * (fMax / cMove.Length()), cBody.GetOriginAnchor().Orientation, false, true);
         }
         s.LastPos = cBody.GetOriginAnchor().Position;
         s.LastOrient = cBody.GetOriginAnchor().Orientation;
         /* your own flag stays on your half */
         if (s.Carrying == s.Team && m_sMap.HalfOf(Pos(i)) != s.Team) {
            PutFlag(s.Team, vecBefore[i]);
            Event(s.Entity->GetId() + " drops its own flag at the midline");
         }
      }

      /* 2. drops, then pick-ups, in a random order */
      std::vector<int> vecOrder(nRobots);
      for (int i = 0; i < nRobots; ++i) vecOrder[i] = i;
      for (int i = nRobots - 1; i > 0; --i) std::swap(vecOrder[i], vecOrder[m_pcRNG->Uniform(CRange<UInt32>(0, i + 1))]);
      for (int i : vecOrder) {
         SRobot& s = m_vecRobots[i];
         if (s.Link.WantDrop && s.Carrying >= 0) {
            ETeam eFlag = ETeam(s.Carrying);
            PutFlag(eFlag, Pos(i));
            Event(s.Entity->GetId() + " puts down the " + TeamName(eFlag) + " flag");
         }
      }
      for (int i : vecOrder) {
         SRobot& s = m_vecRobots[i];
         if (!s.Link.WantPickUp || s.Carrying >= 0 || t - fDt < s.StunUntil) continue;
         for (ETeam eFlag : {Other(s.Team), s.Team}) {                    /* both in reach: the other team's flag */
            SFlag& f = m_arrFlags[eFlag];
            if (f.CarriedBy >= 0 || (f.Position - Pos(i)).Length() > FLAG_REACH) continue;
            if (f.Team == s.Team && m_sMap.HalfOf(f.Position) != s.Team) {   /* own flag on the enemy's half: */
               PutFlag(f.Team, m_sMap.Nest[f.Team]);                         /*   back to its nest */
               Event(s.Entity->GetId() + " sends the " + TeamName(f.Team) + " flag back to its nest");
               break;
            }
            if (f.Team == s.Team && m_sMap.HalfOf(Pos(i)) != s.Team) continue;   /* carry it on your own half only */
            f.CarriedBy = i;
            s.Carrying = f.Team;
            ++m_nPickUps[s.Team];
            Event(s.Entity->GetId() + " picks up the " + TeamName(f.Team) + " flag");
            break;
         }
      }
      for (SFlag& f : m_arrFlags) {
         if (f.CarriedBy < 0) continue;
         f.Position = Pos(f.CarriedBy);
         f.Light->SetPosition(CVector3(f.Position.GetX(), f.Position.GetY(), FLAG_Z_CARRIED));
      }

      /* 3. contacts and duels */
      const UInt32 unNeeded = static_cast<UInt32>(CONTACT_TIME / fDt + 0.5);
      auto Busy = [&](int i) { return t < m_vecRobots[i].StunUntil || t < m_vecRobots[i].ImmuneUntil; };
      for (int b = 0; b < TEAM_SIZE; ++b) {
         for (int r = TEAM_SIZE; r < 2 * TEAM_SIZE; ++r) {
            std::pair<int, int> cKey(b, r);
            bool bTouch = (Pos(b) - Pos(r)).Length() < CONTACT_DISTANCE && !Busy(b) && !Busy(r);
            if (!bTouch) m_mapContact.erase(cKey);
            else if (m_mapContact.find(cKey) == m_mapContact.end()) m_mapContact[cKey] = m_unSteps;
         }
      }
      std::vector<std::pair<UInt32, std::pair<int, int>>> vecDue;
      for (const auto& c : m_mapContact)
         if (m_unSteps - c.second + 1 >= unNeeded) vecDue.push_back({c.second, c.first});
      std::sort(vecDue.begin(), vecDue.end());
      for (const auto& d : vecDue) {
         int b = d.second.first, r = d.second.second;
         m_mapContact.erase(d.second);
         if (Busy(b) || Busy(r)) continue;   /* decided by an earlier duel this step */
         Real fMidX = (Pos(b).GetX() + Pos(r).GetX()) / 2;
         Real fBlueWins = std::abs(fMidX - m_sMap.MidX()) < MIDLINE_BAND ? 0.5 : (fMidX < m_sMap.MidX() ? P_HOME : 1 - P_HOME);
         bool bBlue = m_pcRNG->Uniform(CRange<Real>(0, 1)) < fBlueWins;
         int nWin = bBlue ? b : r, nLose = bBlue ? r : b;
         ++m_nDuels;
         std::ostringstream cWhy;
         cWhy << "lost a duel to " << m_vecRobots[nWin].Entity->GetId() << " on the "
              << (std::abs(fMidX - m_sMap.MidX()) < MIDLINE_BAND ? "midline" : TeamName(m_sMap.HalfOf(CVector2(fMidX, 0)))
                  + std::string(" half"));
         Stun(nLose, cWhy.str());
         m_vecRobots[nWin].ImmuneUntil = t + IMMUNE_TIME;
      }

      /* 4. a capture */
      for (int i = 0; i < nRobots && m_nWinner < 0; ++i) {
         SRobot& s = m_vecRobots[i];
         if (s.Carrying == Other(s.Team) && m_sMap.InNest(s.Team, Pos(i))) {
            m_nWinner = s.Team;
            Event(s.Entity->GetId() + " brings the " + TeamName(Other(s.Team)) + " flag home: " +
                  TeamName(s.Team) + " (" + m_strTeam[s.Team] + ") wins");
         }
      }

      /* 5. LEDs */
      for (SRobot& s : m_vecRobots) {
         CColor c = t < s.StunUntil ? CColor::WHITE : (s.Team == BLUE ? CColor::BLUE : CColor::RED);
         CLEDEquippedEntity& cLEDs = s.Entity->GetLEDEquippedEntity();
         for (UInt32 k = 0; k < cLEDs.GetLEDs().size(); ++k) cLEDs.SetLEDColor(k, k < 8 ? c : CColor::BLACK);
         CVector3 cP = s.LastPos; cP.SetZ(0.004);
         if (s.Trail.empty() || (cP - s.Trail.back()).Length() > 0.02) s.Trail.push_back(cP);
      }

      /* the trace */
      if (m_cTrace.is_open()) {
         m_cTrace << std::fixed << std::setprecision(3);
         for (int i = 0; i < nRobots; ++i) {
            const SRobot& s = m_vecRobots[i];
            CRadians cZ, cY, cX;
            s.LastOrient.ToEulerAngles(cZ, cY, cX);
            m_cTrace << t << "," << s.Entity->GetId() << "," << TeamName(s.Team) << "," << Pos(i).GetX() << ","
                     << Pos(i).GetY() << "," << ToDegrees(cZ).GetValue() << "," << (t < s.StunUntil) << ","
                     << (s.Carrying < 0 ? "-" : TeamName(ETeam(s.Carrying))) << "\n";
         }
         for (const SFlag& f : m_arrFlags)
            m_cTrace << t << ",flag_" << TeamName(f.Team) << "," << TeamName(f.Team) << "," << f.Position.GetX()
                     << "," << f.Position.GetY() << ",0,0," << (f.CarriedBy < 0 ? "-" : m_vecRobots[f.CarriedBy].Entity->GetId()) << "\n";
      }
   }

   /****************************************/
   /****************************************/

   bool CCtfReferee::IsExperimentFinished() {
      return !Legal() || m_nWinner >= 0;
   }

   void CCtfReferee::PostExperiment() {
      std::ostringstream cLine;
      cLine << std::fixed << std::setprecision(1);
      if (!Legal()) {
         cLine << "result=illegal";
         for (const std::string& s : m_vecIllegal) cLine << " | " << s;
      } else {
         cLine << "result=" << (m_nWinner < 0 ? "draw" : TeamName(ETeam(m_nWinner)))
               << " winner=" << (m_nWinner < 0 ? "-" : m_strTeam[m_nWinner])
               << " time=" << Now()
               << " blue=" << m_strTeam[BLUE] << " red=" << m_strTeam[RED]
               << " stunned_blue=" << m_nStuns[BLUE] << " stunned_red=" << m_nStuns[RED]
               << " pickups_blue=" << m_nPickUps[BLUE] << " pickups_red=" << m_nPickUps[RED]
               << " duels=" << m_nDuels;
      }
      LOG << "[ctf] " << m_strMapFile << ": " << cLine.str() << std::endl;
      if (!m_strResult.empty()) {
         std::ofstream cFile(m_strResult);
         cFile << cLine.str() << std::endl;
         for (const std::string& s : m_vecEvents) cFile << s << std::endl;
      }
      if (m_cTrace.is_open()) m_cTrace.close();
   }

   REGISTER_LOOP_FUNCTIONS(CCtfReferee, "ctf_referee");
}
