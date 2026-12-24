/*
 * Exercise 4 - a team of Tutorial 10: "nest_raiders". See nest_raiders.hpp.
 */
#include "nest_raiders.hpp"
#include <algorithm>

namespace argos {

   void CNestRaiders::Setup() {
      Real fSide = Team() == BLUE ? 1.0 : -1.0;     /* +1: our half is on the left */
      m_cPost = Map().Nest[Team()] + CVector2(0.3 * fSide, (RobotIndex() == 0 ? 0.25 : -0.25) * fSide);
   }

   void CNestRaiders::Step() {
      Look();
      Listen();
      Talk();
      if (Stunned()) return;
      if (RobotIndex() < 2) Guard();
      else Attack();
   }

   /* what I see */
   void CNestRaiders::Look() {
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
   void CNestRaiders::Listen() {
      for (const SMessage& m : Messages())
         for (const SSighting& s : Unpack(m.Data)) Merge(s);
      m_vecTable.erase(std::remove_if(m_vecTable.begin(), m_vecTable.end(),
                                      [&](const SSighting& s) { return Time() - s.Seen > 2.0; }),   /* forget old news */
                       m_vecTable.end());
   }

   /* what I say: my freshest sightings, mine or heard */
   void CNestRaiders::Talk() {
      for (const CVector2& e : m_vecEnemies) Merge({e, Time()});
      std::vector<SSighting> vecSend = m_vecTable;
      std::sort(vecSend.begin(), vecSend.end(), [](const SSighting& a, const SSighting& b) { return a.Seen > b.Seen; });
      if (vecSend.size() > 5) vecSend.resize(5);
      Send(Pack(vecSend));
   }

   /* attackers: get their flag, bring it home */
   void CNestRaiders::Attack() {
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

   /* guards: chase the enemies on our half; guard k takes the k-th nearest to our flag */
   void CNestRaiders::Guard() {
      std::vector<CVector2> vecOnOurHalf;
      for (const SSighting& s : m_vecTable)
         if (Map().HalfOf(s.Position) == Team()) vecOnOurHalf.push_back(s.Position);
      const CVector2& cFlag = Map().Nest[Team()];
      std::sort(vecOnOurHalf.begin(), vecOnOurHalf.end(),
                [&](const CVector2& a, const CVector2& b) { return (a - cFlag).Length() < (b - cFlag).Length(); });
      if (vecOnOurHalf.empty()) { GoTo(m_cPost); return; }
      const CVector2& cTarget = vecOnOurHalf[std::min<size_t>(RobotIndex(), vecOnOurHalf.size() - 1)];
      GoTo(cTarget, true);                                        /* ram it: a duel */
   }

   /* put a sighting in the table, or refresh the one that is there */
   void CNestRaiders::Merge(const SSighting& s_new) {
      for (SSighting& s : m_vecTable)
         if ((s.Position - s_new.Position).Length() < 0.15) {        /* the same enemy */
            if (s_new.Seen > s.Seen) s = s_new;                       /* keep the fresher */
            return;
         }
      m_vecTable.push_back(s_new);
   }

   /* the message: byte 0 = my number + 1 (0: no message); then 5 x (x, y in cm from the arena's
      corner, 2 bytes each; the age in tenths of a second, 1 byte; 255 = empty) */
   std::vector<UInt8> CNestRaiders::Pack(const std::vector<SSighting>& vec_send) const {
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
   std::vector<CNestRaiders::SSighting> CNestRaiders::Unpack(const std::vector<UInt8>& v) const {
      std::vector<SSighting> vec;
      if (v[0] == 0) return vec;                                      /* it sent nothing */
      for (size_t i = 1; i + 4 < 26; i += 5) {
         if (v[i + 4] == 255) continue;
         CVector2 c(v[i] | (v[i + 1] << 8), v[i + 2] | (v[i + 3] << 8));
         vec.push_back({Map().Corner + c / 100, Time() - v[i + 4] / 10.0 - 0.1});   /* +0.1 s: one step on the way */
      }
      return vec;
   }

   /* This line tells ARGoS that CNestRaiders is a team */
   REGISTER_CTF_TEAM(CNestRaiders)
}
