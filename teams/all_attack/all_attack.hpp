/*
 * Exercise 4 - a team of Tutorial 10: "all_attack".
 *
 * All six robots raid the enemy's nest. Nobody stays at home.
 */
#ifndef ALL_ATTACK_HPP
#define ALL_ATTACK_HPP

#include "base_robot.hpp"
#include "see.hpp"
#include <vector>

namespace argos {

   class CAllAttack : public CBaseRobot {

   public:

      void Step() override;

   private:

      /* an enemy robot: where, and when it was seen */
      struct SSighting { CVector2 Position; Real Seen; };

      /* what I see */
      void Look();

      /* what my teammates say */
      void Listen();

      /* what I say: my freshest sightings, mine or heard */
      void Talk();

      /* attackers: get their flag, bring it home */
      void Attack();

      /* put a sighting in the table, or refresh the one that is there */
      void Merge(const SSighting& s_new);

      /* the message: byte 0 = my number + 1 (0: no message); then 5 x (x, y in cm from the arena's
         corner, 2 bytes each; the age in tenths of a second, 1 byte; 255 = empty) */
      std::vector<UInt8> Pack(const std::vector<SSighting>& vec_send) const;

      /* a message back into sightings */
      std::vector<SSighting> Unpack(const std::vector<UInt8>& v) const;

      CVector2 m_cFlag;
      bool m_bSeeFlag = false, m_bWeCarry = false;
      std::vector<CVector2> m_vecEnemies;
      std::vector<SSighting> m_vecTable;
   };
}

#endif
