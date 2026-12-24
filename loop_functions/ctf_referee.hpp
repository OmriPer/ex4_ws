/*
 * Exercise 4 - the capture-the-flag referee. Don't modify.
 *
 *   <loop_functions library="build/lib/libctf_referee" label="ctf_referee"
 *                   map="arenas/two_rooms.map" blue_team="my_team" red_team="rushers"
 *                   result="build/matches/m1.txt" trace="build/matches/m1.csv" />
 *
 * The robots are the Pi-pucks with ids blue0..blue5 and red0..red5; the two flags are the
 * lights flag_blue and flag_red. check.sh writes all of this for you.
 *
 * Every step:
 *  - before the robots' ControlStep(): writes each robot's status into its link (ctf_link.hpp)
 *  - after the physics step:
 *     1. a stunned robot stays where it was stunned; a robot that carries a flag moves at most
 *        CARRY_SPEED (being pushed included)
 *     2. drops, then pick-ups (in a random order, so neither team goes first). A robot that picks up
 *        its own team's flag on the enemy's half doesn't carry it: the flag goes back to its nest
 *     3. contacts: a blue and a red robot whose centres stay closer than CONTACT_DISTANCE for
 *        CONTACT_TIME in a row trigger a duel. The referee flips a coin: the robot on whose half
 *        the contact is wins with probability P_HOME (on the midline: 0.5). The loser is stunned
 *        for STUN_TIME and drops its flag where it stands; the winner is immune for IMMUNE_TIME,
 *        and so is the loser once its stun ends. Each pair is decided on its own, the pair that
 *        touched first first.
 *     4. a capture: a robot carrying the other team's flag with its centre in its own nest.
 *        The first capture wins the match; no capture before the time is up: a draw.
 *     5. sets every robot's LEDs: its team color, or STUNNED_COLOR while stunned
 */
#ifndef CTF_REFEREE_HPP
#define CTF_REFEREE_HPP

#include "../ctf/ctf_link.hpp"
#include <argos3/core/simulator/loop_functions.h>
#include <argos3/core/utility/datatypes/color.h>
#include <argos3/core/utility/math/quaternion.h>
#include <argos3/core/utility/math/rng.h>
#include <fstream>
#include <map>
#include <string>
#include <vector>

namespace argos {

   class CPiPuckEntity;
   class CLightEntity;

   class CCtfReferee : public CLoopFunctions {

   public:

      static constexpr int TEAM_SIZE = 6;
      static constexpr Real MAX_SPEED = 0.154;                /* m/s: a Pi-puck's top wheel speed */
      static constexpr Real CARRY_SPEED = 0.09;               /* m/s: while carrying a flag */
      static constexpr Real FLAG_REACH = 0.06;                /* m: a flag this close to a robot's centre can be picked up */
      static constexpr Real CONTACT_DISTANCE = 2 * 0.0362 + 0.01;   /* m, centre to centre */
      static constexpr Real CONTACT_TIME = 0.3;               /* s */
      static constexpr Real P_HOME = 0.7;
      static constexpr Real MIDLINE_BAND = 0.02;              /* m: a contact this close to the midline is a 50/50 */
      static constexpr Real STUN_TIME = 10.0;                 /* s */
      static constexpr Real IMMUNE_TIME = 3.0;                /* s */
      static constexpr Real BOX_HEIGHT = 0.2;                 /* m: taller than the camera, so boxes hide */
      static constexpr Real FLAG_Z = 0.03, FLAG_Z_CARRIED = 0.09;   /* m: below the camera (0.1 m) */

      CCtfReferee();
      ~CCtfReferee() override;

      void Init(TConfigurationNode& t_tree) override;
      void Reset() override;
      void PreStep() override;
      void PostStep() override;
      bool IsExperimentFinished() override;
      void PostExperiment() override;

      SCtfLink* Link(const std::string& str_id);

      /* ---- for the drawing ---- */
      struct SRobot {
         CPiPuckEntity* Entity = nullptr;
         ETeam Team = BLUE;
         SCtfLink Link;
         Real StunUntil = -1, ImmuneUntil = -1;   /* s */
         int Carrying = -1;                       /* the flag's team, -1: none */
         CVector3 LastPos;                        /* after the referee's rules, last step */
         CQuaternion LastOrient;
         std::vector<CVector3> Trail;
      };
      struct SFlag {
         CLightEntity* Light = nullptr;
         ETeam Team = BLUE;
         int CarriedBy = -1;                      /* robot index, -1: on the ground */
         CVector2 Position;
      };
      const SCtfMap& Map() const { return m_sMap; }
      bool Legal() const { return m_vecIllegal.empty(); }
      const std::vector<SRobot>& Robots() const { return m_vecRobots; }
      const SFlag& Flag(ETeam e) const { return m_arrFlags[e]; }
      Real Now() const;
      int Winner() const { return m_nWinner; }
      const std::string& TeamLabel(ETeam e) const { return m_strTeam[e]; }

   private:

      void Restart();
      CVector2 Pos(int i) const;
      void Stun(int i, const std::string& str_why);
      void PutFlag(ETeam e_flag, const CVector2& c_pos);
      void Event(const std::string& str);

      SCtfMap m_sMap;
      std::vector<std::string> m_vecIllegal;
      std::string m_strMapFile, m_strResult, m_strTrace, m_strTeam[2];
      std::vector<SRobot> m_vecRobots;
      SFlag m_arrFlags[2];
      std::map<std::pair<int, int>, UInt32> m_mapContact;   /* (blue, red) -> step the contact began */
      CRandom::CRNG* m_pcRNG = nullptr;
      UInt32 m_unSteps = 0;
      int m_nWinner = -1;                                    /* ETeam, -1: none yet */
      int m_nStuns[2] = {0, 0}, m_nDuels = 0, m_nPickUps[2] = {0, 0};
      std::vector<std::string> m_vecEvents;
      std::ofstream m_cTrace;
   };
}

#endif
