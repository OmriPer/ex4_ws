/*
 * Exercise 4 - a team of Tutorial 10: "flag_runner". See flag_runner.hpp.
 */
#include "flag_runner.hpp"
#include <algorithm>

namespace argos {

   void CFlagRunner::Setup() { m_cOurFlag = Map().Nest[Team()]; }

   void CFlagRunner::Step() {
      Look();
      Listen();
      Talk();
      if (Stunned()) return;
      if (RobotIndex() == 0) Run();
      else Attack();
   }

   /* what I see */
   void CFlagRunner::Look() {
      m_vecEnemies.clear();
      for (const SSeen& r : SeeRobots(Blobs(), Position(), Heading(), {RobotColor(Enemy())}))
         m_vecEnemies.push_back(r.Position);
      /* their flag, and whether one of us carries it: a teammate's LED right next to it */
      m_bSeeFlag = false;
      for (const SBlob& b : Blobs())
         if (b.Color == FlagColor(Enemy()) && (!m_bSeeFlag || (BlobPoint(b) - Position()).Length() < (m_cFlag - Position()).Length())) {
            m_cFlag = BlobPoint(b);
            m_bSeeFlag = true;
         }
      m_bWeCarry = false;
      for (const SBlob& b : Blobs())
         if (m_bSeeFlag && b.Color == RobotColor(Team()) && (BlobPoint(b) - m_cFlag).Length() < 0.06) m_bWeCarry = true;
   }

   /* what my teammates say */
   void CFlagRunner::Listen() {
      for (const SMessage& m : Messages())
         for (const SSighting& s : Unpack(m.Data)) Merge(s);
      m_vecTable.erase(std::remove_if(m_vecTable.begin(), m_vecTable.end(),
                                      [&](const SSighting& s) { return Time() - s.Seen > 2.0; }),   /* forget old news */
                       m_vecTable.end());
   }

   /* what I say: my freshest sightings, mine or heard */
   void CFlagRunner::Talk() {
      for (const CVector2& e : m_vecEnemies) Merge({e, Time()});
      std::vector<SSighting> vecSend = m_vecTable;
      std::sort(vecSend.begin(), vecSend.end(), [](const SSighting& a, const SSighting& b) { return a.Seen > b.Seen; });
      if (vecSend.size() > 5) vecSend.resize(5);
      Send(Pack(vecSend));
   }

   /* attackers: get their flag, bring it home */
   void CFlagRunner::Attack() {
      if (Carrying() == CARRY_THEIR_FLAG) { GoTo(Map().Nest[Team()]); return; }
      if (m_bWeCarry) {                                               /* a teammate has it: */
         CVector2 cAway = Position() - m_cFlag;                        /*   give it room: */
         if (cAway.Length() < 0.3) DriveTo(Position() + cAway * (0.2 / std::max<Real>(cAway.Length(), 0.01)));   /* move away */
         else GoTo(Map().Nest[Team()]);                               /*   or go home */
         return;
      }
      PickUp();                                                       /* works only within 6 cm */
      if (m_bSeeFlag) DriveTo(m_cFlag);
      else GoTo(Map().Nest[Enemy()]);
   }

   /* the runner: carry our own flag, corner to corner of our half */
   void CFlagRunner::Run() {
      static const CVector2 LAP[] = {{-1.7, -1.05}, {-0.4, -1.0}, {-0.4, 1.0}, {-1.7, 1.05}, {-0.4, 1.0}, {-0.4, -1.0}};
      Real fSide = Team() == BLUE ? 1.0 : -1.0;
      if (Carrying() != CARRY_OUR_FLAG) {                             /* go and get it: */
         if ((m_cOurFlag - Position()).Length() < 0.1) m_cOurFlag = Map().Nest[Team()];   /* not here? then in our nest */
         for (const SBlob& b : Blobs())
            if (b.Color == FlagColor(Team())) m_cOurFlag = BlobPoint(b);   /* where I last saw it */
         PickUp();
         GoTo(m_cOurFlag, true);
         return;
      }
      CVector2 cCorner = LAP[m_nCorner] * fSide;
      if ((cCorner - Position()).Length() < 0.12) m_nCorner = (m_nCorner + 1) % 6;
      GoTo(cCorner);
   }

   /* put a sighting in the table, or refresh the one that is there */
   void CFlagRunner::Merge(const SSighting& s_new) {
      for (SSighting& s : m_vecTable)
         if ((s.Position - s_new.Position).Length() < 0.15) {        /* the same enemy */
            if (s_new.Seen > s.Seen) s = s_new;                       /* keep the fresher */
            return;
         }
      m_vecTable.push_back(s_new);
   }

   /* the message: byte 0 = my number + 1 (0: no message); then 5 x (x, y in cm from the arena's
      corner, 2 bytes each; the age in tenths of a second, 1 byte; 255 = empty) */
   std::vector<UInt8> CFlagRunner::Pack(const std::vector<SSighting>& vec_send) const {
      std::vector<UInt8> v{static_cast<UInt8>(RobotIndex() + 1)};
      for (const SSighting& s : vec_send) {
         CVector2 c = (s.Position - Map().Corner) * 100;
         for (Real f : {c.GetX(), c.GetY()}) {
            auto n = static_cast<UInt16>(std::lround(f));
            v.push_back(n & 0xFF); v.push_back(n >> 8);
         }
         v.push_back(static_cast<UInt8>(std::min<Real>(254, std::lround((Time() - s.Seen) * 10))));
      }
      v.resize(26, 255);
      return v;
   }

   /* a message back into sightings */
   std::vector<CFlagRunner::SSighting> CFlagRunner::Unpack(const std::vector<UInt8>& v) const {
      std::vector<SSighting> vec;
      if (v[0] == 0) return vec;                                      /* it sent nothing */
      for (size_t i = 1; i + 4 < 26; i += 5) {
         if (v[i + 4] == 255) continue;
         CVector2 c(v[i] | (v[i + 1] << 8), v[i + 2] | (v[i + 3] << 8));
         vec.push_back({Map().Corner + c / 100, Time() - v[i + 4] / 10.0 - 0.1});   /* +0.1 s: one step on the way */
      }
      return vec;
   }

   /* This line tells ARGoS that CFlagRunner is a team */
   REGISTER_CTF_TEAM(CFlagRunner)
}
