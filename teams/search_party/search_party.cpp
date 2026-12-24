/*
 * Exercise 4 - a team of Tutorial 10: "search_party". See search_party.hpp.
 */
#include "search_party.hpp"
#include <algorithm>

namespace argos {

   void CSearchParty::Setup() {
      Real fSide = Team() == BLUE ? 1.0 : -1.0;     /* +1: our half is on the left */
      m_cPost = Map().Nest[Team()] + CVector2(0.3 * fSide, (0.25 - 0.25 * RobotIndex()) * fSide);
   }

   void CSearchParty::Step() {
      Look();
      Listen();
      Talk();
      if (Stunned()) return;
      if (RobotIndex() < 3) Guard();
      else Attack();
   }

   /* what I see */
   void CSearchParty::Look() {
      m_vecEnemies.clear();
      for (const SSeen& r : SeeRobots(Blobs(), Position(), Heading(), {RobotColor(Enemy())}))
         m_vecEnemies.push_back(r.Position);
      /* their flag, and whether one of us carries it: a teammate's LED right next to it */
      m_bSeeFlag = false;
      for (const SBlob& b : Blobs())
         if (b.Color == FlagColor(Enemy()) && (!m_bSeeFlag || (BlobPoint(b) - Position()).Length() < (m_cFlag - Position()).Length())) {
            m_cFlag = BlobPoint(b);
            m_bSeeFlag = true;
            m_fSeen = Time();
         }
      m_bWeCarry = false;
      for (const SBlob& b : Blobs())
         if (m_bSeeFlag && b.Color == RobotColor(Team()) && (BlobPoint(b) - m_cFlag).Length() < 0.06) m_bWeCarry = true;
      /* our flag, carried: an enemy's LED right next to it; the flag rides on the carrier's centre */
      m_bSeeCarrier = false;
      for (const SBlob& f : Blobs()) {
         if (f.Color != FlagColor(Team())) continue;
         for (const SBlob& b : Blobs())
            if (b.Color == RobotColor(Enemy()) && (BlobPoint(b) - BlobPoint(f)).Length() < 0.06) {
               m_cCarrier = BlobPoint(f);
               m_bSeeCarrier = true;
            }
      }
   }

   /* what my teammates say */
   void CSearchParty::Listen() {
      for (const SMessage& m : Messages())
         for (const SSighting& s : Unpack(m.Data)) Merge(s);
      m_vecTable.erase(std::remove_if(m_vecTable.begin(), m_vecTable.end(),
                                      [&](const SSighting& s) { return Time() - s.Seen > 2.0; }),   /* forget old news */
                       m_vecTable.end());
   }

   /* what I say: my freshest sightings, mine or heard */
   void CSearchParty::Talk() {
      for (const CVector2& e : m_vecEnemies) Merge({e, Time()});
      if (m_bSeeCarrier) Merge({m_cCarrier, Time(), true});
      std::vector<SSighting> vecSend = m_vecTable;
      std::sort(vecSend.begin(), vecSend.end(), [](const SSighting& a, const SSighting& b) { return a.Seen > b.Seen; });
      if (vecSend.size() > 5) vecSend.resize(5);
      Send(Pack(vecSend));
   }

   /* attackers: get their flag, bring it home */
   void CSearchParty::Attack() {
      if (Carrying() == CARRY_THEIR_FLAG) { GoTo(Map().Nest[Team()]); return; }
      if (m_bWeCarry) {                                               /* a teammate has it: */
         CVector2 cAway = Position() - m_cFlag;                        /*   give it room: */
         if (cAway.Length() < 0.3) DriveTo(Position() + cAway * (0.2 / std::max<Real>(cAway.Length(), 0.01)));   /* move away */
         else GoTo(Map().Nest[Team()]);                               /*   or go home */
         return;
      }
      PickUp();                                                       /* works only within 6 cm */
      if (m_bSeeFlag) DriveTo(m_cFlag, true);                         /* someone carries it? hit it */
      else if (Time() - m_fSeen < 3.0) GoTo(m_cFlag, true);           /* just lost sight of it: go there */
      else Search();
   }

   /* look for a runner: walk its route, corner to corner of their half */
   void CSearchParty::Search() {
      static const CVector2 ROUTE[] = {{0.4, 1.0}, {1.7, 1.05}, {0.4, 1.0}, {0.4, -1.0}, {1.7, -1.05}, {0.4, -1.0}};
      Real fSide = Team() == BLUE ? 1.0 : -1.0;
      CVector2 cCorner = ROUTE[m_nCorner] * fSide;
      if ((cCorner - Position()).Length() < 0.2) m_nCorner = (m_nCorner + 1) % 6;
      GoTo(cCorner);
   }

   /* guards: chase the enemies on our half; guard k takes the k-th nearest to our flag */
   void CSearchParty::Guard() {
      for (const SSighting& s : m_vecTable)
         if (s.Carrier) {                                            /* our flag is on its way: */
            GoTo(s.Position, true);                                   /*   go after it */
            return;
         }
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
   void CSearchParty::Merge(const SSighting& s_new) {
      for (SSighting& s : m_vecTable)
         if ((s.Position - s_new.Position).Length() < 0.15) {        /* the same enemy */
            if (s_new.Seen >= s.Seen) s = s_new;                      /* keep the fresher (or the later news) */
            return;
         }
      m_vecTable.push_back(s_new);
   }

   /* the message: byte 0 = my number + 1 (0: no message); then 5 x (x, y in cm from the arena's
      corner, 2 bytes each; the age in tenths of a second + 128 if it carries our flag, 1 byte;
      255 = empty) */
   std::vector<UInt8> CSearchParty::Pack(const std::vector<SSighting>& vec_send) const {
      std::vector<UInt8> v{static_cast<UInt8>(RobotIndex() + 1)};
      for (const SSighting& s : vec_send) {
         CVector2 c = (s.Position - Map().Corner) * 100;
         for (Real f : {c.GetX(), c.GetY()}) {
            auto n = static_cast<UInt16>(std::lround(f));
            v.push_back(n & 0xFF); v.push_back(n >> 8);
         }
         v.push_back(static_cast<UInt8>(std::min<Real>(127, std::lround((Time() - s.Seen) * 10)) + (s.Carrier ? 128 : 0)));
      }
      v.resize(26, 255);
      return v;
   }

   /* a message back into sightings */
   std::vector<CSearchParty::SSighting> CSearchParty::Unpack(const std::vector<UInt8>& v) const {
      std::vector<SSighting> vec;
      if (v[0] == 0) return vec;                                      /* it sent nothing */
      for (size_t i = 1; i + 4 < 26; i += 5) {
         if (v[i + 4] == 255) continue;
         CVector2 c(v[i] | (v[i + 1] << 8), v[i + 2] | (v[i + 3] << 8));
         vec.push_back({Map().Corner + c / 100, Time() - (v[i + 4] & 127) / 10.0 - 0.1, (v[i + 4] & 128) != 0});   /* +0.1 s: one step on the way */
      }
      return vec;
   }

   /* This line tells ARGoS that CSearchParty is a team */
   REGISTER_CTF_TEAM(CSearchParty)
}
