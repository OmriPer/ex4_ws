/*
 * Exercise 4 - a team of Tutorial 10: "search_party".
 *
 * Robots 0-2 guard. Robots 3-5 look for a runner: they walk its route together, on the enemy's half.
 * They never look in the nest.
 */
#ifndef SEARCH_PARTY_HPP
#define SEARCH_PARTY_HPP

#include "base_robot.hpp"
#include "see.hpp"
#include <vector>

namespace argos {

   class CSearchParty : public CBaseRobot {

   public:

      void Setup() override;
      void Step() override;

   private:

      /* an enemy robot: where, and when it was seen */
      struct SSighting { CVector2 Position; Real Seen; bool Carrier = false; };

      /* what I see */
      void Look();

      /* what my teammates say */
      void Listen();

      /* what I say: my freshest sightings, mine or heard */
      void Talk();

      /* attackers: get their flag, bring it home */
      void Attack();

      /* look for a runner: walk its route, corner to corner of their half */
      void Search();

      /* guards: chase the enemies on our half; guard k takes the k-th nearest to our flag */
      void Guard();

      /* put a sighting in the table, or refresh the one that is there */
      void Merge(const SSighting& s_new);

      /* the message: byte 0 = my number + 1 (0: no message); then 5 x (x, y in cm from the arena's
         corner, 2 bytes each; the age in tenths of a second + 128 if it carries our flag, 1 byte;
         255 = empty) */
      std::vector<UInt8> Pack(const std::vector<SSighting>& vec_send) const;

      /* a message back into sightings */
      std::vector<SSighting> Unpack(const std::vector<UInt8>& v) const;

      CVector2 m_cPost, m_cFlag;
      int m_nCorner = 0;
      Real m_fSeen = -10;
      bool m_bSeeFlag = false, m_bWeCarry = false, m_bSeeCarrier = false;
      CVector2 m_cCarrier;
      std::vector<CVector2> m_vecEnemies;
      std::vector<SSighting> m_vecTable;
   };
}

#endif
